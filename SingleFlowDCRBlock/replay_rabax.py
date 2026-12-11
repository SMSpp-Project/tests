#!/usr/bin/env python3
"""Budgeted full-data replay; each result includes independently checked costs.

Example (from repository root):
python3 tests/SingleFlowDCRBlock/replay_rabax.py \
 --exe build/tests/SingleFlowDCRBlock/SingleFlowDCRBlock_rabax_replay \
 --data SingleFlowDCRBlock/data/subsolver_comparison/subsolver_comparison \
 --output /tmp/rabax-full --seconds 2 --timeout 10 --jobs 4

The cooperative budget is per instance; watchdog timeouts have no certificate.
Runs are resumable: already recorded input paths are skipped. Never run two
writers against the same output directory. Tolerances stay at 1e-6.
"""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor, as_completed
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import subprocess
import time


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--exe', required=True, type=Path)
    ap.add_argument('--data', required=True, type=Path)
    ap.add_argument('--inner', type=Path, default=Path(__file__).with_name('InnerBSCfg-RABaX-replay.txt'))
    ap.add_argument('--output', required=True, type=Path)
    ap.add_argument('--seconds', type=float, default=2)
    ap.add_argument('--timeout', type=float, default=10)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--limit', type=int, default=0)
    args = ap.parse_args()
    if args.jobs < 1 or args.seconds <= 0 or args.timeout <= 0 or args.limit < 0:
        ap.error('invalid budget, job count, or limit')
    exe, data, inner, out = (p.resolve() for p in (args.exe,args.data,args.inner,args.output))
    out.mkdir(parents=True, exist_ok=True)
    inputs = sorted(p for p in data.rglob('*.nc4') if '__MACOSX' not in p.parts and not p.name.startswith('._'))
    if args.limit:
        inputs = inputs[:args.limit]
    if not inputs:
        ap.error('no input instances found')
    results = out / 'results.jsonl'
    done, counts = set(), Counter()
    if results.exists():
        for line in results.read_text().splitlines():
            row = json.loads(line)
            done.add(row['input'])
            counts[row['classification']] += 1
    libraries = {}
    linked = subprocess.run(['ldd', str(exe)],capture_output=True,text=True,check=True)
    for line in linked.stdout.splitlines():
        if '=>' in line and any(name in line for name in ('libSingleFlowDCRBlock','libBranchAndXSolver','libSMS++')):
            library = Path(line.split('=>',1)[1].strip().split()[0])
            libraries[str(library.resolve())] = hashlib.sha256(library.read_bytes()).hexdigest()
    fingerprint = {
        'exe_sha256': hashlib.sha256(exe.read_bytes()).hexdigest(),
        'libraries_sha256': libraries,
        'inner_sha256': hashlib.sha256(inner.read_bytes()).hexdigest(),
        'data': str(data), 'seconds': args.seconds, 'timeout': args.timeout,
    }
    metadata = out / 'metadata.json'
    if metadata.exists():
        previous = json.loads(metadata.read_text())
        if previous['fingerprint'] != fingerprint:
            ap.error('output directory belongs to a different executable/configuration')
    else:
        metadata.write_text(json.dumps(dict(
            fingerprint=fingerprint, jobs=args.jobs, planned=len(inputs),
            started=datetime.now(timezone.utc).isoformat(),
            command=__import__('sys').argv),indent=2)+'\n')
    started = time.monotonic()

    def replay(path):
        row = {'input': str(path.relative_to(data)),
               'input_sha256': hashlib.sha256(path.read_bytes()).hexdigest()}
        try:
            result = subprocess.run([str(exe),str(path),str(inner),str(args.seconds)],
                                    capture_output=True,text=True,timeout=args.timeout)
            row['returncode'] = result.returncode
            candidates = [line for line in result.stdout.splitlines() if line.startswith('{')]
            if candidates:
                row.update(json.loads(candidates[-1]))
                row['classification'] = ('invalid' if not row.get('consistent') else
                    {10:'closed',5:'infeasible',11:'stop_time',12:'stop_iter',20:'low_precision',18:'solver_error'}.get(
                        row.get('status'),f"status_{row.get('status')}"))
            else:
                row['classification'] = 'process_error'
            if result.returncode or row['classification'] in ('invalid','process_error'):
                row['diagnostic'] = (result.stderr + result.stdout)[-12000:]
        except subprocess.TimeoutExpired:
            row['classification'] = 'watchdog_timeout'
        except Exception as error:
            row['classification'] = 'runner_error'
            row['diagnostic'] = str(error)
        return row

    def progress():
        summary = dict(planned=len(inputs), completed=sum(counts.values()),
                       classifications=dict(counts), elapsed_seconds=time.monotonic()-started,
                       updated=datetime.now(timezone.utc).isoformat())
        (out/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
        print(json.dumps(summary),flush=True)

    with results.open('a') as stream, ThreadPoolExecutor(max_workers=args.jobs) as pool:
        futures = [pool.submit(replay,p) for p in inputs if str(p.relative_to(data)) not in done]
        for future in as_completed(futures):
            row = future.result()
            stream.write(json.dumps(row,allow_nan=False)+'\n')
            stream.flush()
            counts[row['classification']] += 1
            if sum(counts.values()) % 250 == 0:
                progress()
    progress()


if __name__ == '__main__':
    main()
