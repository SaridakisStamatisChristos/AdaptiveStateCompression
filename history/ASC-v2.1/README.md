# ASC v2.1 — adaptive preprocessing and backend selection

This standalone C++20 header is a successor to the uploaded ASC v2.0. The v2.0 file in this package is byte-identical to the upload. No repository was modified. Use the same `asc::decide` or `asc::evaluate` API; rebuild consumers because `Stats` gained counters. Do not include both versions in one translation unit under the same namespace (the benchmark renames the old namespace for comparison).

```cpp
#include "asc-v2.1.hpp"
#include <array>
int main() {
    std::array<asc::U, 4> a{3, 5, 11, 17};
    return asc::decide(a, 16) == asc::Answer::yes ? 0 : 1;
}
```

## Changes

- Allocation-free preflight checks target equality, saturated eligible sum and GCD divisibility. GCD scanning stops once the divisor reaches one.
- Conservative direct bitset path bypasses sorting for cheap targets, preserving input order.
- Work-bounded speculative bitset probe, gated by an eight-item prefix bound. A stopped probe is inconclusive, never a negative answer. Original inputs remain intact.
- Existing exact reduction machinery is retained. Automatic routing chooses MITM when small-N/large-target cost estimates favor it, dense on small reduced targets and the original local interval controller elsewhere.
- New explicit `mitm`, `blocks`, `grow` modes. MITM is capped at 42 eligible items; the block-sparse engine merges three sorted word streams; growing bitsets account for both old and new allocations during resize.
- Automatic backend resource failure can retry the same reduced instance with a different representation before reclaiming preprocessing memory and retrying the original instance.
- All 18 original public modes remain recognized. Explicit modes still use original preprocessing; reduction certificates can bypass any requested backend.
- `Stats` adds `fast_paths`, `speculative_steps`, `mitm_calls`, `block_steps`, `growths`, `backend_retries`. `peak` accounts for owned array payload bytes (not allocator metadata, recursion stack, input storage, or process RSS). `steps` is not a common operation-count metric across different backends; MITM calls have a separate counter.

## Invariants and complexity

Only nonnegative unsigned 64-bit inputs are supported. Each item may be selected at most once. `yes`/`no` are exact decisions; `resource` is inconclusive; `invalid` means an unrecognized mode. For the preflight, dropping zeros and items larger than the target cannot change feasibility, a total below target proves infeasibility, and a nondividing GCD proves infeasibility. The direct and speculative bitsets implement the usual old-set union shifted-old-set recurrence, using descending indices. The probe only answers no if it has processed the full eligible stream. Block masks are exact, merged in increasing word index from the original and the low/high shifted streams; the last word is masked to the target. MITM enumerates clipped subset sums for one half, then searches complements of all feasible sums of the other half. All new dynamic arrays use the existing budget tracker; temporary coexistence is charged.

Preflight O(n) word operations (GCD operations have logarithmic bit-width-dependent cost). Dense worst-case O(n*T/64) word operations and O(T/64) words. Speculation is capped at 2048 source-word visits, with additional bounded allocation/zeroing and prefix work; the incomplete probe is discarded rather than resumed. MITM O(n*2^(ceil(n/2))) time including sorting and binary search, O(2^(floor(n/2))) stored sums, bounded by 42 items. Block merge O(b_i) work per step plus logarithmic membership search; b_i is the number of occupied words. The existing sorting/reduction complexity and NP-complete worst case remain unchanged. Growing dense buffers can consume more peak memory than fixed dense when both arrays coexist; they are opt-in. The policy uses conservative heuristic constants, not a trained or hardware-calibrated predictor. General bidirectional representation switching and a new adaptive item-order optimization have not been implemented. Block mode is available explicitly and as a resource fallback, not an always-on primary auto path.

## Reproduction

Run in this directory (Linux, GCC 14.2 and Clang 17 tested; AMD EPYC 9V74):

```sh
g++ -std=c++20 -O3 -Wall -Wextra -Wpedantic test.cpp -o test
./test
clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all test.cpp -o test-san
./test-san quick
g++ -std=c++20 -O3 -march=native benchmark.cpp -o benchmark
./benchmark
```

`test.cpp` uses independent byte-array DP and ordered-set oracles, exhaustive multisets, seeded random instances, large unsigned values, and varying memory caps. Resource answers are not counted as correct decisions, but are checked for budget compliance. Direct-engine/probe tests bypass the reduction machinery to exercise the added methods. The sanitizer run uses a smaller test configuration. The benchmark uses nine alternating paired batches, median per-call time, deterministic synthetic inputs, default 64 MiB cap, and actual v2.0 auto versus v2.1 auto. Answer encoding: 0=no, 1=yes, 2=resource, 3=invalid. In `wide_small_n`, v2.0 returns resource and v2.1 returns no; the ratio measures time to different outcomes and is not an equivalent-success speedup. Benchmark timings are exploratory, workload-specific and may vary. No external solver comparison, formal verification, Windows execution, or independent third-party certification was performed.

## Evidence files

- `test-results.txt`, `sanitizer-results.txt`: actual test output.
- `benchmark-results.csv`: actual benchmark output with peak tracked bytes, decisions and routing counters.
- `SHA256SUMS`: integrity manifest.

Status: empirically validated research candidate, not a universal performance or SOTA claim. Preserve v2.0 for rollback.
