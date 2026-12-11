#!/usr/bin/env python3
"""Three MFDCR solvers and Bundle worker scaling using the common campaign runner."""
import argparse,csv,json,math,os,signal,statistics,subprocess,tempfile,time
from pathlib import Path
from datetime import datetime,timezone
S=Path(__file__).resolve().parent
P=S.parent.parent

def write(path,value):
 tmp=path.with_suffix(path.suffix+'.tmp');tmp.write_text(json.dumps(value,indent=2,allow_nan=False)+'\n');tmp.replace(path)
def finite(x):return isinstance(x,(int,float)) and math.isfinite(x)
def report(run,passes):
 rows=[];input_sets=[];input_mismatches=[];runtime_sets=[]
 for item in passes:
  directory=item.get('directory')
  if not directory:continue
  directory=Path(directory);f=directory/'results.json'
  metadata=directory/'metadata.json'
  if metadata.exists():
   meta=json.loads(metadata.read_text());input_sets.append((str(directory),meta['inputs']))
   runtime_sets.append((str(directory),{key:meta.get(key) for key in ('fingerprints','source_sha256','configuration_source_sha256')}))
  if f.exists():results=json.loads(f.read_text())
  else:
   data={}
   for line in (directory/'events.jsonl').read_text().splitlines() if (directory/'events.jsonl').exists() else []:
    try:r=json.loads(line);data[r['instance']]=r
    except json.JSONDecodeError:pass
   results=list(data.values())
  for r in results:
   warnings=sum(x.get('warning_lines',0) for x in r.get('attempt_results',[r]))
   rows.append(dict(instance=r['instance'],variant=item['variant'],workers=item['workers'],repeat=item['repeat'],jobs=item['jobs'],closed=r.get('closed',False),comparison_eligible=r.get('closed',False) and r.get('returncode')==0 and r.get('physical_feasible',False) and warnings==0,status=r.get('status'),returncode=r.get('returncode'),physical_feasible=r.get('physical_feasible',False),seconds=r.get('seconds'),selected_attempt_seconds=r.get('selected_attempt_seconds'),wall_seconds=r.get('wall_seconds'),lb=r.get('lb'),ub=r.get('ub'),commodities=r.get('commodities'),warnings=warnings,directory=str(directory/r.get('directory','')),**{key:r.get(key) for key in ('strictly_feasible','primal_polished','native_ub','validation_seconds')},**r.get('profile',{})))
 if input_sets:
  input_mismatches=[name for name,inputs in input_sets if inputs!=input_sets[0][1]]
  input_mismatches += [name+' (runtime/configuration changed)' for name,runtime in runtime_sets if runtime!=runtime_sets[0][1]]
  if input_mismatches:
   for row in rows:row['comparison_eligible']=False
 groups={}
 for r in rows:groups.setdefault(r['instance'],[]).append(r)
 conflicts=[];small_discrepancies=[]
 for instance,group in groups.items():
  lower=[r['lb'] for r in group if r['returncode']==0 and finite(r['lb'])]
  upper=[r['ub'] for r in group if r['physical_feasible'] and finite(r['ub'])]
  scale=max([1]+[abs(x) for x in lower+upper]);difference=max(lower)-min(upper) if lower and upper else 0
  # Apply the requested objective accuracy to the cross-solver comparison.
  # Keep smaller positive discrepancies visible as numerical diagnostics.
  bad=difference>max(1e-6,1e-6*scale)
  if difference>max(1e-6,1e-8*scale) and not bad:
   small_discrepancies.append(dict(instance=instance,lower_minus_upper=difference,objective_tolerance=max(1e-6,1e-6*scale)))
  bad |= bool(upper and any(r['status']==5 and r['returncode'] in (0,1) for r in group))
  if bad:conflicts.append(instance)
 for r in rows:
  group=groups[r['instance']];serial=next((x for x in group if x['variant']==r['variant'] and x['workers']==1 and x['repeat']==r['repeat']),None);direct=next((x for x in group if x['variant']=='gurobi-direct' and x['repeat']==r['repeat']),None)
  for label,base in [('speedup_vs_one_worker',serial),('gurobi_over_variant',direct)]:
   ok=base and r['comparison_eligible'] and base['comparison_eligible'] and r['instance'] not in conflicts and finite(r['seconds']) and r['seconds']>0
   r[label]=base['seconds']/r['seconds'] if ok else None
  ev=r.get('oracle_evaluation_wall_seconds');bev=serial.get('oracle_evaluation_wall_seconds') if serial else None
  evaluations=r.get('bundle_evaluations',0)
  r['evaluations_per_second']=evaluations/ev if finite(ev) and ev>0 else None
  r['oracle_wall_seconds_per_evaluation']=ev/evaluations if finite(ev) and evaluations else None
  serial_evaluations=serial.get('bundle_evaluations',0) if serial else 0
  r['evaluations_relative_to_one_worker']=evaluations/serial_evaluations if serial_evaluations else None
  r['oracle_wall_speedup_vs_one_worker']=bev/ev if serial and serial['comparison_eligible'] and r['comparison_eligible'] and r['instance'] not in conflicts and finite(ev) and ev>0 and finite(bev) else None
  r['parallel_efficiency']=r['speedup_vs_one_worker']/r['workers'] if r['speedup_vs_one_worker'] is not None and r['workers'] else None
 fields=list(dict.fromkeys(k for r in rows for k in r))
 if fields:
  tmp=run/'comparison.csv.tmp'
  with tmp.open('w') as f:w=csv.DictWriter(f,fieldnames=fields);w.writeheader();w.writerows(rows)
  tmp.replace(run/'comparison.csv')
 write(run/'comparison.json',dict(records=rows,bound_conflicts=conflicts,small_bound_discrepancies=small_discrepancies,bound_comparison_relative_tolerance=1e-6,timing='compute times accumulate quick/refine attempts; Bundle evaluation time is elapsed wall time, not summed CPU time'))
 scaling=[]
 for variant in ('sfdcr','gurobi-oracles'):
  for workers in sorted({r['workers'] for r in rows if r['variant']==variant}):
   selected=[r for r in rows if r['variant']==variant and r['workers']==workers]
   values=[r['speedup_vs_one_worker'] for r in selected if r['speedup_vs_one_worker'] is not None]
   oracle=[r['oracle_wall_speedup_vs_one_worker'] for r in selected if r['oracle_wall_speedup_vs_one_worker'] is not None]
   scaling.append(dict(variant=variant,workers=workers,measurements=len(selected),closed=sum(r['closed'] for r in selected),eligible_pairs=len(values),median_total_speedup=statistics.median(values) if values else None,median_oracle_wall_speedup=statistics.median(oracle) if oracle else None))
 write(run/'summary.json',dict(passes=passes,records=len(rows),unique_instances=len(groups),bound_conflicts=conflicts,small_bound_discrepancies=small_discrepancies,input_mismatches=input_mismatches,scaling=scaling))
 return conflicts+input_mismatches

def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--data',type=Path,default=P/'SingleFlowDCRBlock/data/nc4/multi')
 ap.add_argument('--exe',type=Path,default=P/'build-mfdcr-compare/tests/SingleFlowDCRBlock/MultiFlowDCRBlock_test')
 ap.add_argument('--output-root',type=Path,default=S/'log/multiflow-comparison')
 ap.add_argument('--workers',type=int,nargs='+',default=[1,2,4,8])
 ap.add_argument('--jobs',type=int,default=1,help='fixed concurrent instances; 1 recommended for worker speedups')
 ap.add_argument('--cpu-budget',type=int,default=32,help='cap jobs*workers; each oracle and each tree uses one thread')
 ap.add_argument('--repeats',type=int,default=1)
 ap.add_argument('--seconds',type=float,default=60)
 ap.add_argument('--node-seconds',type=float,default=10)
 ap.add_argument('--refine-seconds',type=float,default=300)
 ap.add_argument('--refine-node-seconds',type=float,default=50)
 ap.add_argument('--pattern',action='append',default=[])
 ap.add_argument('--limit',type=int,default=0)
 ap.add_argument('--plan',action='store_true')
 a=ap.parse_args()
 if min(a.jobs,a.cpu_budget,a.repeats,*a.workers)<1 or max(a.workers)>a.cpu_budget or a.limit<0:ap.error('invalid concurrency/repetition count')
 if any(not math.isfinite(x) or x<=0 for x in (a.seconds,a.node_seconds,a.refine_seconds,a.refine_node_seconds)):ap.error('budgets must be finite and positive')
 workers=list(dict.fromkeys(a.workers));schedule=[]
 for rep in range(1,a.repeats+1):
  for w in (workers if rep%2 else list(reversed(workers))):
   for variant in (('sfdcr','gurobi-oracles') if rep%2 else ('gurobi-oracles','sfdcr')):
    schedule.append(dict(variant=variant,workers=w,repeat=rep,jobs=min(a.jobs,a.cpu_budget//w)))
 # The unlimited reference cannot block the Bundle scaling passes.
 for rep in range(1,a.repeats+1):
  schedule.append(dict(variant='gurobi-direct',workers=None,repeat=rep,jobs=min(a.jobs,a.cpu_budget)))
 base=['--exe',str(a.exe.resolve()),'--data',str(a.data.resolve()),'--seconds',str(a.seconds),'--node-seconds',str(a.node_seconds),'--refine-seconds',str(a.refine_seconds),'--refine-node-seconds',str(a.refine_node_seconds)]
 for pattern in a.pattern:base+=['--pattern',pattern]
 if a.limit:base+=['--limit',str(a.limit)]
 plan=dict(schedule=schedule,gurobi_direct_time='unlimited',oracle_threads=1,trees='sequential',profile=True,instance_process_cap=a.jobs,cpu_budget=a.cpu_budget,timing_scope='parallel-instance throughput' if a.jobs>1 else 'single-instance worker scaling',strict_primal_validation=True,gurobi_bound_validation='independently checked LP certificates and routing disjunctions')
 print(json.dumps(plan,indent=2),flush=True)
 if a.plan:
  subprocess.run(['python3',str(S/'run_multiflow_rabax.py'),*base,'--plan'],check=True);return 0
 cache=next((x/'CMakeCache.txt' for x in a.exe.resolve().parents if (x/'CMakeCache.txt').exists()),None)
 if cache is None or 'CMAKE_BUILD_TYPE:STRING=Release' not in cache.read_text():ap.error('comparison requires a Release executable')
 a.output_root.mkdir(parents=True,exist_ok=True);run=Path(tempfile.mkdtemp(prefix=datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ-'),dir=a.output_root)).resolve();print('RUN_DIRECTORY='+str(run),flush=True);write(run/'plan.json',dict(**plan,argv=os.sys.argv));(run/'orchestrator.py').write_text(Path(__file__).read_text())
 stopped=False;active=None;campaign_snapshot=None
 def stop(*_):
  nonlocal stopped
  stopped=True
  if active and active.poll() is None:active.send_signal(signal.SIGTERM)
 for sig in (signal.SIGTERM,signal.SIGINT):signal.signal(sig,stop)
 for index,item in enumerate(schedule):
  if stopped:break
  folder=run/f"pass-{index:02d}-{item['variant']}-w{item['workers'] or 0}-r{item['repeat']}";folder.mkdir()
  cmd=['python3','-u',str(S/'run_multiflow_rabax.py'),*base,'--output-root',str(folder),'--variant',item['variant'],'--jobs',str(item['jobs']),'--bundle-threads',str(item['workers'] or 1),'--profile']
  if campaign_snapshot:
   cmd[2]=str(campaign_snapshot/'sources/run_multiflow_rabax.py');cmd+=['--snapshot-from',str(campaign_snapshot)]
  write(folder/'command.json',cmd);print('START '+folder.name,flush=True)
  with (folder/'console.log').open('w') as log:
   active=subprocess.Popen(cmd,stdout=log,stderr=subprocess.STDOUT)
   last_stamp=None;last_report=0
   while active.poll() is None:
    dirs=list(folder.glob('20*'))
    if dirs:
     item['directory']=str(dirs[0]);summary=dirs[0]/'summary.json'
     stamp=summary.stat().st_mtime_ns if summary.exists() else None
     if stamp!=last_stamp and time.monotonic()-last_report>=5:
      report(run,schedule);last_stamp=stamp;last_report=time.monotonic()
    time.sleep(.5)
   item['returncode']=active.returncode
  dirs=list(folder.glob('20*'))
  if dirs:item['directory']=str(dirs[0])
  if campaign_snapshot is None and dirs and (dirs[0]/'metadata.json').exists():campaign_snapshot=dirs[0]
  conflicts=report(run,schedule);print('DONE '+folder.name+' code='+str(item['returncode']),flush=True)
  # Preserve failed solves and finish the other measurements. A corrupt input
  # cohort, incompatible bounds or a setup failure invalidates the campaign.
  if conflicts or (item['returncode'] and (not dirs or not (dirs[0]/'summary.json').exists())):stopped=True;break
 failed_passes=sum(bool(x.get('returncode')) for x in schedule)
 write(run/'completion.json',dict(completed=not stopped,passes_completed=sum('returncode' in x for x in schedule),failed_passes=failed_passes,stopped=stopped))
 return int(stopped or failed_passes>0)
if __name__=='__main__':raise SystemExit(main())
