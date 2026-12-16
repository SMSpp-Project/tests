#!/usr/bin/env python3
"""MFDCR: sequential RaBAX -> LDRS -> ParallelBundle -> sequential RaBAX/SFDCR."""
import argparse
import concurrent.futures
import importlib.util
import json
import math
import os
import re
from pathlib import Path
import shutil
import signal
import subprocess
import tempfile
import threading
import time
from datetime import datetime, timezone

SUITE=Path(__file__).resolve().parent
PROJECT=SUITE.parent.parent

def write(path,value):
    tmp=path.with_suffix(path.suffix+'.tmp');tmp.write_text(json.dumps(value,indent=2)+'\n');tmp.replace(path)

def override(path,name,value):
    lines=path.read_text().splitlines();hits=[i for i,line in enumerate(lines) if line.split()[:1]==[name]]
    if len(hits)!=1:raise ValueError('expected one '+name+' in '+str(path))
    lines[hits[0]]=name+' '+str(value);path.write_text('\n'.join(lines)+'\n')

def infeasible_report(row):
    # A model reported infeasible is distinct from a numerical/validation
    # failure. Preserve the single-solver tester's raw exit code as well.
    return (row.get('status')==5 and row.get('returncode') in (0,1)
            and not row.get('has_solution') and row.get('input_unchanged')
            and not row.get('interrupted'))

def add_string_parameter(path,name,value):
    lines=[x for line in path.read_text().splitlines() if (x:=line.split('#',1)[0].strip())]
    pos=2
    for _ in range(2):pos+=1+int(lines[pos])
    count=int(lines[pos]);lines[pos]=str(count+1)
    if any(line.split()[:1]==[name] for line in lines):raise ValueError('duplicate '+name)
    lines.insert(pos+1+count,name+' '+value);path.write_text('\n'.join(lines)+'\n')

def read_profile(folder):
    path=folder/'pph.log'
    if not path.exists():return {}
    text=path.read_text(errors='replace')
    calls=re.findall(r'Call\s+\d+:\s*(\d+)\s*~\s*(\d+)\s*~\s*([\d.eE+\-]+)\s*~\s*([\d.eE+\-]+)\s*->',text)
    exact=re.findall(r'BUNDLESTAT calls \d+ iterations (\d+) evaluations (\d+) seconds ([\d.eE+\-]+) evaluation_wall_seconds ([\d.eE+\-]+)',text)
    if exact:calls=exact
    return dict(bundle_calls=len(calls),bundle_iterations=sum(int(x[0]) for x in calls),
                bundle_evaluations=sum(int(x[1]) for x in calls),
                bundle_seconds=sum(float(x[2]) for x in calls),
                oracle_evaluation_wall_seconds=sum(float(x[3]) for x in calls),
                pph_dual_seconds=sum(float(x) for x in re.findall(r'PPHSTAT iter .*? dual_time ([\d.eE+\-]+)',text)))

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--exe',type=Path,default=PROJECT/'build/tests/SingleFlowDCRBlock/MultiFlowDCRBlock_test')
    ap.add_argument('--data',type=Path,default=PROJECT/'SingleFlowDCRBlock/data/nc4/multi')
    ap.add_argument('--output-root',type=Path,default=SUITE/'log/multiflow-rabax')
    ap.add_argument('--jobs',type=int,default=1)
    ap.add_argument('--bundle-threads',type=int,default=4)
    ap.add_argument('--variant',choices=('sfdcr','gurobi-oracles','gurobi-direct'),default='sfdcr')
    ap.add_argument('--snapshot-from',type=Path,help='reuse a hash-verified campaign runtime and base configurations')
    ap.add_argument('--prepare-only',action='store_true',help='freeze current runtime/configuration without solving')
    ap.add_argument('--profile',action='store_true',help='per-instance PPH/Bundle timing and iteration logs')
    ap.add_argument('--seconds',type=float,default=60)
    ap.add_argument('--node-seconds',type=float,default=10,help='quick LDRS node cap; default: 10 seconds')
    ap.add_argument('--refine-seconds',type=float,default=300)
    ap.add_argument('--refine-node-seconds',type=float,help='refine LDRS node cap; default: scale the quick node budget with the outer budget')
    ap.add_argument('--flow-accuracy',type=float,help='override absolute/relative objective tolerance of the inner RaBAX flow oracle; physical feasibility is checked separately')
    ap.add_argument('--limit',type=int,default=0)
    ap.add_argument('--pattern',action='append',default=[])
    ap.add_argument('--plan',action='store_true')
    args=ap.parse_args()
    if args.flow_accuracy is not None and (not math.isfinite(args.flow_accuracy) or args.flow_accuracy<=0):ap.error('flow accuracy must be finite and positive')
    refine_node_seconds=(args.refine_node_seconds if args.refine_node_seconds is not None
                         else args.node_seconds*(args.refine_seconds/args.seconds) if args.seconds>0 else 0)
    if min(args.jobs,args.bundle_threads,args.seconds,args.node_seconds,args.refine_seconds)<=0 or args.limit<0 or not all(math.isfinite(x) for x in (args.seconds,args.node_seconds,args.refine_seconds)):ap.error('invalid budgets or concurrency')
    if not math.isfinite(refine_node_seconds) or refine_node_seconds<=0:ap.error('refine node budget must be finite and positive')
    paths=sorted({p.resolve() for p in args.data.rglob('*.nc4') if not args.pattern or any(p.match(q) for q in args.pattern)})
    if args.limit:paths=paths[:args.limit]
    if not paths:ap.error('no MFDCR instances selected')
    flow_accuracy={tokens[0]:float(tokens[1]) for line in ((args.snapshot_from/'base-configs/FlowBX.txt') if args.snapshot_from else (SUITE/'multiflow-rabax/FlowBX.txt')).read_text().splitlines() if (tokens:=line.split('#',1)[0].split()) and tokens[0] in ('dblAbsAcc','dblRelAcc')}
    if args.flow_accuracy is not None:flow_accuracy={name:args.flow_accuracy for name in ('dblAbsAcc','dblRelAcc')}
    plan=dict(instances=len(paths),jobs=args.jobs,bundle_threads=args.bundle_threads,outer_tree_threads=1,inner_tree_threads=1,outer_seconds_quick=args.seconds,outer_seconds_refine=args.refine_seconds,node_seconds_quick=args.node_seconds,node_seconds_refine=refine_node_seconds,flow_accuracy_override=args.flow_accuracy,flow_objective_tolerances=flow_accuracy,primal_recovery='DCRPolishSolver',gurobi_role='bundle_LP_master_only',chain=['BranchAndXSolver','LagrangianDualRelaxationSolver','ParallelBundleSolver','BranchAndXSolver','SFDCRBRelaxationSolver'])
    plan.update(variant=args.variant,profile=args.profile)
    plan['primal_validation']='outward-rounded physical checks; solver-free fixed-path polishing; strict UB recorded separately'
    plan['gurobi_bound_validation']='LP outer relaxation, outward-rounded dual residual over a finite box'
    if args.variant=='gurobi-oracles':
        plan['chain']=plan['chain'][:-2]+['ScaledGurobiDCRSolver']
        plan['gurobi_role']='bundle_LP_master_and_flow_oracles'
    if args.variant=='gurobi-direct':
        plan.update(chain=['ScaledGurobiDCRSolver'],gurobi_role='full_MFDCR',time_limit='unlimited',bundle_threads=None,inner_tree_threads=None,outer_tree_threads=None)
    print(json.dumps(plan,indent=2),flush=True)
    if args.plan:return 0
    args.output_root.mkdir(parents=True,exist_ok=True)
    run=Path(tempfile.mkdtemp(prefix=datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ-'),dir=args.output_root)).resolve()
    print('RUN_DIRECTORY='+str(run),flush=True)
    spec=importlib.util.spec_from_file_location('comparison',SUITE/'run_comparison.py');module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    if args.snapshot_from:
        origin=args.snapshot_from.resolve(strict=True)
        saved=json.loads((origin/'metadata.json').read_text())
        for name,value in saved['fingerprints'].items():
            if module.digest(origin/name)!=value:raise RuntimeError('snapshot checksum mismatch: '+name)
        shutil.copytree(origin/'runtime',run/'runtime')
        shutil.copytree(origin/'base-configs',run/'configs')
        exe=run/'runtime'/Path(saved['arguments']['exe']).name
        libdir=run/'runtime/lib'
        env=dict(os.environ,LD_LIBRARY_PATH=str(libdir),SMSpp_PLUGIN_PATH=str(libdir),OMP_NUM_THREADS='1',MFDCR_RESULT_JSON='1')
        if not env.get('GRB_LICENSE_FILE') and Path('/home/filippo/gurobi.lic').exists():env['GRB_LICENSE_FILE']='/home/filippo/gurobi.lic'
        for key in ('SFDCR_STATS','DCR_TRACE_NEGATIVE'):env.pop(key,None)
        hashes=saved['fingerprints']
    else:
        module.MODULES=tuple(x for x in module.MODULES if x!='libgurobi')+('libLagrangianDualSolver','libBundleSolver','libMILPSolver')
        _,linked_libraries=module.linked(args.exe.resolve())
        for prefix,sources in (
            ('libLagrangianDualSolver',('LagrangianDualSolver/include/PrimalProximalHeur.h','LagrangianDualSolver/src/PrimalProximalHeur.cpp','LagrangianDualSolver/include/LagrangianDualSolver.h','LagrangianDualSolver/src/LagrangianDualSolver.cpp')),
            ('libBundleSolver',('BundleSolver/src/BundleSolver.cpp',)),
            ('libSingleFlowDCRBlock',('SingleFlowDCRBlock/include/MultiFlowDCRBlock.h','SingleFlowDCRBlock/include/DCRPrimal.h','SingleFlowDCRBlock/include/DCRPolishSolver.h','SingleFlowDCRBlock/src/DCRPolishSolver.cpp','SingleFlowDCRBlock/src/MultiFlowDCRBlock.cpp','SingleFlowDCRBlock/include/SingleFlowDCRBlock.h','SingleFlowDCRBlock/src/SingleFlowDCRBlock.cpp')),
        ):
            library=next(path for name,path in linked_libraries.items() if name.startswith(prefix))
            if any((PROJECT/source).stat().st_mtime>library.stat().st_mtime for source in sources):
                ap.error('rebuild '+prefix+': primal validation sources are newer than '+str(library))
        if (SUITE/'test_multiflow.cpp').stat().st_mtime>args.exe.stat().st_mtime:
            ap.error('rebuild MultiFlowDCRBlock_test: tester source is newer than executable')
        for source in ('compare/scaled_gurobi_solver.cpp','compare/scaled_dcr_model.h','compare/scaled_dcr_certificate.h'):
            if (SUITE/source).stat().st_mtime>args.exe.stat().st_mtime:ap.error('rebuild MultiFlowDCRBlock_test: '+source+' is newer than executable')
        exe,env,hashes=module.freeze(args.exe.resolve(),run)
        # MILP backends are factory plugins, absent from the tester's ldd graph.
        # Freeze the Gurobi LP master plugin and its runtime explicitly.
        build_root=next(p for p in args.exe.resolve().parents if (p/'CMakeCache.txt').exists())
        manifest=build_root/'plugins/GRBMILPSolver.smspp'
        plugin=next((build_root/'plugins').glob('libGRBMILPSolver.so.*.*.*'))
        libdir=run/'runtime/lib'
        shutil.copy2(manifest,libdir/manifest.name);shutil.copy2(plugin,libdir/plugin.name)
        for line in subprocess.check_output(['ldd',str(plugin)],text=True).splitlines():
            parts=line.split()
            if not parts:continue
            name=Path(parts[0]).name
            if name.startswith('libgurobi'):
                source=parts[2] if '=>' in line else parts[0]
                shutil.copy2(Path(source).resolve(strict=True),libdir/name)
        if not any(libdir.glob('libgurobi*.so')):
            raise RuntimeError('native Gurobi runtime was not frozen')
        for binary in (libdir/plugin.name,):
            for name in subprocess.check_output(['patchelf','--print-needed',str(binary)],text=True).splitlines():
                if name.startswith('/') and Path(name).name.startswith('libgurobi'):
                    subprocess.run(['patchelf','--replace-needed',name,Path(name).name,str(binary)],check=True)
        plugin_dependencies=subprocess.check_output(['ldd',str(libdir/plugin.name)],env=env,text=True)
        (run/'runtime/ldd-plugin-frozen.txt').write_text(plugin_dependencies)
        for line in plugin_dependencies.splitlines():
            parts=line.split()
            if parts and Path(parts[0]).name.startswith('libgurobi'):
                resolved=Path(parts[2] if '=>' in line else parts[0]).resolve(strict=True)
                if resolved.parent!=libdir:
                    raise RuntimeError('Gurobi plugin uses a runtime outside the archive: '+str(resolved))
        env['SMSpp_PLUGIN_PATH']=str(libdir)
        env['MFDCR_RESULT_JSON']='1'
        hashes.update({str(p.relative_to(run)):module.digest(p) for p in libdir.iterdir()})
        shutil.copy2(__file__,run/'runner.py')
        shutil.copytree(SUITE/'multiflow-rabax',run/'configs');shutil.copy2(SUITE/'MPBCfg.txt',run/'configs/MPBCfg.txt')
        shutil.copy2(SUITE/'compare/Gurobi.prm',run/'configs/NativeGurobi.prm')
    shutil.copytree(run/'configs',run/'base-configs')
    override(run/'configs/Bundle.txt','intMaxThread',args.bundle_threads)
    override(run/'configs/LDRS.txt','dblMaxTime',args.node_seconds)
    if args.variant=='gurobi-oracles':
        override(run/'configs/LDRS.txt','str_LagBF_BSCfg','FlowBSC-Gurobi.txt')
    if args.variant=='gurobi-direct':
        shutil.copy2(run/'configs/BSPar-Gurobi.txt',run/'configs/BSPar.txt')
    if args.profile and args.variant!='gurobi-direct':
        # Low two bits are PPH verbosity, higher bits are inner verbosity.
        override(run/'configs/LDRS.txt','intLogVerb',7)
        override(run/'configs/Bundle.txt','intLogVerb',1)
        add_string_parameter(run/'configs/LDRS.txt','strLogFileName','pph.log')
    if args.flow_accuracy is not None:
        for name in ('dblRelAcc','dblAbsAcc'):override(run/'configs/FlowBX.txt',name,args.flow_accuracy)
        for name in ('dblRelAcc','dblAbsAcc'):override(run/'configs/FlowGurobi.txt',name,args.flow_accuracy)
    # the only primal recovery allowed is DCRPolishSolver, which repairs the
    # rates of a point on its own paths and solves no optimization problem
    recovery=[line.split('#',1)[0].split() for line in (run/'configs/LDRS.txt').read_text().splitlines()]
    recovery=[tokens[1] for tokens in recovery if tokens[:1]==['strRecoveryBSC']]
    if recovery!=['-'] and not (len(recovery)==1 and (run/'configs'/recovery[0]).is_file() and [w for w in (run/'configs'/recovery[0]).read_text().split() if w.endswith('Solver')]==['DCRPolishSolver']):
        ap.error('this campaign allows no primal recovery but DCRPolishSolver: strRecoveryBSC is '+' '.join(recovery))
    inputs={str(p.relative_to(args.data.resolve())):module.digest(p) for p in paths}
    shutil.copy2((origin/'CMakeCache.txt') if args.snapshot_from else (build_root/'CMakeCache.txt'),run/'CMakeCache.txt')
    sources=('compare/scaled_gurobi_solver.cpp','compare/scaled_dcr_model.h','compare/scaled_dcr_certificate.h','run_multiflow_rabax.py','run_multiflow_comparison.py','run_comparison.py')
    for source in sources:
        target=run/'sources'/source;target.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2((origin/'sources'/source) if args.snapshot_from else (SUITE/source),target)
    config_sources=[] if args.snapshot_from else [*(SUITE/'multiflow-rabax').glob('*.txt'),SUITE/'MPBCfg.txt',SUITE/'compare/Gurobi.prm']
    write(run/'metadata.json',dict(plan=plan,arguments={k:str(v) if isinstance(v,Path) else v for k,v in vars(args).items()},fingerprints=hashes,inputs=inputs,source_sha256=saved['source_sha256'] if args.snapshot_from else {s:module.digest(SUITE/s) for s in sources},configuration_source_sha256=saved['configuration_source_sha256'] if args.snapshot_from else {str(p.relative_to(SUITE)):module.digest(p) for p in config_sources}))
    if args.prepare_only:return 0
    stopped=threading.Event()
    for sig in (signal.SIGINT,signal.SIGTERM):signal.signal(sig,lambda *_:stopped.set())
    rows={}
    def snapshot(final=False):
        write(run/'summary.json',dict(planned=len(paths),attempted=len(rows),counter_scope='unique_instances_in_this_run',tester_passed=sum(x['returncode']==0 for x in rows.values()),tester_failed=sum(x['returncode']!=0 for x in rows.values()),closed=sum(x['returncode']==0 and x.get('closed',False) for x in rows.values()),open=sum(x['returncode']==0 and not x.get('closed',False) for x in rows.values()),errors=sum(x['returncode']!=0 and not infeasible_report(x) for x in rows.values()),reported_infeasible=sum(infeasible_report(x) for x in rows.values()),instances_with_warnings=sum(any(a.get('warning_lines',0) for a in x.get('attempt_results',[])) for x in rows.values()),final=final,stop_reason='signal' if stopped.is_set() else 'completed' if final else 'running'))
    def solve(path,phase):
        key=str(path.relative_to(args.data.resolve()));folder=run/'instances'/Path(key).with_suffix('')/phase
        shutil.copytree(run/'configs',folder)
        override(folder/'OuterBX.txt','dblMaxTime',args.seconds if phase=='quick' else args.refine_seconds)
        # Refine the node solves as well as the outer tree. Otherwise an
        # unresolved root would repeat the same short solve unchanged.
        node_seconds=args.node_seconds if phase=='quick' else refine_node_seconds
        override(folder/'LDRS.txt','dblMaxTime',node_seconds)
        command=[str(exe),str(path),'-S','BSPar.txt','-v','2']
        write(folder/'command.json',command)
        started=time.monotonic()
        with (folder/'stdout.log').open('w') as out,(folder/'stderr.log').open('w') as err:
            proc=subprocess.Popen(command,cwd=folder,env=env,stdout=out,stderr=err,start_new_session=True)
            while proc.poll() is None:
                if stopped.wait(.1):
                    try:os.killpg(proc.pid,signal.SIGTERM);proc.wait(timeout=3)
                    except subprocess.TimeoutExpired:os.killpg(proc.pid,signal.SIGKILL)
                    except ProcessLookupError:pass
                    break
            code=proc.wait()
        unchanged=module.digest(path)==inputs[key]
        if not unchanged:code=2
        text=(folder/'stdout.log').read_text(errors='replace')
        result=dict(wall_seconds=time.monotonic()-started,instance=key,phase=phase,returncode=code,input_unchanged=unchanged,directory=str(folder.relative_to(run)),interrupted=stopped.is_set(),time_limited='StopTime' in text or 'Stopped' in text)
        diagnostics=text+'\n'+(folder/'stderr.log').read_text(errors='replace')
        diagnostics+='\n'+'\n'.join(p.read_text(errors='replace') for p in folder.glob('gurobi-model-*.log'))
        result['warning_lines']=sum('warning' in line.lower() for line in diagnostics.splitlines())
        if (folder/'solve-result.json').exists():result.update(json.loads((folder/'solve-result.json').read_text()))
        result['profile']=read_profile(folder)
        if args.profile and args.variant!='gurobi-direct' and not (folder/'pph.log').exists():
            result.update(returncode=2,profile_error='missing PPH/Bundle log',closed=False)
        write(folder/'result.json',result)
        return result
    snapshot()
    with (run/'events.jsonl').open('w',buffering=1) as events,(run/'progress.log').open('w',buffering=1) as progress:
        progress.write(f'instances 0/{len(paths)} phase=start\n')
        # Same quick/refine ordering as nightly; errors are preserved, not hidden by retries.
        for phase in ('quick','refine'):
            if phase=='refine' and args.variant=='gurobi-direct':break
            pending_paths=[p for p in paths if phase=='quick' or (rows[str(p.relative_to(args.data.resolve()))].get('returncode')==0 and not rows[str(p.relative_to(args.data.resolve()))].get('closed'))]
            with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
                todo=iter(pending_paths);pending={}
                while pending or not stopped.is_set():
                    while len(pending)<args.jobs and not stopped.is_set():
                        p=next(todo,None)
                        if p is None:break
                        pending[pool.submit(solve,p,phase)]=p
                    if not pending:break
                    done,_=concurrent.futures.wait(pending,timeout=.5,return_when=concurrent.futures.FIRST_COMPLETED)
                    for future in done:
                        p=pending.pop(future);key=str(p.relative_to(args.data.resolve()))
                        try:row=future.result()
                        except Exception as error:row=dict(instance=key,phase=phase,returncode=2,error=str(error))
                        attempts=rows.get(key,{}).get('attempt_results',[])+[dict(row)]
                        row['attempt_results']=attempts
                        row['attempts']=len(attempts)
                        row['selected_attempt_seconds']=row.get('seconds',0)
                        row['seconds']=sum(x.get('seconds',0) for x in attempts)
                        row['wall_seconds']=sum(x.get('wall_seconds',0) for x in attempts)
                        row['profile']={key:sum(a.get('profile',{}).get(key,0) for a in attempts) for key in set().union(*(a.get('profile',{}).keys() for a in attempts))}
                        rows[key]=row;events.write(json.dumps(row)+'\n');snapshot()
                        line=f'instances {len(rows)}/{len(paths)} phase={phase} {key} returncode={row["returncode"]}'
                        progress.write(line+'\n');print(line,flush=True)
            if stopped.is_set():break
    snapshot(True);write(run/'results.json',list(rows.values()))
    return int(stopped.is_set() or any(x['returncode']!=0 and not infeasible_report(x) for x in rows.values()))

if __name__=='__main__':raise SystemExit(main())
