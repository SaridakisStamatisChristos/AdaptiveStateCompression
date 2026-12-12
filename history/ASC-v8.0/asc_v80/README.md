# ASC v8.0 — Factorized mathematical compiler

Research successor to ASC v7.0 (unchanged baseline included). C++20, standard library only. Exact decision on unsigned 64-bit nonnegative integer subset-sum. `resource` means no conclusion, never a negative answer. No repository changes. No claim of global optimality, novelty or SOTA.

## New API

```cpp
#include "asc-v8.0.hpp"
#include <vector>
std::vector<asc::U> a{2,3,2000,3000};
asc::CompiledIndex idx(64ULL << 20);
if (idx.build(a)) {
    auto yes = idx.query(2005);
    auto no = idx.query(2004);
}
std::vector<asc::U> targets{0,1,2,3,5,2005,2004,5005};
std::vector<asc::Answer> answers(targets.size());
auto stats = asc::decide_batch(a, targets, answers);
```

All 24 old modes are preserved; `compile` is an additional explicit one-shot mode. The automatic one-shot path retains the old routing and tries a factor index after an otherwise resource-limited large instance. `CompiledIndex` is intended for repeated queries. With explicit hints it tries the old coordinate index first; otherwise factorized storage first, then bounded scale discovery. `strategy()` returns 1 for factors, 2 for coordinates, 0 for no index. The batch API attempts compilation at eight or more targets, falls back to one-shot solving if building or querying is inconclusive, and releases retained state before one-shot fallback. The threshold is a heuristic, not learned or hardware-calibrated. Input arrays may be changed after successful build; rebuild failure invalidates the prior representation. Concurrent const queries require no concurrent rebuild.

`FactorIndex` exposes `certificate()`, `factors()`, `intervals()`, `live_heap()` and `peak_heap()`. `FactorCertificate` can be serialized in an explicit little-endian wire format (`wire_size`, `write`, `read`), then verified by passing its address to `FactorIndex::build(a,&certificate)`. Import checks the canonical structural cuts against the supplied weights and rebuilds exact local reachable sets. This is a structure certificate, not an authenticated dataset digest, a proof of an arbitrary answer, or a serialization of the complete reachability index. Wire format: 8-byte magic, 8-byte count, then pairs of 8-byte prefix end and base, maximum 64 pairs. Parsing rejects malformed length, magic, count, zero bases and nonmonotone/invalid endpoints. Verification compares recomputed canonical certificate.

## Mathematical contract and arguments

Sort the nonzero weights. A cut after prefix P with sum L is permitted when gcd(S)>L, where S is the entire remaining suffix. Overflow in L prohibits further cuts. Partition at all legal cuts. Each group G has base b=gcd(G), and its local quotient reachability set R is the set of sums of x/b for x in G, clipped to floor(UINT64_MAX/b). For every group except the lowest, its base is at least the suffix gcd at the immediately preceding cut (indeed a multiple), hence exceeds the total sum of every lower group. For the highest group, every solution is b*q+r, where q is in R and 0<=r<b, as the lower groups sum to at most L<b. Euclidean quotient/remainder are unique; therefore membership reduces to q in R AND membership of r in lower groups. Apply induction over groups; the lowest group's remainder must be zero. Conversely, concatenate local witnesses. No mixed-radix product of local state spaces needs to be constructed. Clipping is safe because all original weights are nonnegative and queries are <=UINT64_MAX.

Local representations: complete band if sorted normalized weights satisfy q_i<=1+sum previous; induction on interval union [0,L] union [q,q+L] proves coverage. Saturation at the maximum representable quotient preserves all queryable sums. Otherwise use a full bitset (bounded estimated word work) or canonical maximal disjoint intervals. Interval DP repeatedly merges exact R and R+q clipped to local span, coalescing overlaps and adjacency. Induction on processed weights proves exact reachability. A global complete-band certificate bypasses all factor queries when available. The basis-discovery fallback uses prefix gcd seeds and successive residual gcds, validates every proposed basis on the full input, then invokes v7's bounded coordinate index. It does not implement LLL or arbitrary integer lattice reduction.

Space: O(n) temporary sort and suffix gcd buffers, plus sum of local representation sizes, rather than product of local cardinalities. Build O(n log n) sorting plus local DP costs; bitset cost O(sum_i n_i*ceil((span_i+1)/64)); interval merge cost O(sum of intermediate run counts). Query O(number of groups + sum log(interval counts)) or O(1) with global band; coordinate fallback retains v7 query bounds. Worst-case exponential state growth is unchanged. Up to 4096 input elements and 64 factors; default local construction fuel 4 million estimated word/run work units, not a time bound. Heap cap counts payload allocations, including temporary factor buffers; excludes allocator metadata, caller buffers and fixed-size stack/object memory.

## Evidence (local executed, not formal verification)

GCC 14.2.0, Clang 17, AMD EPYC 9V74, C++20. v7 SHA manifest verified before modifying and original header compared byte-for-byte. GCC -O3 -march=native tests, ASan/UBSan -O1 with native 128-bit arithmetic disabled. Main legacy modes: 5,236,536 evaluations, 91,538 resource answers, zero wrong answers; 21,012 direct backend checks. All inherited structural suites passed; new targeted suite 116,690 counted membership/decision checks, 4,413 successful factor builds, 2,787 resource-limited builds, 1,399 multifactor builds, 30,326 accumulated retained intervals, one explicit automatic coordinate discovery case. Certificate roundtrips/rebuild, corrupted wire, truncated wire, failed rebuild, batch fallback, all 64 binary factors and UINT64_MAX boundary were exercised. New sanitizer suite 21,090 checks; inherited sanitizer quick 464,352 evaluations and 4,212 direct checks. Counts are checks, not necessarily distinct instances; resource answers are permitted. Separate build/serialization assertions are not included in the decision counts. Full combined suite hit the command timeout at the first long holdout; the remaining structural tests were run independently and both holdouts rerun at their original quick sizes (180 and 72 evaluations). Full 1800/720 holdouts not requalified in this campaign. Earlier inherited structural tests were run before the last compiler-only additions; final public and new compiler suites rerun after final header changes.

## Benchmarks

`benchmark-results.csv`: 44 inherited one-shot workloads, nine alternating batches, equal cap, v7 vs v8. Geometric mean 0.99335x; worst 0.870137x (clustered), best 1.04458x. All decision statuses unchanged. No general one-shot acceleration claimed.

`compiler-benchmark-results.csv`: seven alternating batches, medians, fixed seed 8077, independent expected decisions for every query, v7 repeated one-shot vs v8 compiled factor index. Same cap 64 MiB. Both returned exact answers for every query. Six independent scales: 199.878x including compilation, 542.809x query only; binary all UINT64 targets: 62.387x including compilation, 411.985x query only; ordinary dense: 236.849x including compilation, 3583.18x query only. Query-only excludes compilation; construction-inclusive is primary. Baseline is v7 one-shot API, not a comparison with an optimized externally built reusable index. Peak memory is higher in these cases due to temporary sorting and suffix buffers; retained heap is 96 bytes, 0 bytes and 0 bytes, respectively. Fixed object memory is not zero. Timings are local microbenchmarks, not universal speedups.

## Reproduction

`sha256sum -c SHA256SUMS`; `./run.sh` (full main suite and quick holdouts); `ASC_FULL_HOLDOUT=1 ./run.sh` for extended holdouts; `./sanitize.sh`. `index-benchmark.cpp` and `ntt-benchmark.cpp` are inherited optional experiments, not rerun or used in the above performance claims. `CXX` can override compiler. Original v6 header retained only to reproduce inherited optional index benchmark.

## Deferred research

LLL, canonical reduced binary decision diagrams (the new interval representation is canonical but is not a BDD), full persistent reachability serialization, cross-dataset certificate reuse without reconstruction, arbitrary execution-graph synthesis, hardware-aware compilation, global planner optimization, independent formal checker, Windows runtime qualification and literature/external SOTA comparisons. New basis discovery remains bounded. No repository was modified.
