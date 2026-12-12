#!/usr/bin/env python3
"""Optional CUDD-through-dd comparison. No dependency is required for ASC or self-test.

The wrapper uses the same fixed LSB-first variable order and uint64 clipped sums.
Timing includes Python wrapper overhead; CUDD memory settings are not ASC allocator caps.
Never treat a timeout, unavailable backend or resource failure as a negative decision.
"""
import argparse
import bisect
import functools
import importlib.metadata
import json
import platform
import random
import subprocess
import sys
import time
from pathlib import Path

MAX = (1 << 64) - 1


def compile_reachability(bdd, weights, width):
    names = [f'b{i}' for i in range(width)]
    bdd.declare(*names)
    variables = [bdd.var(name) for name in names]
    root = bdd.true
    for variable in variables:
        root &= ~variable
    for weight in weights:
        if not weight:
            continue
        if weight >= 1 << width:
            continue  # clipped nonnegative domain

        @functools.lru_cache(maxsize=None)
        def translate(node, level, carry):
            if node == bdd.false:
                return bdd.false
            if level == width:
                return bdd.false if carry else node
            weight_bit = (weight >> level) & 1
            input_zero = weight_bit ^ carry
            input_one = input_zero ^ 1
            low = translate(bdd.let({names[level]: bool(input_zero)}, node), level + 1,
                            (input_zero + weight_bit + carry) >> 1)
            high = translate(bdd.let({names[level]: bool(input_one)}, node), level + 1,
                             (input_one + weight_bit + carry) >> 1)
            return (~variables[level] & low) | (variables[level] & high)

        root |= translate(root, 0, 0)
        translate.cache_clear()
    return root, names


def half_sums(weights, maximum=MAX):
    result = {0}
    for weight in weights:
        result |= {x + weight for x in result if weight <= maximum - x}
    return sorted(result)


def oracle(weights, targets):
    middle = len(weights) // 2
    left, right = half_sums(weights[:middle]), half_sums(weights[middle:])
    def contains(target):
        for value in left:
            if value > target:
                break
            remaining = target - value
            i = bisect.bisect_left(right, remaining)
            if i < len(right) and right[i] == remaining:
                return True
        return False
    return ''.join('1' if contains(t) else '0' for t in targets)


def self_test():
    # Small truth-table implementation of the BDD interface. Independently validate the
    # adapter's carry recurrence against explicitly enumerated original-value subsets.
    class TinyBDD:
        def __init__(self, width):
            self.width = width
            self.size = 1 << width
            self.true = (1 << self.size) - 1
            self.false = 0
        def declare(self, *names):
            self.names = list(names)
        def var(self, name):
            bit = self.names.index(name)
            return sum(1 << x for x in range(self.size) if (x >> bit) & 1)
        def let(self, definitions, node):
            value = 0
            for x in range(self.size):
                index = x
                for name, flag in definitions.items():
                    bit = self.names.index(name)
                    index = (index & ~(1 << bit)) | (int(flag) << bit)
                value |= ((node >> index) & 1) << x
            return value
    rng = random.Random(150026)
    checks = 0
    for _ in range(120):
        width = 6
        maximum = (1 << width) - 1
        weights = [rng.randrange(100) for _ in range(rng.randrange(9))]
        bdd = TinyBDD(width)
        root, _ = compile_reachability(bdd, weights, width)
        expected = set(half_sums(weights, maximum))
        for target in range(maximum + 1):
            if bool((root >> target) & 1) != (target in expected):
                raise AssertionError((weights, target))
            checks += 1
    print(json.dumps({'adapter_self_test': 'PASS', 'oracle_checks': checks}))


def worker():
    from dd.cudd import BDD
    case = json.load(sys.stdin)
    bdd = BDD()
    bdd.configure(reordering=False, max_memory=case['cap'])
    start = time.perf_counter_ns()
    root, names = compile_reachability(bdd, case['weights'], 64)
    built = time.perf_counter_ns()
    answers = ''.join('1' if bdd.let({n: bool((t >> i) & 1) for i, n in enumerate(names)},
                                    root) == bdd.true else '0' for t in case['targets'])
    end = time.perf_counter_ns()
    print(json.dumps({'status': 'exact', 'build_ns': built - start, 'query_ns': end - built,
                      'nodes': root.dag_size, 'answers': answers,
                      'dd_version': importlib.metadata.version('dd')}))


def run(command, payload, timeout):
    try:
        completed = subprocess.run(command, input=payload, text=True, capture_output=True,
                                   timeout=timeout, check=False)
    except subprocess.TimeoutExpired:
        return {'status': 'timeout'}
    if completed.returncode:
        return {'status': 'error', 'returncode': completed.returncode,
                'stderr': completed.stderr[-2000:]}
    return json.loads(completed.stdout)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--self-test', action='store_true')
    parser.add_argument('--worker', action='store_true', help=argparse.SUPPRESS)
    parser.add_argument('--asc', type=Path, help='path to compiled asc_symbolic_driver')
    parser.add_argument('--cudd', action='store_true', help='also run optional dd.cudd backend')
    parser.add_argument('--cap', type=int, default=64 << 20)
    parser.add_argument('--timeout', type=float, default=20)
    parser.add_argument('--reps', type=int, default=3)
    args = parser.parse_args()
    if args.worker:
        worker(); return
    if args.self_test:
        self_test()
        if args.asc is None:
            return
    if args.asc is None or args.cap < 1 or args.timeout <= 0 or args.reps < 1:
        parser.error('provide --asc and positive cap, timeout and repetitions')
    if args.cudd:
        try:
            import dd.cudd  # noqa: F401; fail explicitly if missing
        except ImportError as error:
            parser.error(f'CUDD backend unavailable: {error}')
    rng = random.Random(150027)
    families = {
        'binary24': [1 << i for i in range(24)],
        'bridge33': [1 << (2*i) for i in range(32)] + [(1 << 63) + 1],
        'correlated8': [(1 << i) + (1 << (8+i)) for i in range(8)],
        'correlated12': [(1 << i) + (1 << (12+i)) for i in range(12)],
        'dense16': [rng.randrange(1, 200) for _ in range(16)],
        'random60bit14': [rng.getrandbits(60) for _ in range(14)],
    }
    print(json.dumps({'environment': platform.platform(), 'python': platform.python_version(),
                      'seed': 150027, 'cap': args.cap, 'timeout_seconds': args.timeout,
                      'repetitions': args.reps, 'cudd_wrapper': args.cudd}))
    for name, weights in families.items():
        targets = [0, MAX]
        for _ in range(16):
            targets.append(sum(x for x in weights if rng.randrange(2)) & MAX)
            targets.append(rng.getrandbits(64))
        expected = oracle(weights, targets)
        data = {'weights': weights, 'targets': targets, 'cap': args.cap}
        asc_input = f'{len(weights)} {len(targets)} {args.cap}\n' + ' '.join(map(str, weights)) + '\n' + ' '.join(map(str, targets)) + '\n'
        for rep in range(args.reps):
            backends = [('asc', [str(args.asc.resolve())], asc_input)]
            if args.cudd:
                backends.append(('dd.cudd', [sys.executable, __file__, '--worker'], json.dumps(data)))
            for backend, cmd, payload in backends:
                result = run(cmd, payload, args.timeout)
                if result['status'] == 'exact' and result['answers'] != expected:
                    raise RuntimeError(f'{name} {backend} oracle mismatch')
                print(json.dumps({'case': name, 'rep': rep, 'backend': backend,
                                  'expected': expected, **result}), flush=True)

if __name__ == '__main__':
    main()
