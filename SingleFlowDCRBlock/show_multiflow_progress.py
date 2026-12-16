#!/usr/bin/env python3
"""Print live per-pass counters from a comparison archive (use with watch)."""
import argparse
import json
from pathlib import Path

def read(path):
    try:
        return json.loads(path.read_text())
    except (OSError, ValueError):
        return {}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    args = parser.parse_args()
    root = args.directory.resolve()
    combined = read(root / 'status.json')
    if 'stages' in combined:
        print(root)
        print('Stage        status       inputs        closed    open  errors warnings')
        names=['SFDCR']+['MFDCR-w'+str(w) for w in combined.get('bundle_workers',[1,2,4])]
        for name in names:
            stage=combined['stages'].get(name,{})
            data=stage.get('summary',{})
            state='pending' if not stage else 'running'
            if 'returncode' in stage:state='finished' if stage['returncode']==0 else 'failed'
            attempted=data.get('attempted',0);closed=data.get('all_closed',data.get('closed',0))
            errors=data.get('errors',sum(v for k,v in data.get('classifications',{}).items() if k in ('error','invalid_or_solver_error','bound_conflict')))
            opened=data.get('open',max(0,attempted-closed-errors))
            print(f"{name:12} {state:10} {str(attempted)+'/'+str(data.get('planned','?')):>12} {closed:9} {opened:7} {errors:7} {data.get('instances_with_warnings',data.get('numerical_warning_cases',0)):8}")
        audit=combined.get('audit')
        if audit:print('Final audit:',json.dumps({k:v for k,v in audit.items() if k!='results'}))
        return
    summary = read(root / 'summary.json')
    plan = read(root / 'plan.json')
    passes = summary.get('passes', plan.get('schedule', []))
    print(root)
    print('Variant          workers status       inputs    optima open infeas errors warnings')
    for index, item in enumerate(passes):
        directory = Path(item['directory']) if item.get('directory') else None
        if directory is None:
            matches = sorted(root.glob(f'pass-{index:02d}-*/20*'))
            directory = matches[0] if matches else None
        data = read(directory / 'summary.json') if directory else {}
        status = 'pending'
        if directory:
            status = 'finished' if data.get('final') else 'running'
        if item.get('returncode'):
            status = 'failed'
        print(f"{item['variant']:16} {str(item.get('workers') or '-'):>7} {status:10} "
              f"{str(data.get('attempted', 0))+'/'+str(data.get('planned', '?')):>9} "
              + ' '.join(f'{data.get(key, 0):>6}' for key in
                         ('closed', 'open', 'reported_infeasible', 'errors', 'instances_with_warnings')))
        if status == 'running' and directory:
            try:
                lines = (directory / 'progress.log').read_text().splitlines()
                if lines:
                    print('  ' + lines[-1])
            except OSError:
                pass
    completion = read(root / 'completion.json')
    if completion:
        print('Completion:', json.dumps(completion))
    print('Bound conflicts:', summary.get('bound_conflicts', []))
    print('Input/runtime mismatches:', summary.get('input_mismatches', []))

if __name__ == '__main__':
    main()
