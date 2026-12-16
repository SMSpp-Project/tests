#!/usr/bin/env python3
"""Run SFDCR DFS/BestFirst and MFDCR RaBAX/SFDCR, with a final audit."""
import argparse,json,os,signal,subprocess,time,threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
S=Path(__file__).resolve().parent
P=S.parent.parent
def read(p):
    try:return json.loads(p.read_text())
    except (OSError,ValueError):return {}
def write(p,x):
    tmp=p.with_suffix('.tmp');tmp.write_text(json.dumps(x,indent=2)+'\n');tmp.replace(p)
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--run-directory',required=True,type=Path)
    ap.add_argument('--jobs',type=int,default=32)
    ap.add_argument('--bundle-workers',type=int,nargs='+',default=[1,2,4])
    ap.add_argument('--limit',type=int,default=0)
    a=ap.parse_args()
    if a.jobs<1 or min(a.bundle_workers)<1 or max(a.bundle_workers)>a.jobs:ap.error('invalid concurrency')
    root=a.run_directory.resolve();root.mkdir(exist_ok=True,parents=True)
    status=dict(state='preparing',jobs=a.jobs,bundle_workers=a.bundle_workers,stages={})
    active={};stopped=False;lock=threading.Lock()
    def publish():
        with lock:write(root/'status.json',status)
    def stop(*_):
        nonlocal stopped
        stopped=True
        for proc in list(active.values()):
            if proc.poll() is None:proc.send_signal(signal.SIGTERM)
    signal.signal(signal.SIGTERM,stop);signal.signal(signal.SIGINT,stop)
    def execute(name,command):
        if stopped:return None
        folder=root/name;folder.mkdir(exist_ok=True,parents=True)
        write(folder/'command.json',command)
        status['state']=name;publish()
        with (folder/'console.log').open('w') as log:
            proc=subprocess.Popen(command,stdout=log,stderr=subprocess.STDOUT);active[name]=proc
            while proc.poll() is None:
                dirs=sorted(folder.glob('20*'))
                if dirs:status['stages'][name]=dict(directory=str(dirs[0]),summary=read(dirs[0]/'summary.json'))
                publish();time.sleep(2)
        dirs=sorted(folder.glob('20*'))
        status['stages'][name]=dict(returncode=proc.returncode,directory=str(dirs[0]) if dirs else None,summary=read(dirs[0]/'summary.json') if dirs else {})
        publish()
        print(name+' finished, exit='+str(proc.returncode),flush=True)
        return dirs[0] if dirs else None
    subset=['--limit',str(a.limit)] if a.limit else []
    print('RUN_DIRECTORY='+str(root),flush=True)
    mf=execute('MFDCR-prepared',['python3',str(S/'run_multiflow_rabax.py'),'--exe',str(P/'build-mfdcr-compare/tests/SingleFlowDCRBlock/MultiFlowDCRBlock_test'),'--output-root',str(root/'MFDCR-prepared'),'--prepare-only','--variant','sfdcr',*subset])
    if not mf or status['stages']['MFDCR-prepared']['returncode']:
        audit=dict(completed=False,checks_passed=False,errors=['MFDCR preparation failed'])
        write(root/'audit.json',audit);status.update(state='failed',audit=audit);publish();return 2
    names=['SFDCR']+['MFDCR-w'+str(w) for w in dict.fromkeys(a.bundle_workers)]
    with ThreadPoolExecutor(max_workers=2) as pool:
        future=None
        if not stopped:
            future=pool.submit(execute,'SFDCR',['python3',str(S/'run_comparison.py'),'--solvers','dfs','bestfirst','--jobs',str(a.jobs),'--output-root',str(root/'SFDCR'),*subset])
        for workers in dict.fromkeys(a.bundle_workers):
            if stopped:break
            name='MFDCR-w'+str(workers)
            execute(name,['python3',str(mf/'sources/run_multiflow_rabax.py'),'--snapshot-from',str(mf),'--exe',str(P/'build-mfdcr-compare/tests/SingleFlowDCRBlock/MultiFlowDCRBlock_test'),'--data',str(P/'SingleFlowDCRBlock/data/nc4/multi'),'--variant','sfdcr','--profile','--jobs',str(max(1,a.jobs//workers)),'--bundle-threads',str(workers),'--output-root',str(root/name),*subset])
        if future:future.result()
    failures=[];details={};mf_results={}
    for name in names:
        stage=status['stages'].get(name,{})
        directory=Path(stage['directory']) if stage.get('directory') else None
        summary=read(directory/'summary.json') if directory else {}
        details[name]=summary
        if stage.get('returncode')!=0:failures.append(name+': nonzero exit or not run')
        if not summary.get('final') or summary.get('attempted')!=summary.get('planned'):failures.append(name+': incomplete')
        if name=='SFDCR':
            for key in ('bound_conflicts','logging_failures'):
                if summary.get(key):failures.append(name+': '+key)
            if directory and (directory/'results.jsonl').exists():
                for line in (directory/'results.jsonl').read_text().splitlines():
                    row=json.loads(line)
                    if 'gurobi' in row:failures.append(name+': unexpected Gurobi result');break
                    for mode in ('dfs','bestfirst'):
                        if not row.get(mode,{}).get('input_unchanged'):failures.append(name+': changed input');break
        else:
            if summary.get('errors'):failures.append(name+': solver/validation errors')
            if directory:
                for row in read(directory/'results.json') or []:
                    mf_results.setdefault(row['instance'],[]).append(row)
    import math
    conflicts=[]
    for instance,rows in mf_results.items():
        lower=[r['lb'] for r in rows if r.get('returncode')==0 and isinstance(r.get('lb'),(float,int)) and math.isfinite(r['lb'])]
        upper=[r['ub'] for r in rows if r.get('strictly_feasible') and isinstance(r.get('ub'),(float,int)) and math.isfinite(r['ub'])]
        scale=max([1]+[abs(v) for v in lower+upper])
        if (lower and upper and max(lower)>min(upper)+1e-6*scale) or (upper and any(r.get('status')==5 for r in rows)):
            conflicts.append(instance)
    if conflicts:failures.append('MFDCR: incompatible bounds across worker counts')
    audit=dict(completed=not stopped,errors=failures,bound_conflicts=conflicts,checks_passed=not stopped and not failures,results=details)
    write(root/'audit.json',audit);status.update(state='interrupted' if stopped else 'finished',audit=audit);publish()
    print(json.dumps(audit,indent=2),flush=True)
    return int(stopped or bool(failures))
if __name__=='__main__':raise SystemExit(main())
