import argparse
import json
from pathlib import Path
import platform
import random
import statistics
import subprocess
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument('--binary', default='./cache_scope')
parser.add_argument('--requests', type=int, default=100000)
parser.add_argument('--seed', type=int, default=42)
args = parser.parse_args()
if args.requests < 1:
    parser.error('requests must be positive')
rng = random.Random(args.seed)
with tempfile.TemporaryDirectory() as folder:
    trace = Path(folder) / 'trace.txt'
    # Shift the hot set halfway through: historical frequency can become stale.
    values = [rng.randrange(64) + (0 if i < args.requests // 2 else 10000)
              if rng.random() < 0.85 else rng.randrange(20000) for i in range(args.requests)]
    trace.write_text('\n'.join(map(str, values)))
    print(json.dumps({'platform': platform.platform(), 'seed': args.seed, 'requests': args.requests, 'capacity': 128}))
    for policy in ['fifo', 'lru', 'lfu']:
        runs = [json.loads(subprocess.check_output([args.binary, policy, '128', str(trace)], text=True)) for _ in range(5)]
        print(json.dumps({'policy': policy, 'hits': runs[0]['hits'], 'hit_ratio': runs[0]['hits'] / args.requests,
                          'median_ns_per_request': statistics.median(r['elapsed_ns'] for r in runs) / args.requests}))
