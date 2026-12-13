"""Run the frozen native harness, audit completeness, and distinguish failure ownership."""
import argparse
import collections
import csv
import itertools
import json
import math
import os
import pathlib
import subprocess
import sys

HEADER = 'family seed rep op policy status kind setup_us first_us repeat_us changed_us count_us membership_us mixed_us rss_kib count_hi count_lo single_count_us'.split()
INTERNAL = {'aa', 'p', 'r'}
EXTERNAL = {'cudd': {'carry', 'carry_cache', 'carry_direct', 'carry_packed'},
            'sylvan': {'sylvan1', 'sylvan4', 'sylvan_cache', 'sylvan_direct', 'sylvan_packed'}}
STATUS = {'exact', 'resource', 'timeout', 'execution_failure', 'semantic_failure', 'infrastructure_failure'}


def expected(engine, family, phase):
    seeds, reps = ((69200,), 1) if phase == 'smoke' else ((69203, 69209, 69217), 3)
    families = range(7) if family == 'all' else [int(family)]
    keys = set()
    for f, s, r, o in itertools.product(families, seeds, range(reps), range(4)):
        policies = INTERNAL | EXTERNAL[engine]
        if engine == 'cudd' and o == 3:
            policies = policies | {'fused', 'unfused'}
        keys.update((str(f), str(s), str(r), str(o), p) for p in policies)
    return keys


def audit(path, engine, family, phase, exit_code):
    want = expected(engine, family, phase)
    seen, counts, errors, external_errors = set(), collections.Counter(), [], []
    reported_failures = 0
    try:
        with open(path, newline='', encoding='utf-8') as stream:
            rows = csv.reader(stream, strict=True)
            if next(rows, None) != HEADER:
                raise ValueError('invalid CSV header')
            for row in rows:
                if len(row) < 6:
                    raise ValueError('truncated row')
                key, status = tuple(row[:5]), row[5]
                if key not in want or key in seen:
                    raise ValueError(f'unknown or duplicate observation: {key}')
                seen.add(key)
                if status not in STATUS:
                    raise ValueError(f'unknown status: {status}')
                policy = key[-1]
                if status == 'exact':
                    if len(row) != len(HEADER):
                        raise ValueError(f'malformed exact row: {key}')
                    if any(not math.isfinite(float(v)) or float(v) < 0 for v in row[7:]):
                        raise ValueError(f'invalid numeric result: {key}')
                    if any(not v.isdecimal() for v in row[14:17]):
                        raise ValueError(f'invalid integer result: {key}')
                elif len(row) != (7 if status.endswith('_failure') else 6):
                    raise ValueError(f'malformed {status} row: {key}')
                counts[(policy, status)] += 1
                if status.endswith('_failure'):
                    reported_failures += 1
                    item = {'key': key, 'status': status, 'detail': row[6]}
                    if status == 'execution_failure' and policy not in INTERNAL:
                        external_errors.append(item)
                    else:
                        errors.append(item)
    except (OSError, ValueError, csv.Error, UnicodeError) as exc:
        errors.append({'detail': str(exc)})
    if seen != want:
        errors.append({'detail': f'coverage mismatch: {len(want-seen)} missing rows'})
    if exit_code != int(reported_failures > 0):
        errors.append({'detail': f'harness exit mismatch: {exit_code}; recorded failures: {reported_failures}'})
    if not counts[('aa', 'exact')]:
        errors.append({'detail': 'no exact AA observations'})
    nonexact = sum(n for (_, status), n in counts.items() if status != 'exact')
    return {'engine': engine, 'family': family, 'phase': phase,
            'harness_exit': exit_code, 'observed': len(seen), 'expected': len(want),
            'ci_status': 'FAIL' if errors else 'PASS_WITH_COMPARATOR_FAILURES' if external_errors else 'PASS',
            'comparison_coverage': 'INCOMPLETE' if errors or nonexact else 'COMPLETE',
            'performance_qualification': 'NOT_EVALUATED',
            'counts': {f'{p}/{s}': n for (p, s), n in sorted(counts.items())},
            'hard_failures': errors, 'comparator_execution_failures': external_errors}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('harness', type=pathlib.Path)
    p.add_argument('csv', type=pathlib.Path)
    p.add_argument('exe')
    p.add_argument('engine', choices=EXTERNAL)
    p.add_argument('family', choices=[str(i) for i in range(7)] + ['all'])
    p.add_argument('phase', choices=['smoke', 'full'])
    args = p.parse_args()
    result_path = args.csv.with_suffix('.audit.json')
    if args.csv.exists() or result_path.exists():
        p.error('refuse to overwrite evidence')
    command = [sys.executable, str(args.harness), str(args.csv), args.exe, args.exe,
               args.engine, args.family, args.phase]
    result = audit(args.csv, args.engine, args.family, args.phase, subprocess.run(command).returncode)
    result_path.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    message = (f"{args.engine}/{args.family}/{args.phase}: {result['ci_status']}; "
               f"{result['observed']}/{result['expected']} rows; "
               f"coverage {result['comparison_coverage']}; performance NOT_EVALUATED; "
               f"{len(result['comparator_execution_failures'])} comparator execution failures")
    print(message)
    if result['comparator_execution_failures']:
        print('::warning::' + message)
    if os.environ.get('GITHUB_STEP_SUMMARY'):
        with open(os.environ['GITHUB_STEP_SUMMARY'], 'a', encoding='utf-8') as summary:
            summary.write('### Native benchmark audit\n\n' + message + '\n\n')
    return int(bool(result['hard_failures']))


if __name__ == '__main__':
    sys.exit(main())
