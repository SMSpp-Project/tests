#!/usr/bin/env python3
"""Budgeted SingleFlowDCRBlock campaign. Each run and attempt owns its logs."""
import argparse
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait
from datetime import datetime, timezone
import csv
import fnmatch
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
from collections import Counter

SUITE = Path(__file__).resolve().parent
PROJECT = SUITE.parent.parent
FIELDS = ['phase','instance','sha256','classification','returncode','status','lb','ub',
          'gap_percent','cost','delay','feasible','consistent','nodes','seconds',
          'wall_seconds','node_timeouts','slowest_compute_seconds','slowest_run',
          'instance_budget','node_budget','input_unchanged','tree_log_bytes',
          'relaxation_log_bytes','node_profiles','logging_ok','directory']
MODULES = ('libSingleFlowDCRBlock', 'libBranchAndXSolver', 'libSMS++')


def utcnow():
    return datetime.now(timezone.utc)


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def atomic_json(path, value):
    temporary = path.with_suffix(path.suffix + '.tmp')
    temporary.write_text(json.dumps(value, indent=2, allow_nan=False) + '\n')
    temporary.replace(path)


def linked(exe, env=None):
    result = subprocess.run(['ldd', str(exe)], env=env, check=True,
                            capture_output=True, text=True)
    libs = {}
    for line in result.stdout.splitlines():
        if '=>' in line and line.split()[0].startswith(MODULES):
            name, path = line.split('=>', 1)
            libs[name.strip()] = Path(path.split()[0]).resolve(strict=True)
    if not all(any(name.startswith(prefix) for name in libs) for prefix in MODULES):
        raise RuntimeError('replay must load all three SMS++ shared modules')
    return result.stdout, libs


def freeze_runtime(exe, run):
    runtime = run / 'runtime'
    libdir = runtime / 'lib'
    libdir.mkdir(parents=True)
    source_env = None
    if (exe.parent/'lib').is_dir():
        source_env = dict(os.environ)
        source_env['LD_LIBRARY_PATH'] = str(exe.parent/'lib') + (':' + source_env['LD_LIBRARY_PATH']
                                             if source_env.get('LD_LIBRARY_PATH') else '')
    text, libs = linked(exe, source_env)
    (runtime / 'ldd-original.txt').write_text(text)
    frozen = runtime / exe.name
    shutil.copy2(exe, frozen)
    fingerprints = {str(frozen.relative_to(run)): digest(frozen)}
    for name, path in libs.items():
        target = libdir / name
        shutil.copy2(path, target)
        fingerprints[str(target.relative_to(run))] = digest(target)
    env = dict(os.environ)
    env['LD_LIBRARY_PATH'] = str(libdir) + (':' + env['LD_LIBRARY_PATH']
                                          if env.get('LD_LIBRARY_PATH') else '')
    env.pop('DCR_TRACE_NEGATIVE', None)
    env.pop('SFDCR_STATS', None)
    env['OMP_NUM_THREADS'] = '1'
    text, actual = linked(frozen, env)
    if any(path.parent != libdir for path in actual.values()):
        raise RuntimeError('frozen executable still loads a module outside runtime/lib')
    (runtime / 'ldd-frozen.txt').write_text(text)
    return frozen, env, fingerprints


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--data', type=Path, help='input tree; inferred from --retry-from when supplied')
    ap.add_argument('--exe', type=Path, help='replay; defaults to the previous frozen runtime with --retry-from')
    ap.add_argument('--retry-from', type=Path, help='rerun unresolved/unattempted inputs of a previous run')
    ap.add_argument('--output-root', type=Path, default=SUITE/'log/overnight-subsolver-rabax')
    ap.add_argument('--deadline', default='2026-11-25T15:00:00Z', help='UTC deadline (ISO 8601 with timezone), or none to use --max-hours only')
    ap.add_argument('--max-hours', type=float, default=22)
    ap.add_argument('--jobs', type=int, default=16)
    ap.add_argument('--seconds', type=float, default=60, help='quick-pass seconds per instance')
    ap.add_argument('--node-seconds', type=float, default=5)
    ap.add_argument('--refine-seconds', type=float, default=300)
    ap.add_argument('--refine-node-seconds', type=float, default=10)
    ap.add_argument('--watchdog-grace', type=float, default=10)
    ap.add_argument('--min-free-gb', type=float, default=2)
    ap.add_argument('--pattern', action='append', default=[], help='relative instance glob; repeat to select several')
    ap.add_argument('--limit', type=int, default=0, help='smoke-test limit; zero selects all')
    ap.add_argument('--quick-only', action='store_true')
    ap.add_argument('--plan', action='store_true', help='print the plan without creating a run or launching solvers')
    args = ap.parse_args()
    for name in ['max_hours','seconds','node_seconds','refine_seconds','refine_node_seconds','watchdog_grace']:
        value = getattr(args, name)
        if not math.isfinite(value) or value <= 0:
            ap.error(name + ' must be finite and positive')
    if args.jobs < 1 or args.limit < 0 or not math.isfinite(args.min_free_gb) or args.min_free_gb < 0:
        ap.error('invalid jobs, limit or minimum disk space')
    deadline = None if args.deadline.lower()=='none' else datetime.fromisoformat(args.deadline.replace('Z', '+00:00'))
    if deadline is not None and deadline.tzinfo is None:
        ap.error('--deadline must include a timezone')
    retry = args.retry_from.resolve(strict=True) if args.retry_from else None
    previous, previous_hashes, previous_best, retry_keys = {}, {}, {}, None
    if retry:
        previous = json.loads((retry/'metadata.json').read_text())
        previous_hashes = json.loads((retry/'inputs.json').read_text())
        with (retry/'best.csv').open(newline='') as f:
            previous_best = {row['instance']:row for row in csv.DictReader(f)}
        retry_keys = {key for key in previous_hashes if key not in previous_best or
                      previous_best[key]['classification'] not in ('closed','infeasible')}
        if not retry_keys:
            ap.error('the previous run has no unresolved or unattempted instances')
    if args.data is None:
        args.data = Path(previous['data']) if retry else PROJECT/'SingleFlowDCRBlock/data/subsolver_comparison'
    if args.exe is None:
        args.exe = (retry/'runtime'/Path(previous['original_executable']).name if retry else
                    PROJECT/'build-sfdcr-overnight/SingleFlowDCRBlock_rabax_replay')
    started = utcnow()
    available = args.max_hours * 3600
    if deadline is not None:
        available = min((deadline - started).total_seconds(), available)
    if available <= 15:
        ap.error('deadline already passed or less than 15 seconds remain')
    stop_at = time.monotonic() + available - 5  # reserve time for final reports
    data, output = args.data.resolve(strict=True), args.output_root.resolve()
    if output.is_relative_to(data):
        ap.error('output directory must be outside the input dataset')
    inputs = sorted(p for p in data.rglob('*.nc4') if p.is_file() and not p.is_symlink()
                    and '__MACOSX' not in p.parts
                    and not p.name.startswith('._')
                    and (retry_keys is None or str(p.relative_to(data)) in retry_keys)
                    and (not args.pattern or any(fnmatch.fnmatch(str(p.relative_to(data)), q)
                                                for q in args.pattern)))
    if args.limit:
        inputs = inputs[:args.limit]
    if not inputs:
        ap.error('no input instances selected')
    # Reserve at least a quarter of the initial window for refinement/reporting.
    slots = math.ceil(len(inputs) / args.jobs)
    seconds = min(args.seconds, max(.05, .75 * (available - 5) / slots - args.watchdog_grace))
    plan = dict(data=str(data), retry_from=str(retry) if retry else None,
                instances=len(inputs), jobs=args.jobs, quick_seconds=seconds,
                quick_node_seconds=min(args.node_seconds, seconds),
                quick_watchdog_seconds=seconds + args.watchdog_grace,
                quick_worst_seconds=slots * (seconds + args.watchdog_grace),
                refinement_seconds=args.refine_seconds, deadline_utc=deadline.isoformat() if deadline else None,
                campaign_seconds=available, quick_only=args.quick_only)
    print(json.dumps(plan, indent=2), flush=True)
    if args.plan:
        return 0
    if retry and not args.pattern and not args.limit:
        missing = retry_keys - {str(path.relative_to(data)) for path in inputs}
        if missing:
            ap.error('previous inputs missing from the dataset: '+str(sorted(missing)))
    exe = args.exe.resolve(strict=True)
    if retry and exe == (retry/'runtime'/Path(previous['original_executable']).name).resolve():
        for name, expected in previous['fingerprints'].items():
            if digest(retry/name)!=expected:
                ap.error('previous frozen runtime changed: '+name)
    if not os.access(exe, os.X_OK):
        ap.error('executable is not executable')
    output.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix=started.strftime('%Y%m%dT%H%M%SZ-'), dir=output))
    print('RUN_DIRECTORY=' + str(run), flush=True)
    progress = (run / 'progress.log').open('x', buffering=1)
    shutil.copy2(__file__, run / 'runner.py')
    shutil.copy2(SUITE/'rabax_replay.cpp',run/'rabax_replay.cpp')
    shutil.copy2(SUITE/'overnight/CMakeLists.txt',run/'build-source.CMakeLists.txt')
    templates = {}
    (run / 'templates').mkdir()
    for name in ['BSPar.txt', 'BXCfg.txt', 'InnerBSCfg.txt']:
        source = SUITE/'overnight'/(name + '.in')
        templates[name] = source.read_text()
        shutil.copy2(source, run/'templates'/source.name)
    frozen, env, fingerprint = freeze_runtime(exe, run)
    input_hashes = {str(p.relative_to(data)): digest(p) for p in inputs}
    if retry:
        shutil.copy2(retry/'metadata.json',run/'previous-metadata.json')
        changed = [key for key,value in input_hashes.items() if previous_hashes.get(key)!=value]
        if changed:
            raise RuntimeError('retry inputs differ from the original run: '+str(changed))
        with (run/'previous-best.csv').open('x',newline='') as f:
            selected = [previous_best[key] for key in input_hashes if key in previous_best]
            writer = csv.DictWriter(f,list(next(iter(previous_best.values()))))
            writer.writeheader();writer.writerows(selected)
    (run / 'inputs.json').write_text(json.dumps(input_hashes, indent=2) + '\n')
    metadata = dict(started_utc=started.isoformat(), argv=sys.argv, plan=plan,
                    retry_from=str(retry) if retry else None,
                    data=str(data), original_executable=str(exe), fingerprints=fingerprint,
                    feasibility_epsilon=1e-5, solver_absolute_accuracy=1e-6,
                    solver_relative_accuracy=1e-6, reference_optimizer=False)
    cache = exe.parent/'CMakeCache.txt'
    if cache.exists():
        shutil.copy2(cache,run/'CMakeCache.txt')
        metadata['build_type'] = next((line.split('=',1)[1] for line in cache.read_text().splitlines()
                                       if line.startswith('CMAKE_BUILD_TYPE:')), 'unknown')
    metadata['source_commits'] = {}
    for module in ['SMS++','BranchAndXSolver','SingleFlowDCRBlock','tests']:
        repo = PROJECT/module
        result = subprocess.run(['git','-C',str(repo),'rev-parse','HEAD'],capture_output=True,text=True)
        metadata['source_commits'][module] = result.stdout.strip()
        result = subprocess.run(['git','-C',str(repo),'diff','HEAD'],capture_output=True,text=True)
        (run / (module.replace('+','p') + '.diff')).write_text(result.stdout)
    atomic_json(run/'metadata.json', metadata)
    stopped = threading.Event()
    stop_reason = ['completed']
    def stop(signum, frame):
        stop_reason[0] = 'signal_' + str(signum)
        stopped.set()
    signal.signal(signal.SIGINT, stop)
    signal.signal(signal.SIGTERM, stop)
    rows, best = [], {}
    def log(message):
        line = utcnow().isoformat() + ' ' + message
        progress.write(line + '\n')
        print(line, flush=True)

    def terminate(process):
        try:
            os.killpg(process.pid, signal.SIGTERM)
        except ProcessLookupError:
            return
        try:
            process.wait(timeout=.5)
        except subprocess.TimeoutExpired:
            try:
                os.killpg(process.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
            process.wait()

    def execute(path, phase, budget, node_budget):
        begin = time.monotonic()
        key = str(path.relative_to(data))
        case = run / phase / Path(key).with_suffix('')
        case.mkdir(parents=True, exist_ok=False)
        row = dict(phase=phase, instance=key, sha256=input_hashes[key],
                   directory=str(case.relative_to(run)), classification='process_error')
        remaining = stop_at - begin
        budget = min(budget, max(.01, remaining - .6))
        node_budget = min(node_budget, budget)
        row.update(instance_budget=budget, node_budget=node_budget)
        for name, text in templates.items():
            text = text.replace('@INSTANCE_SECONDS@', format(budget,'.17g'))
            text = text.replace('@NODE_SECONDS@', format(node_budget,'.17g'))
            (case / name).write_text(text)
        command = [str(frozen), '--config', str(path), 'BSPar.txt']
        (case / 'command.json').write_text(json.dumps(command, indent=2) + '\n')
        if digest(path) != input_hashes[key]:
            row.update(classification='input_changed', input_unchanged=False)
        else:
            reason = None
            with (case/'stdout.log').open('x') as stdout, (case/'stderr.log').open('x') as stderr:
                process = subprocess.Popen(command, cwd=case, env=env, stdout=stdout,
                                           stderr=stderr, start_new_session=True)
                while process.poll() is None:
                    now = time.monotonic()
                    if stopped.is_set():
                        reason = 'interrupted'
                    elif now >= stop_at:
                        reason = 'campaign_deadline'
                    elif now - begin >= budget + args.watchdog_grace:
                        reason = 'watchdog_timeout'
                    if reason:
                        terminate(process)
                        break
                    stopped.wait(min(.2, max(.01, stop_at - now)))
                row['returncode'] = process.wait()
            parsed = []
            for line in (case/'stdout.log').read_text(errors='replace').splitlines():
                if line.startswith('{'):
                    try:
                        parsed.append(json.loads(line))
                    except json.JSONDecodeError:
                        pass
            if parsed:
                row.update(parsed[-1])
                row['classification'] = ('invalid' if not row.get('consistent') else
                    {10:'closed',5:'infeasible',11:'stop_time',12:'stop_iter',20:'low_precision'}.get(
                        row.get('status'),'solver_error'))
                if row['returncode'] and row['classification'] not in ('invalid','solver_error'):
                    row['classification'] = 'process_error'
                lb, ub = float(row['lb']), float(row['ub'])
                if math.isfinite(lb) and math.isfinite(ub):
                    row['gap_percent'] = 100 * (ub-lb) / max(1,abs(ub))
            if reason:
                row['classification'] = reason
            row['input_unchanged'] = digest(path) == input_hashes[key]
            if not row['input_unchanged']:
                row['classification'] = 'input_changed'
        profiles = []
        profile_log = case/'relaxation.log'
        if profile_log.exists():
            with profile_log.open(errors='replace') as f:
                for index,line in enumerate(f):
                    if index % 4096 == 0 and time.monotonic() >= stop_at:
                        break
                    if line.startswith('[node_profile]'):
                        values = dict(re.findall(r'(\w+)=([^\s]+)',line))
                        if 'total_s' in values:
                            profiles.append(values)
        row['tree_log_bytes'] = (case/'tree.csv').stat().st_size if (case/'tree.csv').exists() else 0
        row['relaxation_log_bytes'] = profile_log.stat().st_size if profile_log.exists() else 0
        row['node_profiles'] = len(profiles)
        row['logging_ok'] = row['tree_log_bytes']>0 and row['relaxation_log_bytes']>0
        if row.get('returncode')==0 and row.get('nodes',0)>0 and not row['logging_ok']:
            row['classification'] = 'logging_error'
        row['node_timeouts'] = sum(x.get('reason')=='time_limit' for x in profiles)
        if profiles:
            slow = max(profiles,key=lambda p:float(p['total_s']))
            row.update(slowest_compute_seconds=float(slow['total_s']), slowest_run=slow['run'])
        row['wall_seconds'] = time.monotonic() - begin
        with (case/'result.json').open('x') as f:
            json.dump(row,f,indent=2,allow_nan=False)
            f.write('\n')
        return row

    last_summary = [float('-inf')]
    def write_summary(final=False):
        # Large exported batches contain tens of thousands of inputs. Avoid
        # rewriting the entire best.csv on every individual completion.
        now = time.monotonic()
        if not final and now-last_summary[0]<15:
            return
        last_summary[0] = now
        counts = Counter(r['classification'] for r in best.values())
        summary = dict(planned=len(inputs), attempted=len(best), attempts=len(rows),
                        not_run=len(inputs)-len(best), classification=dict(counts),
                        final=final, stop_reason=stop_reason[0], updated_utc=utcnow().isoformat())
        atomic_json(run/'summary.json', summary)
        with (run/'best.csv.tmp').open('w',newline='') as f:
            w = csv.DictWriter(f,FIELDS,extrasaction='ignore');w.writeheader()
            w.writerows(best[k] for k in sorted(best))
        (run/'best.csv.tmp').replace(run/'best.csv')

    def score(row):
        valid = row.get('consistent') and row.get('input_unchanged') and row['classification'] in (
            'closed','infeasible','stop_time','stop_iter','low_precision')
        return (bool(valid),row['classification'] in ('closed','infeasible'),
                -float(row.get('gap_percent',math.inf)))

    with (run/'results.jsonl').open('x',buffering=1) as jf, (run/'results.csv').open('x',newline='') as cf:
        writer = csv.DictWriter(cf,FIELDS,extrasaction='ignore');writer.writeheader();cf.flush()
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            for phase, paths, budget, node_budget in [
                ('quick',inputs,seconds,args.node_seconds),
                ('refine',None,args.refine_seconds,args.refine_node_seconds)]:
                if phase=='refine':
                    if args.quick_only:
                        break
                    paths = [p for p in inputs if str(p.relative_to(data)) in best and
                             best[str(p.relative_to(data))]['classification'] in
                             ('stop_time','stop_iter','low_precision','watchdog_timeout')]
                todo = iter(paths)
                pending = {}
                exhausted = False
                while pending or not exhausted:
                    while len(pending)<args.jobs and not exhausted:
                        if stopped.is_set() or time.monotonic() >= stop_at-1:
                            stop_reason[0] = stop_reason[0] if stopped.is_set() else 'campaign_deadline'
                            exhausted = True
                            break
                        if shutil.disk_usage(run).free < args.min_free_gb*1024**3:
                            stop_reason[0] = 'disk_space';stopped.set();exhausted=True;break
                        path = next(todo,None)
                        if path is None:
                            exhausted=True;break
                        pending[pool.submit(execute,path,phase,budget,node_budget)] = path
                    if not pending:
                        break
                    done,_ = wait(pending,timeout=.5,return_when=FIRST_COMPLETED)
                    for future in done:
                        path = pending.pop(future)
                        try:
                            row = future.result()
                        except Exception as e:
                            row = dict(phase=phase,instance=str(path.relative_to(data)),
                                       classification='runner_error',error=str(e))
                        rows.append(row)
                        key = row['instance']
                        if key not in best or score(row)>score(best[key]):
                            best[key] = row
                        jf.write(json.dumps(row,allow_nan=False)+'\n')
                        writer.writerow(row);cf.flush()
                        log(f"{phase} {len(rows)} {key}: {row['classification']}")
                        write_summary()
                if stopped.is_set() or time.monotonic()>=stop_at-1:
                    break
    write_summary(final=True)
    with (run/'not_run.csv').open('x',newline='') as f:
        w = csv.writer(f);w.writerow(['instance','sha256','reason'])
        for key,value in input_hashes.items():
            if key not in best:
                w.writerow([key,value,stop_reason[0]])
    log('Finished: '+json.dumps(json.loads((run/'summary.json').read_text())))
    progress.close()
    problems = {'invalid','solver_error','process_error','runner_error','input_changed','logging_error'}
    return 1 if any(r['classification'] in problems for r in rows) else 0


if __name__=='__main__':
    sys.exit(main())
