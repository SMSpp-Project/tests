#!/usr/bin/env python3
"""Paired, serial replay of a saved pilot with parent certificates on/off.

--pilot points to a directory containing comparison.csv and NN/baseline/*.txt.
All configurations and per-node logs are copied into a fresh output directory;
inputs and the pilot remain untouched. Timings include compute() only. This is
a comparison on the selected cases, not an estimate for the full dataset.
"""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import statistics
import subprocess
import time


def profiles(path):
    totals = {}
    reasons = {}
    roots = []
    if not path.exists():
        return totals, reasons, roots
    with path.open() as stream:
        for line in stream:
            if not line.startswith('[node_profile]'):
                continue
            fields = dict(re.findall(r'(\w+)=([^\s]+)', line))
            reasons[fields['reason']] = reasons.get(fields['reason'], 0) + 1
            for key in ('total_s', 'setup_s', 'benbound_s', 'refine_s',
                        'probes_s', 'interval_solves', 'interval_refreshes',
                        'inherited_intervals', 'refine_splits', 'lagIt',
                        'reused_primal'):
                totals[key] = totals.get(key, 0) + float(fields.get(key, 0))
            totals['benbound_calls'] = totals.get('benbound_calls', 0) + (
                float(fields.get('benbound_s', 0)) > 0)
            roots.append(float(fields['total_s']))
    return totals, reasons, roots


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--pilot', type=Path, required=True)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--repetitions', type=int, default=3)
    args = parser.parse_args()
    if args.repetitions < 1:
        parser.error('--repetitions must be positive')
    exe, pilot, data, output = (p.resolve() for p in
                               (args.exe, args.pilot, args.data, args.output))
    output.mkdir(parents=True, exist_ok=False)
    shutil.copy2(__file__, output / 'experiment.py')
    digest = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
    metadata = {'executable': str(exe), 'executable_sha256': digest(exe),
                'pilot': str(pilot), 'data': str(data),
                'repetitions': args.repetitions, 'serial': True,
                'shared_libraries': subprocess.check_output(
                    ['ldd', str(exe)], text=True)}
    project = Path(__file__).resolve().parents[2]
    sources = ('SingleFlowDCRBlock/include/SFDCRBRelaxationSolver.h',
               'SingleFlowDCRBlock/src/SFDCRBRelaxationSolver.cpp',
               'SingleFlowDCRBlock/test/test.cpp')
    metadata['source_sha256'] = {name: digest(project / name) for name in sources}
    metadata['module_library_sha256'] = {
        path: digest(Path(path)) for path in re.findall(
            r'=> (/\S+)', metadata['shared_libraries'])
        if any(name in path for name in ('SingleFlowDCRBlock', 'BranchAndXSolver', 'SMS++'))}
    (output / 'metadata.json').write_text(json.dumps(metadata, indent=2) + '\n')
    with (pilot / 'comparison.csv').open() as stream:
        cases = [r for r in csv.DictReader(stream) if r['variant'] == 'baseline']
    shutil.copy2(pilot / 'comparison.csv', output / 'pilot_cases.csv')
    rows = []
    env = dict(os.environ, OMP_NUM_THREADS='1')
    env.pop('SFDCR_STATS', None)
    for repeat in range(args.repetitions):
        for case in cases:
            variants = (0, 1) if repeat % 2 == 0 else (1, 0)
            for inherit in variants:
                ident = f"{int(case['id']):02d}"
                dest = output / str(repeat + 1) / ident / str(inherit)
                dest.mkdir(parents=True)
                for cfg in (pilot / ident / 'baseline').glob('*.txt'):
                    shutil.copy2(cfg, dest / cfg.name)
                cfg = dest / 'InnerBSCfg.txt'
                lines = cfg.read_text().splitlines()
                count = lines.index('ComputeConfig') + 2
                lines[count] = str(int(lines[count]) + 1)
                lines.insert(count + 1, f'intInheritBounds {inherit}')
                cfg.write_text('\n'.join(lines) + '\n')
                input_path = data / case['instance']
                before = digest(input_path)
                start = time.monotonic()
                with (dest / 'stdout.log').open('w') as out, \
                     (dest / 'stderr.log').open('w') as err:
                    proc = subprocess.run([str(exe), '--config', str(input_path),
                                           'BSPar.txt'], cwd=dest, env=env,
                                          stdout=out, stderr=err, timeout=120)
                result = next(json.loads(line) for line in reversed(
                    (dest / 'stdout.log').read_text().splitlines())
                              if line.startswith('{'))
                totals, reasons, times = profiles(dest / 'relaxation.log')
                result.update(id=int(case['id']), instance=case['instance'],
                              repeat=repeat + 1, inherit=inherit,
                              returncode=proc.returncode,
                              wall_seconds=time.monotonic() - start,
                              input_sha256=before,
                              input_unchanged=before == digest(input_path),
                              profile=totals, reasons=reasons,
                              root_seconds=times[0] if times else None,
                              children_seconds=sum(times[1:]))
                (dest / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
                rows.append(result)
                print(ident, repeat + 1, inherit, result['status'],
                      result['nodes'], round(result['seconds'], 6), flush=True)
    summary = []
    for inherit in (0, 1):
        selected = [r for r in rows if r['inherit'] == inherit]
        medians = [statistics.median(r['seconds'] for r in selected
                                    if r['id'] == int(case['id'])) for case in cases]
        summary.append({'inherit': inherit, 'cases': len(cases),
                        'sum_median_seconds': sum(medians),
                        'root_seconds': sum(r['root_seconds'] or 0 for r in selected),
                        'children_seconds': sum(r['children_seconds'] for r in selected),
                        'failures': sum(r['returncode'] != 0 or
                                        r['status'] != 10 or
                                        not r['consistent'] or
                                        not r['feasible'] or
                                        not r['input_unchanged'] for r in selected),
                        'profile_totals': {k: sum(r['profile'].get(k, 0) for r in selected)
                                           for k in selected[0]['profile']}})
    # Independently certified intervals must remain compatible across variants.
    incompatible = []
    for case in cases:
        selected = [r for r in rows if r['id'] == int(case['id'])]
        if not all(isinstance(r['lb'], (int, float)) and
                   isinstance(r['ub'], (int, float)) for r in selected):
            incompatible.append(int(case['id']))
        elif max(r['lb'] for r in selected) > min(r['ub'] for r in selected):
            incompatible.append(int(case['id']))
    report = {'variants': summary, 'disjoint_certified_intervals': incompatible}
    (output / 'results.json').write_text(json.dumps(rows, indent=2) + '\n')
    (output / 'summary.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))
    return int(any(r['failures'] for r in summary) or bool(incompatible))


if __name__ == '__main__':
    raise SystemExit(main())
