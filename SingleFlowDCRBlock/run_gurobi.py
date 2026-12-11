#!/usr/bin/env python3
"""Gurobi-only SFDCR exports: one thread per instance, no automatic time limits."""
import argparse
from collections import Counter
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

SUITE = Path(__file__).resolve().parent
PROJECT = SUITE.parent.parent
GUROBI_LICENSE = Path('/home/filippo/gurobi.lic')
MODULES = ('libSMS++','libSingleFlowDCRBlock','libMILPSolver','libgurobi')
FIELDS = ['instance','classification','returncode','solver','status','lb','ub','gap_percent',
          'seconds','wall_seconds','threads','time_limit','verified','logging_ok',
          'input_unchanged','sha256','directory','error']


def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda:f.read(1024*1024),b''):
            h.update(chunk)
    return h.hexdigest()


def write_json(path,data):
    tmp=path.with_suffix(path.suffix+'.tmp')
    tmp.write_text(json.dumps(data,indent=2,allow_nan=False)+'\n')
    tmp.replace(path)


def linked(exe,env=None):
    r=subprocess.run(['ldd',str(exe)],env=env,capture_output=True,text=True,check=True)
    libs={}
    for line in r.stdout.splitlines():
        parts=line.split()
        if not parts:continue
        if '=>' in line and parts[0].startswith(MODULES):
            name,path=line.split('=>',1)
            libs[name.strip()]=Path(path.split()[0]).resolve(strict=True)
        elif parts[0].startswith('/') and Path(parts[0]).name.startswith(MODULES):
            path=Path(parts[0]).resolve(strict=True)
            libs[Path(parts[0]).name]=path
    if not all(any(n.startswith(prefix) for n in libs) for prefix in MODULES):
        raise RuntimeError('expected SMS++, SingleFlowDCRBlock, MILPSolver and Gurobi shared libraries')
    if 'libBranchAndXSolver' in r.stdout:
        raise RuntimeError('use the dedicated Gurobi-only build, without BranchAndXSolver')
    return r.stdout,libs


def snapshot(exe,run):
    libdir=run/'runtime/lib';libdir.mkdir(parents=True)
    text,libs=linked(exe);(run/'runtime/ldd-original.txt').write_text(text)
    target=run/'runtime'/exe.name;shutil.copy2(exe,target)
    hashes={str(target.relative_to(run)):digest(target)}
    for name,path in libs.items():
        dest=libdir/name;shutil.copy2(path,dest)
        hashes[str(dest.relative_to(run))]=digest(dest)
    # Gurobi has no SONAME on some installations, so the original ELF may
    # record its absolute /opt path. Change ONLY the private copies to load
    # the frozen library by basename; original binaries remain untouched.
    for binary in [target,*libdir.iterdir()]:
        needed=subprocess.run(['patchelf','--print-needed',str(binary)],check=True,capture_output=True,text=True)
        for name in needed.stdout.splitlines():
            if name.startswith('/') and Path(name).name.startswith('libgurobi'):
                subprocess.run(['patchelf','--replace-needed',name,Path(name).name,str(binary)],check=True)
    hashes={str(p.relative_to(run)):digest(p) for p in [target,*libdir.iterdir()]}
    env=dict(os.environ)
    env['GRB_LICENSE_FILE']=str(GUROBI_LICENSE)
    env['LD_LIBRARY_PATH']=str(libdir)+(':'+env['LD_LIBRARY_PATH'] if env.get('LD_LIBRARY_PATH') else '')
    env['OMP_NUM_THREADS']='1'
    env.pop('SFDCR_STATS',None);env.pop('DCR_TRACE_NEGATIVE',None)
    text,actual=linked(target,env)
    if any(p.parent!=libdir for p in actual.values()):
        raise RuntimeError('runtime snapshot loads a module outside runtime/lib')
    (run/'runtime/ldd-frozen.txt').write_text(text)
    return target,env,hashes


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--data',type=Path,default=PROJECT/'SingleFlowDCRBlock/data/subsolver_comparison')
    ap.add_argument('--exe',type=Path,default=PROJECT/'build-sfdcr-gurobi/SingleFlowDCRBlock_gurobi_test')
    ap.add_argument('--output-root',type=Path,default=SUITE/'log/subsolver-gurobi-1t-unlimited')
    ap.add_argument('--jobs',type=int,default=16)
    ap.add_argument('--pattern',action='append',default=[])
    ap.add_argument('--limit',type=int,default=0)
    ap.add_argument('--min-free-gb',type=float,default=2)
    ap.add_argument('--plan',action='store_true')
    args=ap.parse_args()
    if args.jobs<1 or args.limit<0 or not math.isfinite(args.min_free_gb) or args.min_free_gb<0:
        ap.error('invalid jobs, limit or minimum free space')
    data=args.data.resolve(strict=True);output=args.output_root.resolve()
    if output.is_relative_to(data):ap.error('output must be outside the input dataset')
    paths=sorted(p for p in data.rglob('*.nc4') if p.is_file() and not p.is_symlink()
                 and '__MACOSX' not in p.parts and not p.name.startswith('._')
                 and (not args.pattern or any(fnmatch.fnmatch(str(p.relative_to(data)),q) for q in args.pattern)))
    if args.limit:paths=paths[:args.limit]
    if not paths:ap.error('no inputs selected')
    plan=dict(data=str(data),instances=len(paths),jobs=args.jobs,solver='GRBMILPSolver',
              license_file=str(GUROBI_LICENSE),
              formulation='SOCP',threads_per_instance=1,time_limit='unlimited',
              watchdog=False,campaign_deadline=None)
    print(json.dumps(plan,indent=2),flush=True)
    if args.plan:return 0
    if not shutil.which('patchelf'):ap.error('patchelf is required to freeze Gurobi libraries')
    exe=args.exe.resolve(strict=True)
    if not os.access(exe,os.X_OK):ap.error('tester is not executable')
    output.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix=datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ-'),dir=output))
    print('RUN_DIRECTORY='+str(run),flush=True)
    frozen,env,fingerprints=snapshot(exe,run)
    shutil.copy2(__file__,run/'runner.py')
    shutil.copy2(SUITE/'test.cpp',run/'test.cpp')
    configs={'BSPar.txt':(SUITE/'gurobi-only/BSPar.txt').read_text(),
             'GRBCfg.txt':(SUITE/'gurobi-only/GRBCfg.txt').read_text(),
             'DCRCfg.txt':(SUITE/'DCRCfg-socp.txt').read_text()}
    (run/'configs').mkdir()
    for name,text in configs.items():(run/'configs'/name).write_text(text)
    hashes={str(p.relative_to(data)):digest(p) for p in paths}
    write_json(run/'inputs.json',hashes)
    metadata=dict(started_utc=datetime.now(timezone.utc).isoformat(),argv=sys.argv,plan=plan,
                  fingerprints=fingerprints,source_commits={})
    for module in ['SMS++','MILPSolver','SingleFlowDCRBlock','tests']:
        repo=PROJECT/module
        r=subprocess.run(['git','-C',str(repo),'rev-parse','HEAD'],capture_output=True,text=True)
        metadata['source_commits'][module]=r.stdout.strip()
        r=subprocess.run(['git','-C',str(repo),'diff','HEAD'],capture_output=True,text=True)
        (run/(module.replace('+','p')+'.diff')).write_text(r.stdout)
    cache=exe.parent/'CMakeCache.txt'
    if cache.exists():shutil.copy2(cache,run/'CMakeCache.txt')
    write_json(run/'metadata.json',metadata)
    # Fail once, before dispatch, if this environment cannot obtain a license.
    # This is not an optimization watchdog and has no time cutoff.
    check=subprocess.run([str(frozen),'--check-license'],env=env,cwd=run,
                         capture_output=True,text=True)
    (run/'license-check.log').write_text(check.stdout+check.stderr)
    if check.returncode:
        write_json(run/'summary.json',dict(planned=len(paths),attempted=0,not_run=len(paths),
                   classification={},final=True,stop_reason='license_check_failed',
                   error=(check.stderr or check.stdout).strip()))
        with (run/'not_run.csv').open('x',newline='') as f:
            w=csv.writer(f);w.writerow(['instance','sha256','reason'])
            w.writerows((key,value,'license_check_failed') for key,value in hashes.items())
        print('LICENSE_CHECK_FAILED: '+(check.stderr or check.stdout).strip(),flush=True)
        print('See '+str(run/'license-check.log'),flush=True)
        return 2
    stop=threading.Event();reason=['completed'];rows=[]
    def request_stop(signum,frame):
        reason[0]='signal_'+str(signum);stop.set()
    signal.signal(signal.SIGINT,request_stop);signal.signal(signal.SIGTERM,request_stop)
    def terminate(process):
        try:os.killpg(process.pid,signal.SIGTERM)
        except ProcessLookupError:return
        try:process.wait(timeout=1)
        except subprocess.TimeoutExpired:
            try:os.killpg(process.pid,signal.SIGKILL)
            except ProcessLookupError:pass
            process.wait()
    def execute(path):
        key=str(path.relative_to(data));case=run/'instances'/Path(key).with_suffix('')
        case.mkdir(parents=True,exist_ok=False)
        row=dict(instance=key,sha256=hashes[key],directory=str(case.relative_to(run)),classification='process_error')
        for name,text in configs.items():(case/name).write_text(text)
        command=[str(frozen),str(path),'-B','DCRCfg.txt','-S','BSPar.txt']
        (case/'command.json').write_text(json.dumps(command,indent=2)+'\n')
        if digest(path)!=hashes[key]:
            row.update(classification='input_changed',input_unchanged=False)
            return row
        child_env=dict(env);child_env['SFDCR_RESULT_JSON']='solver-result.json'
        started=time.monotonic();interrupted=False
        with (case/'stdout.log').open('x') as stdout,(case/'stderr.log').open('x') as stderr:
            p=subprocess.Popen(command,cwd=case,env=child_env,stdout=stdout,stderr=stderr,start_new_session=True)
            # No time or campaign limit: only an explicit stop can kill this process.
            delay=.01
            while p.poll() is None:
                if stop.wait(delay):
                    interrupted=True;terminate(p);break
                delay=min(.2,delay*2)
            row['returncode']=p.wait()
        row['wall_seconds']=time.monotonic()-started
        raw=case/'solver-result.json'
        if raw.exists():
            row.update(json.loads(raw.read_text()))
            row['classification']=({10:'optimal',5:'infeasible',4:'unbounded',20:'low_precision',11:'unexpected_time_stop',12:'stopped'}.get(row.get('status'),'solver_error'))
            if not row.get('verified'):row['classification']='invalid'
            elif row['returncode']:row['classification']='process_error'
            if row.get('solver')!='GRBMILPSolver' or row.get('threads')!=1 or float(row.get('time_limit',0))<1e100:
                row['classification']='configuration_error'
            lb,ub=float(row['lb']),float(row['ub'])
            if math.isfinite(lb) and math.isfinite(ub):
                row['gap_percent']=100*(ub-lb)/max(1,abs(ub))
        if interrupted:row['classification']='interrupted'
        row['input_unchanged']=digest(path)==hashes[key]
        if not row['input_unchanged']:row['classification']='input_changed'
        row['logging_ok']=(case/'gurobi.log').exists() and (case/'gurobi.log').stat().st_size>0
        if not row['logging_ok'] and row['classification']=='optimal':row['classification']='logging_error'
        write_json(case/'result.json',row)
        return row
    last_update=[float('-inf')]
    def summary(final=False):
        now=time.monotonic()
        if not final and now-last_update[0]<15:return
        last_update[0]=now
        write_json(run/'summary.json',dict(planned=len(paths),attempted=len(rows),not_run=len(paths)-len(rows),
                   classification=dict(Counter(x['classification'] for x in rows)),final=final,
                   stop_reason=reason[0],updated_utc=datetime.now(timezone.utc).isoformat()))
    with (run/'progress.log').open('x',buffering=1) as progress,(run/'results.jsonl').open('x',buffering=1) as jf,(run/'results.csv').open('x',newline='') as cf:
        writer=csv.DictWriter(cf,FIELDS,extrasaction='ignore');writer.writeheader();cf.flush()
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            todo=iter(paths);pending={};exhausted=False
            while pending or not exhausted:
                while len(pending)<args.jobs and not exhausted:
                    if stop.is_set():exhausted=True;break
                    if shutil.disk_usage(run).free<args.min_free_gb*1024**3:
                        reason[0]='disk_space';exhausted=True;break
                    path=next(todo,None)
                    if path is None:exhausted=True;break
                    pending[pool.submit(execute,path)]=path
                if not pending:break
                done,_=wait(pending,timeout=.5,return_when=FIRST_COMPLETED)
                for future in done:
                    path=pending.pop(future)
                    try:row=future.result()
                    except Exception as e:
                        row=dict(instance=str(path.relative_to(data)),classification='runner_error',error=str(e))
                    rows.append(row);jf.write(json.dumps(row,allow_nan=False)+'\n');writer.writerow(row);cf.flush()
                    line=datetime.now(timezone.utc).isoformat()+f" {len(rows)}/{len(paths)} {row['instance']}: {row['classification']}"
                    print(line,flush=True);progress.write(line+'\n');summary()
        summary(final=True)
        done={x['instance'] for x in rows}
        with (run/'not_run.csv').open('x',newline='') as f:
            w=csv.writer(f);w.writerow(['instance','sha256','reason'])
            w.writerows((k,v,reason[0]) for k,v in hashes.items() if k not in done)
        print('FINISHED '+(run/'summary.json').read_text(),flush=True)
    problems={'invalid','process_error','solver_error','runner_error','configuration_error','input_changed','logging_error','unexpected_time_stop'}
    return int(any(r['classification'] in problems for r in rows))


if __name__=='__main__':
    sys.exit(main())
