# ASC v14.0 — Universal Adaptive Representation Engine

Research release, final feature-development milestone before consolidation. Preserves the v13 public API and adds the standalone `AdaptiveSet` interface. C++20, standard library only, no mandatory external runtime. The optional inherited content store uses Python standard library. The old one-shot `decide`/`evaluate`, compiler and managed-store paths are unchanged. This is a research release, not a universal optimality, novelty or production-readiness claim.

## Interface and semantics

```cpp
#include "asc-v14.0.hpp"
#include <vector>
using namespace asc;
int main() {
    AdaptiveSet a(4ULL << 20), b(4ULL << 20), c(4ULL << 20);
    std::vector<U> x{6,6,6,6}, y{12,12};
    if (!a.build(x) || !b.build(y)) return 1;
    if (!c.compose(a,b,SetOp::minkowski)) return 2;
    return c.query(36) == Answer::yes ? 0 : 3;
}
```

A successful `build` constructs all representable unsigned 64-bit subset sums. `from_ranges(ranges,stride)` imports an arbitrary exact set of multiples of a positive stride: each sorted maximal disjoint non-adjacent interval [lo,hi] represents stride*k for every integer k in [lo,hi]. Empty ranges are valid; arbitrary offsets not divisible by the stride are represented symbolically or with stride one. `Kind::sparse` uses singleton interval records, not a separate compact array. A one-interval representation is classified arithmetic, including singleton and stride-one bands. No arithmetic wraps at UINT64_MAX; unrepresentable sums are discarded. `query` on an unavailable index returns `resource`. `cardinality(value,full)` distinguishes exactly 2^64 from uint64 counts.

`compose(a,b,op)` supports union, intersection, difference, and clipped Minkowski addition. Destination must be distinct from both inputs. A non-alias failure invalidates destination, leaving immutable inputs untouched. Self-alias is rejected without changing the existing object. `to_symbolic(dst)` and `to_intervals(dst,max_values,fuel)` are non-destructive conversions. The latter recognizes a complete lattice without enumeration when its budget permits; otherwise enumerates only accepted assignments, subject to a value and work cap. An unsuccessful conversion is not evidence that the underlying set is empty. Source storage is external to the destination budget.

`Policy` exposes max_runs=4096, max_pairs=65536, fuel=12000000, symbolic_fallback=true. Actual observed interval count controls fallback; a binary bridge hint may try symbolic first. The fuel bounds individual phases rather than all operations globally; conversion and fallback may each spend the specified allowance. It is not a trained policy, global optimizer, or adaptive variable-order arithmetic engine. No mandatory change to v13 one-shot dispatch is made.

`query_batch(targets,out,workers)` executes immutable queries on up to eight workers; for fewer than 1,024 queries it runs serially. `compose_batch(jobs,status,aggregate_cap,workers)` supports at most 256 independent jobs and eight workers. All sources must remain immutable and alive, all destinations distinct, and no destination may alias any input. The sum of destination payload budgets must fit aggregate_cap, including their conversion scratch. Failed preflight changes no destinations or statuses; otherwise each job has an independent success indicator. There is no shared mutable graph across workers, and no interdependent jobs within a batch. Callers must externally synchronize object mutation. Thread-launch failures fall back to serial execution of unlaunched partitions. Tracked heap excludes object storage, stack, thread runtime and allocator metadata, and external source/caller memory. Parallel execution does not promise a speedup.

## Mathematical correctness arguments

Let U=2^64-1. All results are restricted to [0,U].

### Normalized lattice representation and direct algebra

For input multiset A, let g=gcd(A), replacing zero gcd by one. Every representable subset sum equals g times a reachable coordinate in [0,floor(U/g)]. The reachable interval recurrence starts from [0,0] and takes union with a clipped translated copy after each weight. A merge of two sorted interval lists with overlap or adjacency preserves the exact union. Bundling m identical weights into positive multiplicities 1,2,4,...,last preserves all counts 0..m by induction (next bundle no larger than preceding total+1). Counts greater than floor(U/x) cannot contribute a representable sum, since inputs are nonnegative. Clipping is therefore sound. Same-stride union, intersection and difference use standard sorted interval sweeps. Same-stride Minkowski sum distributes over interval unions, and [a,b]+[c,d]=[a+c,b+d], clipped to the coordinate bound. Pair generation costs O(ab log(ab)) for a,b runs; union/intersection/difference cost O(a+b). Work and payload allocation are bounded; pathological fragmentation can produce resource exhaustion.

For strides s,t, membership in both lattices requires divisibility by l=lcm(s,t). On a physical overlap [L,H], exactly coordinates ceil(L/l)..floor(H/l) survive. If l exceeds U, only zero can be shared. The sweep examines overlaps of sorted intervals in linear time. For cross-stride Minkowski addition when t=ks and the fine interval [a,b] has width b-a>=k-1, translates by consecutive coarse coordinates have no gaps. The result is one fine-stride interval [a+kc,b+kd], clipped to the representable bound. A singleton coarse interval is also safe. Other cross-stride operations fall back to symbolic composition; no approximation is used.

### Symbolic conversion

A lattice interval [l,h] with stride g has a symbolic construction from binary multiplicity bundles spanning counts 0..h-l, followed by shift l*g. All products fit because h<=floor(U/g). The clipped symbolic shift and Boolean union from v13 preserve exactly this set. Union of the individual interval graphs gives the complete represented set. Arbitrary explicit ranges need not be materialized as individual values. Conversion failure is resource exhaustion, not a negative decision.

### Symbolic-to-arithmetic recovery

For each reachable ROBDD subfunction, compute the count N, minimum L, maximum H and gcd D of all pairwise differences (zero for a singleton). Terminal acceptance represents every assignment of the remaining bits; terminal rejection has count zero. A skipped variable adds independent zero/one bit choices, so it doubles count, increases maximum by that bit, and joins the difference gcd with that bit. A high child is translated by its tested bit; its difference gcd is unchanged. For two nonempty disjoint child sets, the union has count N1+N2, min/max extrema, and difference gcd gcd(D1,D2,|L1-L2|). This identity holds because every cross difference equals the difference between minima plus within-child differences. The root summary is obtained in topological order, handling skipped root variables as well. A nonterminal reduced graph cannot encode the full 2^64 domain; the accepting terminal is handled separately, avoiding count wrap.

Let g=gcd(L,D), or one if zero. Every member is a multiple of g, and all are between L and H. If N=(H-L)/g+1, the represented set equals every multiple of g in that interval, because the finite superset has exactly N members. No individual states need be enumerated. Otherwise the bounded traversal expands accepted assignments, sorts them, normalizes by their gcd and merges adjacent coordinates; failure leaves the destination unavailable. Summary computation is O(graph nodes) under fixed-width arithmetic and uses O(graph nodes) temporary payload. It recognizes origin-zero lattices, not every possible translated congruence class.

### Parallel independence

Each job reads only its source representations and writes only its preflight-validated unique destination/status. Query workers write disjoint output segments. Joining workers before return preserves completion semantics. No global memory safety proof or formal checker run is claimed; local ASan/UBSan and TSan results are provided.

## Qualification

Actual execution on x86-64 Linux, AMD EPYC 9V74, five visible logical CPUs. Compiler versions in environment.txt. Counts below are checks, not unique instances; sanitizer runs repeat the quick subset.

| Test | Result |
|---|---|
| v14 full targeted | 1,716,319 checks, 2,000 builds, 2,000 conversions, 10,000 algebra operations, zero unexpected Resource in those loops, zero mismatches |
| v14 ASan+UBSan quick | 206,499 checks, zero mismatches |
| v14 portable ASan+UBSan quick (-U__SIZEOF_INT128__) | 206,499 checks, zero mismatches |
| v14 GCC ThreadSanitizer quick | 206,499 checks, exit 0 |
| inherited v13 managed-store full suite | 1,276,371 checks, zero mismatches |
| inherited one-shot public suite | 5,236,536 evaluations, 91,538 resource-limited, zero mismatches |
| inherited direct backend | 21,012 checks |
| cross-process persistence | 120 membership checks and Python integration pass |
| inherited one-shot benchmark | 44 workloads, exact same answers and tracked peak heap |

New tests include independent original-value enumeration and set algebra, clipped overflow, arbitrary lattice intervals, forced symbolic build, bidirectional conversion, full-domain and almost-full-domain cardinality, empty sets, LCM overflow, holes preventing false band recognition, zero enumeration limit, low-budget failure, alias rejection, aggregate-cap rejection, parallel composition and 16,384 parallel queries. `conversion-demo.cpp` recovered [7,10^12] stride 6, containing 999,999,999,994 values, from a 2,652-byte retained graph into one 16-byte retained interval using zero enumeration, 7,072 bytes peak temporary tracked heap. This is 165.75x retained payload reduction, not runtime acceleration. Additional explicit resource failures are tested outside randomized counters.

## Benchmarks

`adaptive-benchmark-results.csv` uses GCC -O3 -march=native -pthread, seed 1402026, median of seven alternating batches. Precompiled algebra rows exclude source construction but include result construction and 256 queries; cold rows include both source builds. Both sides use a 64 MiB destination cap; source graphs external. Result heap excludes source storage. Algebra baseline is v13 DecisionIndex, since v13 has no unified algebra interface for arithmetic and intervals. Single-index cold rows instead compare with v13 SuperIndex (best existing general compiled query path). Parallel rows compare v14 serial vs four workers, not v13 vs v14; aggregate destination caps are identical. These are exploratory local results, not external SOTA comparisons.

| Workload | Baseline us | v14 us | Ratio |
|---|---:|---:|---:|
| Same-stride sum (reuse) | 16.75434 | 0.53662 | 31.22x |
| Different-stride compatible sum (reuse) | 24.49862 | 0.53182 | 46.07x |
| Different-stride intersection (reuse) | 4.45884 | 0.52220 | 8.54x |
| Sparse union (reuse) | 185.541 | 4.1946 | 44.23x |
| Sparse union (cold) | 547.751333 | 9.982 | 54.87x |
| Different-stride compatible sum (cold) | 60.49245 | 11.078 | 5.46x |
| Dense cold vs SuperIndex | 15.79775 | 10.85215 | 1.46x |
| Wide sparse cold vs SuperIndex | 7.27215 | 7.0989 | 1.02x |
| Bridge cold vs SuperIndex | 26.6905 | 26.3034 | 1.01x |
| 1,048,576 queries, 1 vs 4 workers | 18,929.799 | 5,057.669 | 3.74x |
| Eight independent compositions, 1 vs 4 workers | 164.906667 | 287.094667 | 0.574x |

Four-worker independent composition is slower on this small-job benchmark because startup/synchronization overhead dominates. Earlier bridge timing was 0.880x; final 1.015x indicates noise/no robust improvement. The 44 inherited one-shot workloads have geometric mean 1.00365x, worst individual 0.82885x (`wide_small_n`); all answers and peak heap exactly match. New API is opt-in; no claim that the old solver has been accelerated. Benchmark source validates answers against baseline and closed form where available; independent targeted oracles are separate.

## Reproduction

```
sha256sum -c SHA256SUMS
./run.sh
./sanitize.sh
./bench.sh
```

See `CONSOLIDATION-HANDOFF.md` for the next campaign. No v15 feature campaign was started. Outstanding: full historical matrix rerun on v14, native Windows/MSVC and other architectures, independent review, formal verification, external baseline comparison and prior-art review; dynamic ordering remains query-only, true learned routing and intra-graph parallelism are not implemented. Fixed object/thread memory is excluded from heap metrics. No repository was modified.
