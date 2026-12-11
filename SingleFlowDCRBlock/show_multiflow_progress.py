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
