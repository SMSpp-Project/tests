#!/usr/bin/env python3
"""DFS/BestFirst/Gurobi campaign: sequential trees, parallel input instances.

RABaX uses nightly-style quick/refine budgets. Gurobi is unlimited, without
a watchdog; numerical failures and incompatible bounds use the same configured
retry overlays for every input. All attempt times and private logs are retained.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor, wait, FIRST_COMPLETED
from datetime import datetime, timezone
from collections import Counter
import csv
import fnmatch
import hashlib
import json
import math
import os
from pathlib import Path
import shutil
import signal
import subprocess
import tempfile
import threading
import time

SUITE = Path(__file__).resolve().parent
PROJECT = SUITE.parent.parent
MODULES = ('libSMS++', 'libBranchAndXSolver', 'libSingleFlowDCRBlock', 'libgurobi')


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def write_json(path, data):
    tmp = path.with_suffix(path.suffix + '.tmp')
    tmp.write_text(json.dumps(data, indent=2, allow_nan=False) + '\n')
    tmp.replace(path)


def linked(exe, env=None):
    text = subprocess.check_output(['ldd', str(exe)], env=env, text=True)
    libs = {}
    for line in text.splitlines():
        parts = line.split()
        if not parts:
            continue
        if '=>' in line and parts[0].startswith(MODULES):
            libs[parts[0]] = Path(parts[2]).resolve(strict=True)
        elif parts[0].startswith('/') and Path(parts[0]).name.startswith(MODULES):
            libs[Path(parts[0]).name] = Path(parts[0]).resolve(strict=True)
    if not all(any(k.startswith(prefix) for k in libs) for prefix in MODULES):
        raise RuntimeError('expected current SFDCR, BranchAndXSolver, SMS++ and native Gurobi')
    return text, libs


def freeze(exe, run):
    libdir = run / 'runtime/lib'
    libdir.mkdir(parents=True)
    text, libs = linked(exe)
    (run / 'runtime/ldd-original.txt').write_text(text)
    frozen = run / 'runtime' / exe.name
    shutil.copy2(exe, frozen)
    for name, path in libs.items():
        shutil.copy2(path, libdir / name)
    for binary in [frozen, *libdir.iterdir()]:
        needed = subprocess.check_output(['patchelf', '--print-needed', str(binary)], text=True)
        for name in needed.splitlines():
            if name.startswith('/') and Path(name).name.startswith('libgurobi'):
                subprocess.run(['patchelf', '--replace-needed', name, Path(name).name,
                                str(binary)], check=True)
    env = dict(os.environ, LD_LIBRARY_PATH=str(libdir), OMP_NUM_THREADS='1')
    if not env.get('GRB_LICENSE_FILE') and Path('/home/filippo/gurobi.lic').exists():
        env['GRB_LICENSE_FILE'] = '/home/filippo/gurobi.lic'
    for key in ('SFDCR_STATS', 'DCR_TRACE_NEGATIVE'):
        env.pop(key, None)
    text, actual = linked(frozen, env)
    if any(p.parent != libdir for p in actual.values()):
        raise RuntimeError('runtime is not fully frozen')
    (run / 'runtime/ldd-frozen.txt').write_text(text)
    hashes = {str(p.relative_to(run)): digest(p) for p in [frozen, *libdir.iterdir()]}
    return frozen, env, hashes


def finite(value):
    return isinstance(value, (float, int)) and math.isfinite(value)


def bound_certified(result):
    # Also recognize native statuses in older diagnostic records which did
    # not yet carry the explicit field. Never promote these raw bounds.
    if result.get('solver') == 'gurobi' or result.get('strategy') == 'Gurobi':
        if result.get('native_status') in (4, 12, 13):
            return False
    return result.get('bound_certified', True)


def audit_logs(folder, mode, nodes=0):
    primary = 'sfdcr.log' if mode == 'sfdcr' else 'gurobi.log'
    required = [primary]
    if mode == 'sfdcr' and nodes > 0:
        required += ['tree.csv', 'relaxation.log']
    names = [primary, 'stdout.log', 'stderr.log']
    if mode == 'sfdcr':
        names += ['tree.csv', 'relaxation.log']
    sizes = {name: (folder / name).stat().st_size if (folder / name).exists() else None
             for name in names}
    ok = all(sizes[name] is not None and sizes[name] > 0 for name in required)
    ok &= all(sizes[name] is not None for name in ('stdout.log', 'stderr.log'))
    ok &= ((folder / 'solver.log').is_symlink() and
           (folder / 'solver.log').resolve() == (folder / primary).resolve())
    return dict(primary=primary, alias='solver.log', bytes=sizes, logging_ok=ok)


def compare(sfdcr, gurobi):
    model = 'single_simple_path'
    if any(r.get('routing_model') != model for r in (sfdcr, gurobi)):
        return dict(routing_model_match=False, bound_separation=None,
                    bound_conflict=False, both_closed=False,
                    speedup_gurobi_over_sfdcr=None)
    # Preserve exact reported bounds and expose raw separation, even when
    # it is within the comparison tolerance. No bound is clamped to an UB.
    raw_lbs = [r['lb'] for r in (sfdcr, gurobi) if finite(r.get('lb'))]
    lbs = [r['lb'] for r in (sfdcr, gurobi)
           if bound_certified(r) and finite(r.get('lb'))]
    ubs = [r['cost'] for r in (sfdcr, gurobi)
           if r.get('feasible') and r.get('rounded_feasible') and finite(r.get('cost'))]
    separation = max(lbs) - min(ubs) if lbs and ubs else None
    scale = max([1] + [abs(v) for v in lbs + ubs])
    conflict = separation is not None and separation > max(1e-6, 1e-8 * scale)
    raw_separation = max(raw_lbs) - min(ubs) if raw_lbs and ubs else None
    raw_scale = max([1] + [abs(v) for v in raw_lbs + ubs])
    untrusted_conflict = bool(raw_separation is not None and
        raw_separation > max(1e-6, 1e-8 * raw_scale) and
        any(not bound_certified(r) and finite(r.get('lb')) and
            r['lb'] - min(ubs) > max(1e-6, 1e-8 * raw_scale)
            for r in (sfdcr, gurobi)))
    for a, b in ((sfdcr, gurobi), (gurobi, sfdcr)):
        conflict |= bool(a.get('status') == 5 and a.get('consistent') and
                         b.get('feasible') and b.get('rounded_feasible'))
    valid = all(bound_certified(r) and
                all(r.get(k) for k in ('closed','consistent','feasible','rounded_feasible'))
                for r in (sfdcr, gurobi))
    return dict(routing_model_match=True, bound_separation=separation, bound_conflict=conflict,
                uncertified_bound_conflict=untrusted_conflict,
                raw_bound_separation=raw_separation,
                both_closed=bool(valid and not conflict),
                speedup_gurobi_over_sfdcr=(gurobi['seconds'] / sfdcr['seconds']
                    if valid and not conflict and sfdcr['seconds'] > 0 else None))


def aggregate_attempts(attempts, accept=None):
    selected = next((r for r in reversed(attempts)
                     if r.get('closed') and (accept is None or accept(r))),
                    attempts[-1] if attempts else {})
    selected = dict(selected)
    selected['selected_attempt_seconds'] = selected.get('seconds')
    for key in ('seconds', 'setup_seconds', 'total_seconds', 'wall_seconds'):
        selected[key] = sum(r.get(key, 0) for r in attempts)
    selected['attempts'] = len(attempts)
    selected['attempt_logs'] = [r.get('log_file') for r in attempts]
    selected['attempt_statuses'] = [r.get('native_status') for r in attempts]
    selected['numerical_warnings'] = [line for r in attempts
                                      for line in r.get('numerical_warnings', [])]
    selected['logging_ok'] = bool(attempts) and all(r.get('logging_ok') for r in attempts)
    if not selected['logging_ok']:
        selected['consistent'] = selected['closed'] = False
    return selected


def gurobi_compatible(result, peers):
    return not any(compare(peer, result)['bound_conflict'] for peer in peers)


def gurobi_needs_retry(result, peers):
    # Retries cannot repair missing logs, changed inputs or configuration
    # mistakes. Certified infeasibility is retained unless a witness refutes it.
    if (result.get('interrupted') or result.get('configuration_error') or
            not result.get('input_unchanged') or not result.get('logging_ok')):
        return False
    if not gurobi_compatible(result, peers):
        return True
    if result.get('status') == 5 and result.get('consistent'):
        return False
    return result.get('native_status') in (2, 4, 12, 13) and not (
        result.get('closed') and result.get('consistent') and bound_certified(result))


def aggregate_gurobi_attempts(attempts, peers):
    result = aggregate_attempts(attempts, lambda r: r.get('consistent') and
                                bound_certified(r) and gurobi_compatible(r, peers))
    result['attempt_results'] = attempts
    return result


def parameter_overlay(base, overlay):
    """Apply a .prm override while retaining one value per parameter."""
    values = {}
    for line in overlay.splitlines():
        entry = line.split('#', 1)[0].split(maxsplit=1)
        if not entry:
            continue
        if len(entry) != 2 or entry[0] in values:
            raise ValueError('invalid or duplicate parameter override: ' + line)
        values[entry[0]] = entry[1]
    lines = [line for line in base.splitlines()
             if not line.split() or line.split()[0] not in values]
    lines.extend(name + ' ' + value for name, value in values.items())
    return '\n'.join(lines) + '\n'


def compare_three(dfs, bestfirst, gurobi):
    dg, bg, db = compare(dfs, gurobi), compare(bestfirst, gurobi), compare(dfs, bestfirst)
    # Check DFS against BestFirst too: a wide Gurobi interval can overlap two
    # mutually inconsistent RABaX intervals.
    db.pop('speedup_gurobi_over_sfdcr')
    conflict = any(r['bound_conflict'] for r in (dg, bg, db))
    return dict(all_closed=all(r['both_closed'] for r in (dg, bg, db)),
                bound_conflict=conflict,
                uncertified_bound_conflict=any(r.get('uncertified_bound_conflict', False)
                                               for r in (dg, bg, db)),
                comparisons=dict(dfs_vs_gurobi=dg, bestfirst_vs_gurobi=bg,
                                 dfs_vs_bestfirst=db),
                speedup_gurobi_over_dfs=None if conflict else dg['speedup_gurobi_over_sfdcr'],
                speedup_gurobi_over_bestfirst=None if conflict else bg['speedup_gurobi_over_sfdcr'])


def cut_configuration(text, initial=None, maximum=None):
    """Apply explicit budgets to a frozen copy of the user's inner config."""
    lines = text.splitlines()
    values = {}
    for name, override in [('intInitialCuts', initial), ('intMaxCuts', maximum)]:
        matches = [i for i, line in enumerate(lines) if line.split()[:1] == [name]]
        if len(matches) != 1:
            raise ValueError('expected exactly one ' + name + ' in InnerBSCfg.txt')
        i = matches[0]
        value = int(lines[i].split()[1]) if override is None else override
        if value < 0:
            raise ValueError(name + ' must be nonnegative (0 means unlimited)')
        lines[i] = name + ' ' + str(value)
        values[name] = value
    return '\n'.join(lines) + '\n', values


def reoptimization_configuration(text, override=None, name='intReoptStrategy', allowed=(0, 1, 2)):
    lines = text.splitlines()
    matches = [i for i, line in enumerate(lines) if line.split()[:1] == [name]]
    if len(matches) != 1:
        raise ValueError('expected exactly one ' + name + ' in InnerBSCfg.txt')
    i = matches[0]
    value = int(lines[i].split()[1]) if override is None else override
    if value < 0 or (allowed is not None and value not in allowed):
        raise ValueError('invalid ' + name)
    lines[i] = name + ' ' + str(value)
    return '\n'.join(lines) + '\n', value


def needs_refinement(row):
    # Like nightly: retry valid open results, never closed/infeasible/errors.
    return bool(row.get('consistent') and row.get('logging_ok') and
                row.get('input_unchanged') and not row.get('interrupted') and
                not row.get('closed') and row.get('status') in (10, 11, 12, 20))


def accuracy_configuration(text, accuracy):
    if accuracy is None:
        return text
    lines = text.splitlines()
    for name in ('dblAbsAcc', 'dblRelAcc'):
        matches = [i for i, line in enumerate(lines) if line.split()[:1] == [name]]
        if len(matches) != 1:
            raise ValueError('expected exactly one ' + name)
        lines[matches[0]] = name + ' ' + str(accuracy)
    return '\n'.join(lines) + '\n'


def compare_selected(results, modes):
    if set(modes)=={'dfs','bestfirst','gurobi'}:
        return compare_three(results['dfs'],results['bestfirst'],results['gurobi'])
    from itertools import combinations
    pairs={a+'_vs_'+b:compare(results.get(a,{}),results.get(b,{})) for a,b in combinations(modes,2)}
    for value in pairs.values():value.pop('speedup_gurobi_over_sfdcr',None)
    return dict(all_closed=all(results.get(m,{}).get('closed',False) for m in modes),
                bound_conflict=any(x['bound_conflict'] for x in pairs.values()),
                uncertified_bound_conflict=any(x.get('uncertified_bound_conflict',False) for x in pairs.values()),
                comparisons=pairs)

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--data', type=Path, default=PROJECT / 'SingleFlowDCRBlock/data/subsolver_comparison')
    ap.add_argument('--exe', type=Path, default=PROJECT / 'build-sfdcr-compare/SFDCR_compare')
    ap.add_argument('--output-root', type=Path, default=SUITE / 'log/comparison-new-sfdcr-gurobi')
    ap.add_argument('--jobs', type=int, default=8, help='max concurrently active instances/processes')
    ap.add_argument('--seconds', type=float, default=60, help='RABaX quick instance budget')
    ap.add_argument('--node-seconds', type=float, default=5)
    ap.add_argument('--refine-seconds', type=float, default=300)
    ap.add_argument('--refine-node-seconds', type=float, default=10)
    ap.add_argument('--accuracy', type=float, help='same absolute/relative objective gap for both trees and Gurobi, in original objective units')
    ap.add_argument('--relaxation-accuracy', type=float, help='absolute/relative gap of the SFDCR node relaxation')
    ap.add_argument('--initial-cuts', type=int, help='override intInitialCuts in the frozen config; 0=unlimited')
    ap.add_argument('--max-cuts', type=int, help='override intMaxCuts in the frozen config; 0=unlimited')
    ap.add_argument('--reopt-strategy', type=int, choices=(0, 1, 2), help='0=legacy outer search, 1=original unified master, 2=adaptive unified master')
    ap.add_argument('--refine-stall', type=int, help='consecutive splits without significant cumulative bound progress; 0=disabled')
    ap.add_argument('--spt-search', type=int, choices=(0, 1), help='adaptive master: 0=previous cutoff search, 1=bidirectional search')
    ap.add_argument('--dual-confirmations', type=int, help='maximum extra midpoint confirmations, 0=disabled')
    ap.add_argument('--pattern', action='append', default=[])
    ap.add_argument('--limit', type=int, default=0)
    ap.add_argument('--min-free-gb', type=float, default=2)
    ap.add_argument('--plan', action='store_true')
    ap.add_argument('--solvers', nargs='+', choices=('dfs','bestfirst','gurobi'), default=['dfs','bestfirst','gurobi'])
    args = ap.parse_args()
    solver_modes = tuple(dict.fromkeys(args.solvers))
    for key in ('accuracy', 'relaxation_accuracy'):
        value = getattr(args, key)
        if value is not None and (not math.isfinite(value) or value <= 0):
            ap.error(key + ' must be finite and positive')
    try:
        inner_config, cut_budgets = cut_configuration(
            (SUITE / 'compare/InnerBSCfg.txt').read_text(), args.initial_cuts, args.max_cuts)
        inner_config, reopt_strategy = reoptimization_configuration(inner_config, args.reopt_strategy)
        inner_config, refine_stall = reoptimization_configuration(inner_config, args.refine_stall, 'intRefineStall', None)
        inner_config, spt_search = reoptimization_configuration(inner_config, args.spt_search, 'intSPTSearch', (0, 1))
        inner_config, dual_confirmations = reoptimization_configuration(inner_config, args.dual_confirmations, 'intDualConfirmations', None)
        inner_config = accuracy_configuration(inner_config, args.relaxation_accuracy)
    except ValueError as error:
        ap.error(str(error))
    if args.jobs < 1 or args.limit < 0 or not math.isfinite(args.min_free_gb) or args.min_free_gb < 0:
        ap.error('invalid jobs, limit or disk threshold')
    for key in ('seconds', 'node_seconds', 'refine_seconds', 'refine_node_seconds'):
        if not math.isfinite(getattr(args, key)) or getattr(args, key) <= 0:
            ap.error(key + ' must be finite and positive')
    data, output = args.data.resolve(strict=True), args.output_root.resolve()
    if output.is_relative_to(data):
        ap.error('output must be outside the input dataset')
    critical_cases = json.loads((SUITE / 'compare/critical-cases.json').read_text())
    exact_patterns = {p for p in args.pattern if not any(c in p for c in '*?[')}
    wildcard_patterns = [p for p in args.pattern if p not in exact_patterns]
    def selected(path):
        if not args.pattern:
            return True
        key = str(path.relative_to(data))
        return key in exact_patterns or any(fnmatch.fnmatch(key, p) for p in wildcard_patterns)
    paths = sorted(p for p in data.rglob('*.nc4') if p.is_file() and not p.is_symlink()
                   and '__MACOSX' not in p.parts and not p.name.startswith('._')
                   and selected(p))
    if args.limit:
        paths = paths[:args.limit]
    if not paths:
        ap.error('no inputs selected')
    plan = dict(routing_model='single_simple_path', branching='two_arc_closures', instances=len(paths), jobs=args.jobs, trees=['DFS', 'BestFirst'],
                solvers=[{'dfs':'DFS','bestfirst':'BestFirst','gurobi':'Gurobi'}[m] for m in solver_modes],
                scheduling='global quick pass, then refine unresolved SFDCR results; rotated order within each instance',
                threads_per_solver=1, inherit_bounds=1, gurobi_seconds='unlimited',
                gurobi_retry_overlays=[p.name for p in sorted((SUITE / 'compare').glob('Gurobi-retry-*.prm'))],
                gurobi_retry_trigger='numerical termination, failed validation or incompatible bound',
                cut_budgets=cut_budgets, reopt_strategy=reopt_strategy, spt_search=spt_search, dual_confirmations=dual_confirmations, refine_stall=refine_stall,
                sfdcr_quick_seconds=args.seconds, sfdcr_node_seconds=args.node_seconds,
                sfdcr_refine_seconds=args.refine_seconds,
                sfdcr_refine_node_seconds=args.refine_node_seconds,
                objective_accuracy=args.accuracy,
                relaxation_accuracy=args.relaxation_accuracy,
                scaling=dict(rate=10000, delay=10, objective_divisor=100000),
                timing='compute/optimize only; all RABaX attempts accumulated; setup and wall separate')
    print(json.dumps(plan, indent=2), flush=True)
    if args.plan:
        return 0
    exe = args.exe.resolve(strict=True)
    cache = exe.parent / 'CMakeCache.txt'
    if not cache.exists() or 'CMAKE_BUILD_TYPE:STRING=Release' not in cache.read_text():
        ap.error('a Release build is required')
    for name in ('compare/compare.cpp', 'compare/scaled_dcr_model.h', '../../SingleFlowDCRBlock/src/SFDCRBRelaxationSolver.cpp',
                 '../../SingleFlowDCRBlock/src/SFDCRCertifiedMaster.cpp',
                 '../../SingleFlowDCRBlock/include/SFDCRBRelaxationSolver.h',
                 '../../SingleFlowDCRBlock/src/BenBound.cpp',
                 '../../SingleFlowDCRBlock/include/BenBound.h',
                 '../../SingleFlowDCRBlock/include/SingleFlowDCRBendersSolver.h',
                 '../../SingleFlowDCRBlock/src/SingleFlowDCRBlock.cpp',
                 '../../SingleFlowDCRBlock/include/SingleFlowDCRBlock.h',
                 '../../SingleFlowDCRBlock/src/DCRLagrangianSolver.cpp',
                 '../../SingleFlowDCRBlock/include/DCRLagrangianSolver.h',
                 '../../SingleFlowDCRBlock/src/DCRReoptimization.cpp',
                 '../../SingleFlowDCRBlock/src/SPT.cpp',
                 '../../SingleFlowDCRBlock/src/SPTReoptimization.cpp',
                 '../../SingleFlowDCRBlock/include/SPT.h',
                 '../../SingleFlowDCRBlock/include/DCRAffineMaster.h',
                 '../../SingleFlowDCRBlock/include/DCRCertificate.h',
                 '../../SingleFlowDCRBlock/include/DCRDeadline.h'):
        if (SUITE / name).stat().st_mtime > exe.stat().st_mtime:
            ap.error('rebuild SFDCR_compare: source is newer than executable: ' + name)
    output.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix=datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ-'), dir=output))
    print('RUN_DIRECTORY=' + str(run), flush=True)
    frozen, env, fingerprints = freeze(exe, run)
    shutil.copy2(__file__, run / 'runner.py')
    shutil.copytree(SUITE / 'compare', run / 'configs', ignore=shutil.ignore_patterns('__pycache__'))
    (run / 'configs/InnerBSCfg.txt').write_text(inner_config)
    for name in ('BXCfg.txt', 'BXCfg-DFS.txt', 'BXCfg-BestFirst.txt'):
        cfg = run / 'configs' / name
        cfg.write_text(accuracy_configuration(cfg.read_text(), args.accuracy))
    gurobi_base = (run / 'configs/Gurobi.prm').read_text()
    if args.accuracy is not None:
        # Native model divides the objective by 100000.
        gurobi_base = parameter_overlay(gurobi_base,
            f'MIPGap {args.accuracy}\nMIPGapAbs {args.accuracy / 100000}\n')
        (run / 'configs/Gurobi.prm').write_text(gurobi_base)
    gurobi_retries = [parameter_overlay(gurobi_base, p.read_text())
                      for p in sorted((run / 'configs').glob('Gurobi-retry-*.prm'))]
    shutil.copy2(cache, run / 'CMakeCache.txt')
    hashes = {str(p.relative_to(data)): digest(p) for p in paths}
    write_json(run / 'inputs.json', hashes)
    sources = ['SingleFlowDCRBlock/src/SFDCRBRelaxationSolver.cpp',
               'SingleFlowDCRBlock/src/SFDCRCertifiedMaster.cpp',
               'SingleFlowDCRBlock/include/SFDCRBRelaxationSolver.h',
               'SingleFlowDCRBlock/src/BenBound.cpp',
               'SingleFlowDCRBlock/include/BenBound.h',
               'SingleFlowDCRBlock/include/SingleFlowDCRBendersSolver.h',
               'SingleFlowDCRBlock/src/SingleFlowDCRBlock.cpp',
               'SingleFlowDCRBlock/include/SingleFlowDCRBlock.h',
               'SingleFlowDCRBlock/src/DCRLagrangianSolver.cpp',
               'SingleFlowDCRBlock/include/DCRLagrangianSolver.h',
               'SingleFlowDCRBlock/src/DCRReoptimization.cpp',
               'SingleFlowDCRBlock/src/SPT.cpp',
               'SingleFlowDCRBlock/src/SPTReoptimization.cpp',
               'SingleFlowDCRBlock/include/SPT.h',
               'SingleFlowDCRBlock/include/DCRAffineMaster.h',
               'SingleFlowDCRBlock/include/DCRCertificate.h',
               'SingleFlowDCRBlock/include/DCRDeadline.h',
               'tests/SingleFlowDCRBlock/run_comparison.py',
               'tests/SingleFlowDCRBlock/compare/compare.cpp',
               'tests/SingleFlowDCRBlock/compare/scaled_dcr_model.h']
    write_json(run / 'metadata.json', dict(plan=plan, argv=os.sys.argv, data=str(data),
               fingerprints=fingerprints, source_sha256={k: digest(PROJECT / k) for k in sources}))
    if 'gurobi' in solver_modes:
        check = subprocess.run([str(frozen), '--check-license'], cwd=run, env=env,
                               capture_output=True, text=True)
        (run / 'license-check.log').write_text(check.stdout + check.stderr)
        if check.returncode:
            write_json(run / 'summary.json', dict(planned=len(paths), attempted=0,
                                                 stop_reason='license_check_failed'))
            print('License check failed: ' + str(run / 'license-check.log'), flush=True)
            return 2
    stop = threading.Event()
    def stop_requested(signum, frame):
        stop.set()
    signal.signal(signal.SIGTERM, stop_requested)
    signal.signal(signal.SIGINT, stop_requested)

    def attempt(path, folder, mode, budget, node_budget=None, strategy=None,
                gurobi_parameters=None):
        folder.mkdir(parents=True)
        # Live alias to the native log; no duplicate of large relaxation logs.
        (folder / 'solver.log').symlink_to('sfdcr.log' if mode == 'sfdcr' else 'gurobi.log')
        for name in ('BSPar.txt', 'BXCfg.txt', 'InnerBSCfg.txt', 'Gurobi.prm'):
            shutil.copy2(run / 'configs' / name, folder / name)
        if strategy:
            shutil.copy2(run / 'configs' / ('BXCfg-' + strategy + '.txt'), folder / 'BXCfg.txt')
        if gurobi_parameters is not None:
            (folder / 'Gurobi.prm').write_text(gurobi_parameters)
        if node_budget:
            cfg = folder / 'InnerBSCfg.txt'
            text = cfg.read_text().replace('2\ndblAbsAcc', '3\ndblMaxTime ' + str(node_budget) + '\ndblAbsAcc')
            cfg.write_text(text)
        cmd = [str(frozen), mode, str(path), 'BSPar.txt' if mode == 'sfdcr' else 'Gurobi.prm', str(budget)]
        write_json(folder / 'command.json', cmd)
        before = digest(path)
        if before != hashes[str(path.relative_to(data))]:
            raise RuntimeError('input changed before solve')
        start = time.monotonic()
        interrupted = False
        with (folder / 'stdout.log').open('w') as stdout, (folder / 'stderr.log').open('w') as stderr:
            proc = subprocess.Popen(cmd, cwd=folder, env=env, stdout=stdout,
                                    stderr=stderr, start_new_session=True)
            while proc.poll() is None:
                if stop.wait(.1):
                    interrupted = True
                    try:
                        os.killpg(proc.pid, signal.SIGTERM)
                        proc.wait(timeout=3)
                    except subprocess.TimeoutExpired:
                        os.killpg(proc.pid, signal.SIGKILL)
                    except ProcessLookupError:
                        pass
                    break
            code = proc.wait()
        # No automatic process deadline is imposed, especially on Gurobi.
        row = next((json.loads(l) for l in reversed((folder / 'stdout.log').read_text().splitlines())
                    if l.startswith('{')), {})
        row.update(returncode=code, wall_seconds=time.monotonic() - start,
                   input_unchanged=digest(path) == before,
                   directory=str(folder.relative_to(run)), interrupted=interrupted,
                   instance_budget=budget, node_budget=node_budget, attempts=1)
        row['numerical_warnings'] = [line for line in (folder / 'stdout.log').read_text().splitlines()
                                     if any(s in line for s in ('Warning:', 'Numeric error',
                                                               'Sub-optimal termination'))]
        logs = audit_logs(folder, mode, row.get('nodes', 0))
        write_json(folder / 'logs.json', logs)
        row['logging_ok'] = logs['logging_ok']
        row['log_file'] = str((folder / 'solver.log').relative_to(run))
        if row.get('routing_model') != 'single_simple_path':
            row['configuration_error'] = 'expected the single-simple-path formulation'
        if strategy and row.get('strategy') != strategy:
            row['configuration_error'] = 'solver did not confirm requested strategy ' + strategy
        if (code or not row['input_unchanged'] or interrupted or not row['logging_ok']
                or row.get('configuration_error')):
            row['closed'] = False
            row['consistent'] = False
        write_json(folder / 'result.json', row)
        return row

    def execute(item, phase):
        index, path = item
        key = str(path.relative_to(data));case = run / 'instances' / Path(key).with_suffix('')
        results = {} if phase == 'quick' else {
            name: rows[key][name] for name in solver_modes}
        order = list(solver_modes)
        order = order[index % len(order):] + order[:index % len(order)]
        for label in order:
            if stop.is_set():
                break
            if phase == 'refine' and (label == 'gurobi' or not needs_refinement(results[label])):
                continue
            if label == 'gurobi':
                results[label] = attempt(path, case / 'gurobi', 'gurobi', 'unlimited')
            else:
                current = attempt(path, case / (label + '-' + phase), 'sfdcr',
                    args.seconds if phase == 'quick' else args.refine_seconds,
                    args.node_seconds if phase == 'quick' else args.refine_node_seconds,
                    'DFS' if label == 'dfs' else 'BestFirst')
                results[label] = aggregate_attempts(
                    [current] if phase == 'quick' else [results[label], current])
        if 'gurobi' in results:
            peers = [results[m] for m in ('dfs', 'bestfirst') if m in results]
            trials = results['gurobi'].get('attempt_results', [results['gurobi']])
            results['gurobi'] = aggregate_gurobi_attempts(trials, peers)
            for retry in range(len(trials) - 1, len(gurobi_retries)):
                if stop.is_set() or not gurobi_needs_retry(results['gurobi'], peers):
                    break
                trials.append(attempt(path, case / ('gurobi-retry-' + str(retry + 1)),
                                      'gurobi', 'unlimited',
                                      gurobi_parameters=gurobi_retries[retry]))
                results['gurobi'] = aggregate_gurobi_attempts(trials, peers)
        pair = compare_selected(results, solver_modes)
        row = dict(instance=key, phase=phase,
                   critical_case=(critical_cases.index(key)+1 if key in critical_cases else None),
                   sha256=hashes[key], **results, **pair)
        write_json(case / 'comparison.json', row)
        return row

    rows = {}
    last_summary = 0.0
    def summary(final=False, reason='completed'):
        nonlocal last_summary
        now = time.monotonic()
        # Re-scanning all previous rows per completion stalls dispatch on
        # large suites. Events still log every result; refresh the live
        # aggregate once per second and always write the final aggregate.
        if not final and now - last_summary < 1:
            return
        last_summary = now
        write_json(run / 'summary.json', dict(counter_scope='unique_instances_in_this_run', planned=len(paths), attempted=len(rows),
                   all_closed=sum(r.get('all_closed', False) for r in rows.values()),
                   closed_by_solver={m: sum(bool(r.get(m, {}).get('closed')) for r in rows.values())
                                     for m in solver_modes},
                   bound_conflicts=sum(r.get('bound_conflict', False) for r in rows.values()),
                   uncertified_bound_conflicts=sum(r.get('uncertified_bound_conflict', False)
                                                   for r in rows.values()),
                   numerical_warning_cases=sum(bool(r.get('gurobi', {}).get('numerical_warnings')) for r in rows.values()),
                   logging_failures=sum(not all(r.get(m, {}).get('logging_ok')
                                                for m in solver_modes) for r in rows.values()),
                   classifications=dict(Counter('error' if 'error' in r else
                     'bound_conflict' if r['bound_conflict'] else 'all_closed' if r['all_closed']
                     else 'open' if all(r.get(m, {}).get('consistent') for m in solver_modes)
                     else 'invalid_or_solver_error' for r in rows.values())), final=final,
                   stop_reason=reason if final else 'running'))
    fields = ['instance', 'phase', 'critical_case', 'all_closed', 'bound_conflict',
              'uncertified_bound_conflict',
              'speedup_gurobi_over_dfs', 'speedup_gurobi_over_bestfirst', 'error']
    fields += [mode+'_'+key for mode in solver_modes
               for key in ('seconds','lb','ub','attempts','strategy','threads','status','nodes',
                           'cost','feasible','rounded_feasible','logging_ok','log_file')]
    def snapshot_results():
        # Unique final row per instance; replace reports atomically per pass.
        jp, cp = run / 'results.jsonl.tmp', run / 'results.csv.tmp'
        with jp.open('w') as jf, cp.open('w', newline='') as cf:
            writer = csv.DictWriter(cf, fields);writer.writeheader()
            for row in rows.values():
                jf.write(json.dumps(row, allow_nan=False) + '\n')
                flat = {k: row.get(k) for k in fields}
                for mode in solver_modes:
                    for key in ('seconds', 'lb', 'ub', 'attempts', 'strategy', 'threads',
                                'status', 'nodes', 'cost', 'feasible', 'rounded_feasible',
                                'logging_ok', 'log_file'):
                        flat[mode + '_' + key] = row.get(mode, {}).get(key)
                writer.writerow(flat)
        jp.replace(run / 'results.jsonl');cp.replace(run / 'results.csv')

    reason = 'completed'
    snapshot_results()
    with (run / 'events.jsonl').open('w', buffering=1) as events, \
         (run / 'progress.log').open('w', buffering=1) as progress:
        summary()
        start_line = f'instances 0/{len(paths)} phase=start'
        progress.write(start_line + '\n');print(start_line, flush=True)
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            for phase in ('quick', 'refine'):
                items = [(i, p) for i, p in enumerate(paths) if phase == 'quick' or
                    (str(p.relative_to(data)) in rows and any(needs_refinement(
                        rows[str(p.relative_to(data))].get(m, {})) for m in solver_modes if m != 'gurobi'))]
                progress.write(f'[phase] {phase} inputs={len(items)}\n')
                todo = iter(items);pending = {};exhausted = False
                phase_done = 0
                while pending or not exhausted:
                    while len(pending) < args.jobs and not exhausted:
                        if stop.is_set():
                            exhausted = True;reason = 'signal';break
                        if shutil.disk_usage(run).free < args.min_free_gb * 1024**3:
                            exhausted = True;reason = 'disk_space';break
                        item = next(todo, None)
                        if item is None:
                            exhausted = True;break
                        pending[pool.submit(execute, item, phase)] = item[1]
                    if not pending:
                        break
                    done, _ = wait(pending, timeout=.5, return_when=FIRST_COMPLETED)
                    for future in done:
                        path = pending.pop(future);key = str(path.relative_to(data))
                        try:
                            row = future.result()
                        except Exception as e:
                            row = dict(rows.get(key, {}), instance=key, phase=phase, error=str(e))
                        rows[key] = row
                        phase_done += 1
                        events.write(json.dumps(row, allow_nan=False) + '\n')
                        summary()
                        line = (f"instances {len(rows)}/{len(paths)} phase={phase} "
                                f"phase_attempt={phase_done}/{len(items)} {row['instance']} "
                                f"all_closed={row.get('all_closed')} "
                                f"conflict={row.get('bound_conflict')} error={row.get('error', '')}")
                        progress.write(line + '\n');print(line, flush=True)
                snapshot_results()
                if stop.is_set():
                    reason = 'signal'
                if reason != 'completed':
                    break
        summary(True, reason)
    write_json(run / 'not_run.json', [k for k in hashes if k not in rows])
    print('FINISHED ' + (run / 'summary.json').read_text(), flush=True)
    return int(any('error' in r or r.get('bound_conflict') or
                   not all(r.get(m, {}).get('consistent') for m in solver_modes) for r in rows.values()))


if __name__ == '__main__':
    raise SystemExit(main())
