# ASC v7.0 — Generalized Mathematical Representation Discovery

Research implementation; exact, resource-bounded unsigned 64-bit subset sum. C++20 standalone header. This package preserves the verified v6.0 header byte-for-byte, and adds three independently exercised mechanisms: generalized mixed-radix coordinate planning, an implicit residue-pruned decision DAG, and a reusable compiled-coordinate reachability index. Existing 23 execution modes remain; `dag` is the 24th. No repository has been changed. No claim of global novelty or universal performance superiority is made.

## Public use

```cpp
#include "asc-v7.0.hpp"
#include <vector>
std::vector<asc::U> a{5,5,2,2,2,2,2,1};
std::vector<asc::U> scales{5,2};
auto single = asc::decide(a, 10); // yes
// Optional zero-heap bounded decision DAG:
auto dag = asc::decide(a, 10, 0, "dag");
// Optional explicit scale hint: full validation, not a trusted proof.
asc::Stats stats;
auto hinted = asc::decide_coordinates(a, 10, scales, 64ULL<<20, stats);
// Reusable index for multiple targets; construction can return false.
asc::CoordinateIndex index(64ULL<<20);
if (index.build(a, scales)) {
    auto yes = index.query(10);
    auto no = index.query(22);
}
```

`Answer::{yes,no,resource,invalid}` semantics are retained. The coordinate hint API may return `resource` for a malformed/unprofitable hint, exhausted enumeration, or insufficient budget; this is never a negative answer. Low-level helpers such as `coordinate_execute` and `coordinate_targets` are internal and require a validated basis/plan, not arbitrary serialized structs. `CoordinateIndex` owns its bitmap and validated basis, never borrows input storage, is non-copyable/non-movable, and clears an existing index before attempting a rebuild. A failed rebuild leaves an empty, unready index. Const queries do not mutate the index; simultaneous rebuild/query is not supported. The heap budget counts payload allocations, not allocator overhead, stack, input or caller allocations.

## 1. Generalized coordinate basis and exactness argument

Given decreasing positive scales b_0,...,b_(d-2), recursively perform integer quotient/remainder on each eligible nonnegative weight x. Choose b_(d-1) as the GCD of nonzero final residuals. Every eligible x then satisfies x = sum_i b_i c_i(x), with c_i(x) >= 0. For a single-target query, ignoring zero weights and weights larger than T preserves feasibility. The index instead includes all weights. Reject invalid or degenerate scales, overflow or excessive resources without making a feasibility claim.

Let M_i = sum_x c_i(x). Any subset coordinate vector u has 0 <= u_i <= M_i. Define p_(d-1)=1 and p_i = product_{j>i}(M_j+1). The encoding y(x)=sum_i p_i c_i(x) is additive. On the bounded coordinate box, y(u) is injective: successive division/remainder by the mixed radices recovers every coordinate (radix 1 corresponds to a coordinate fixed at zero). The implementation checks the entire packed span sum_i p_i M_i and all products against UINT64_MAX; no wrapping can alias coordinates.

For target T, enumerate every vector u in the box satisfying sum_i b_i u_i=T. For a recursion node with remaining target R at level i, the suffix maximum H and GCD G bound the candidate coordinate k: 0<=k<=M_i, b_i*k<=R, and R-b_i*k<=H. Suffix sums saturate at T, which is an upper bound on every residual and thus does not remove any feasible branch. Also R-b_i*k must be divisible by the suffix GCD. Solve the congruence using exact modular inverse/multiplication; its full solution is a single residue class modulo G/gcd(b_i,G). Iterate all k in this class within the interval. The final coordinate is determined by divisibility and its bound. Inductively this enumerates exactly all compatible box vectors. Empty completed enumeration is a sound negative certificate, even if the box overapproximates reachable coordinate vectors. If fuel or goal storage is exhausted, discard the partial enumeration and return no plan.

A reachable packed goal corresponds to a subset with the same coordinate vector (injectivity), hence the original target. Conversely every original solution produces one of the enumerated packed goals and a reachable packed sum. This proves the feasibility equivalence under the checked conditions. All packed weights are nonnegative, so clipping bitset DP to the largest compatible packed goal does not lose a solution. With one compatible goal the existing reduction engine can instead solve a transformed instance. With multiple goals, execute the packed Boolean generating function once.

Discovery is deliberately heuristic: first-four GCD on a sorted instance, then GCD of successive nonzero residual samples; a full validated basis/target scan is mandatory before any decision. It activates only on sufficiently large instances and targets, after the v6 hierarchy path, and prefers the smallest eligible span. This is not a general LLL or lattice-basis reduction algorithm. The implementation uses bounded dimension 16, up to 4096 input weights for this planner, 256 compatible packed goals and 20,000 target-enumeration nodes per candidate. More than one dimension or a large scale is not itself evidence that compression is profitable. An active single-query plan requires packed span < T/2. Dense coordinate execution and the index require an estimated <=4 million item-word updates as well as a fitting allocation.

## 2. Implicit decision DAG

A node `(i,R)` asks whether a subset of the first i sorted eligible weights sums to R. Its two successors are `(i-1,R)` and `(i-1,R-w_i)` where the latter is admissible. The exact recurrence is their logical OR. Precomputed prefix sums and GCDs prune impossible nodes; prefix cyclic reachability for moduli 63 and 64 prunes nodes whose target residues cannot occur. Residue presence is never treated as sufficient for a yes answer. The cache uses full `(i,R)` comparison, and only completely rejected nodes are stored. Collisions evict evidence but cannot produce a false rejection. Exhausted fuel is propagated as `resource`, not as a negative. Recursion depth <=128 and 1024 stack cache entries; fuel is 120,000 in explicit mode and 30,000 in auto fallback. This is an implicit, bounded decision DAG, not a canonical BDD implementation. Auto fallback is tried after existing backends have failed, and also after the original-input fallback has failed. It does not weaken exactness. Stack use is not included in the heap budget.

## 3. Reusable coordinate index

A caller-supplied scale sequence is checked against the entire immutable logical instance. Construct the packed Boolean subset-sum bitmap over its entire bounded span once. Each query enumerates all compatible coordinate targets and performs bitmap membership tests. The proof in section 1 applies with bounds taken from all weights instead of target-eligible weights. No cross-instance negative cache or untrusted serialized certificate is used. A query may still return `resource` if compatible-goal or node limits are exceeded. This is reusable validated representation evidence, not a standalone proof-carrying certificate format.

## 4. Complexity

For n weights and d coordinates, one basis-validation pass costs O(nd) integer division/GCD operations, with fixed-width arithmetic; each candidate enumeration is bounded by the fuel limit F, with modular arithmetic at its nodes. Dense packed DP uses O(n ceil((P+1)/64)) word operations and O(ceil((P+1)/64)) words for packed span P. A compiled index uses the full packed span and pays the DP cost once; queries pay bounded coordinate enumeration and membership checks only. The implicit DAG uses bounded node expansion and O(n + cache_size) stack storage plus recursion; the unconstrained search remains exponential. No polynomial worst-case result for subset sum is claimed.

## 5. Executed qualification

GCC 14.2.0, `-std=c++20 -O3 -march=native`, AMD EPYC 9V74. Clang 17.0.0, `-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -U__SIZEOF_INT128__` on quick versions of main, new structural and index tests. The full qualification suites were executed individually; one aggregate command timed out after completing six inherited suites, and remaining suites were executed separately. All recorded test outputs are included. `run.sh` and `sanitize.sh` reproduce the commands; the inherited optional NTT benchmark is retained in the runner but was not remeasured in this campaign. No Windows, external SOTA, LLL, machine-checkable formal proof, or independent human reviewer qualification is claimed.

- Main: 5,236,536 evaluations across 24 modes; 2,206,804 yes; 2,938,194 no; 91,538 resource; 21,012 additional direct backend checks; no mismatches or tracked-budget violations.
- Inherited structural suites: see exact logs. All passed.
- New dedicated tests: 27,758 coordinate checks (2,586 active plans, 642 multi-goal plans, 3,377 completed rejections), 16,000 DAG checks (9,663 decided, 23,266 cuts, 536 memo hits), 11,303 public coordinate/integration checks, 49,508 index checks. Index tests included 1,500 successful builds, actual 16-dimensional bitmap with span 65,535, three compatible packed goals for one target, input mutation, failed rebuild, zero heap and original-sum overflow. No mismatch.
- Sanitizer quick suites: 476,360 total reported checks including direct backend and index checks; zero detected errors. Portable arithmetic was exercised by removing the native int128 macro.
- v5-origin holdout: v6.0 201 resource / 1,800 (preserved source log), v7.0 96 / 1,800; zero-heap decisions 424 -> 525. v6-origin holdout: 112 -> 38 resource / 720; zero-heap decisions 128 -> 202. The prior conversation's v5-origin counts differ from the actual v6.0 archive; the archive is authoritative here. Resource is an inconclusive outcome, not correctness failure. Same fixed seeds and original-value reference solvers.

## 6. Benchmarks and negative results

`benchmark.cpp` compares both versions within one process, same memory caps and inputs, nine alternating batches with median time. Seed 424242. The 42 inherited workloads have geometric mean speed ratio 1.01565; the worst ratio 0.812212 is the tiny register case (20.65 ns -> 25.42 ns). This is a regression, not a universal improvement. The final and exploratory CSVs are retained. Four-scale positive: 851.272 -> 827.446 us, ratio 1.0288, peak 1,340,800 -> 1,093,696 bytes. Four-scale negative: 3124.78 -> 8.196 us, ratio 381.257, peak 3,057,408 -> 384 bytes (7962x). Both return identical exact decisions. The four-scale construction has strictly separated coordinate sums; original +1 cannot be represented, because the lowest coordinate is a multiple of 1009 and all total lower contributions fit below the next scale. Positive targets are constructed from actual subset sums.

`index-benchmark.cpp` uses 24 weights, 256 queries (128 constructed positives and their +1 negatives), fixed seed 712783. Nine alternating median batches. v6.0 automatic repeated execution: 2833.47 us. v7 index query-only batch: 44.708 us; setup (construction plus one query): 295.757 us; total 340.465 us, 8.32236x amortized speedup. Query-only 63.3773x. Index owns 452,448 bytes compared with baseline maximum 98,496 bytes per query, so the improvement trades retained memory and setup for repeated-query throughput. Every result was compared with baseline and known construction. Explicit scales are supplied; discovery cost is not included because this is the reusable-index API, not automatic single-instance performance. Benchmarks are local exploratory measurements, not general SOTA evidence.

## 7. Remaining obligations

- General lattice basis discovery and global transformation optimization are not implemented; scale discovery is bounded and deterministic.
- No serialized independently checkable proof object or cross-instance cache; reusable basis and bitmap are validated internally.
- No unrestricted dimensionality; 16 is the configured maximum, with real 16-dimensional tests.
- No canonical BDD or general learned adaptive execution graph; the new DAG is an exact memoized search backend with bounded fallback routing.
- Native Windows and external baselines remain unverified. No universal acceleration or formal verification claim.

Original v6.0 source and the baseline manifest remain unchanged. The SHA256SUMS file binds the contents of this research package.
