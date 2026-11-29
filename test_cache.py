from collections import OrderedDict
import json
from pathlib import Path
import random
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent


def reference(trace, capacity, policy):
    cache = OrderedDict()
    hits = 0
    for tick, key in enumerate(trace):
        if key in cache:
            hits += 1
            frequency, previous = cache[key]
            cache[key] = (frequency + 1, tick)
            if policy == 'lru':
                cache.move_to_end(key)
        elif capacity:
            if len(cache) == capacity:
                victim = min(cache, key=lambda k: cache[k]) if policy == 'lfu' else next(iter(cache))
                del cache[victim]
            cache[key] = (1, tick)
    return hits


class CacheTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.binary = str(Path(cls.tmp.name) / 'cache_scope')
        subprocess.run(['g++', '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                        str(ROOT / 'cache_scope.cpp'), '-o', cls.binary], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def test_random_traces_against_independent_reference(self):
        path = Path(self.tmp.name) / 'trace.txt'
        for seed in range(12):
            rng = random.Random(seed)
            trace = [rng.randrange(15) for _ in range(300)]
            path.write_text('\n'.join(map(str, trace)))
            for capacity in [0, 1, 4, 20]:
                for policy in ['fifo', 'lru', 'lfu']:
                    with self.subTest(seed=seed, capacity=capacity, policy=policy):
                        output = subprocess.check_output([self.binary, policy, str(capacity), str(path)], text=True)
                        result = json.loads(output)
                        self.assertEqual(result['hits'], reference(trace, capacity, policy))
                        self.assertEqual(result['requests'], len(trace))

    def test_empty_and_invalid_inputs(self):
        path = Path(self.tmp.name) / 'trace.txt'
        path.write_text('')
        output = subprocess.check_output([self.binary, 'lfu', '3', str(path)], text=True)
        self.assertEqual(json.loads(output)['requests'], 0)
        for policy, capacity, content in [('invalid', '3', '1'), ('lru', '-1', '1'), ('fifo', '2', '-5')]:
            path.write_text(content)
            result = subprocess.run([self.binary, policy, capacity, str(path)], capture_output=True)
            self.assertEqual(result.returncode, 2)


if __name__ == '__main__':
    unittest.main()
