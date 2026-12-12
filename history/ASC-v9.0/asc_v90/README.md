# ASC v9.0 — Symbolic reachability compiler

Research successor to ASC v8.0. C++20, standard library only. Exact decision on unsigned 64-bit nonnegative integer subset-sum. `resource` means no conclusion, never a negative answer. Original v8.0 header included unchanged. No repository changes or global optimality, novelty or SOTA claim.

## New architecture

- `DecisionIndex`: canonical reduced ordered binary decision diagram (ROBDD) over the 64 bits of a reachable sum, ordered least-significant bit first. Terminals denote constant Boolean functions. Unique-table interning merges identical nodes and eliminates redundant tests. A carry transducer implements exact translation by a weight; Boolean OR adds the translated set. Intermediate structures are compacted to the reachable final canonical DAG.
- `SuperIndex`: bounded representation graph across the factorized compiler, coordinate compiler and new symbolic compiler. An inexpensive bit-structure heuristic tries the diagram first on wide, mostly power-of-two instances containing bridge weights; otherwise tries the v8 compiler first. Failed candidates are released before another candidate is attempted. This is heuristic routing, not global execution-graph optimization.
- `DecisionIndex::equivalent`: exact comparison of canonical reachable-sum functions, including equivalence of distinct multisets; not a test of input identity. `resource` if an index is unavailable.
- Portable canonical snapshots: `snapshot_size`, `write`, `verify_snapshot`. Verification rebuilds from original weights and compares the entire canonical graph. No unchecked import of externally supplied graph semantics. It is not a fast persistent loader or cryptographic proof.
- `decide_batch` now uses `SuperIndex` at its existing eight-query threshold; all prior modes preserved. New explicit modes `bdd`, `super` bring the accepted mode count to 27. The default one-shot `auto` route is unchanged. `CompiledIndex` remains available for applications requiring the v8 routing and lower dispatch overhead.

```cpp
#include "asc-v9.0.hpp"
#include <vector>
std::vector<asc::U> weights;
for (unsigned i=0; i<30; ++i) weights.push_back(asc::U(1) << (2*i));
weights.push_back((asc::U(1) << 59) + 1);
asc::SuperIndex idx(256ULL << 10);
if (idx.build(weights)) {
    auto yes = idx.query(1);
    auto no = idx.query(2);
    auto strategy = idx.strategy(); // 3 = decision diagram; 1 = factors; 2 = coordinates
}
asc::DecisionIndex d(256ULL << 10);
if (d.build(weights)) {
    std::vector<std::byte> wire(d.snapshot_size());
    if (d.write(wire)) {
        asc::DecisionIndex verified(256ULL << 10);
        if (verified.verify_snapshot(weights, wire)) {
            auto eq = d.equivalent(verified);
        }
    }
}
```

All successful diagram queries are exact, with at most 64 bit tests. Zero remains reachable (empty subset). Index build failure invalidates prior state; the input may be modified after successful construction. Concurrent const queries require no concurrent rebuild. `DecisionIndex` accepts at most 4096 weights, 262144 allocated nodes and a default cumulative construction fuel of 12000000 charged visits/probes. Fuel is not a wall-clock bound; memory caps cover tracked heap payloads, not caller buffers, fixed object/stack memory or allocator metadata. Each construction retries with successively larger bounded allocations, releasing failed candidates. Worst-case exponential diagram growth remains possible.

## Exactness arguments

Let R_i be the set of representable sums after processing i weights, clipped to [0,2^64-1]. Initially R_0={0}. For a nonnegative weight x, R_{i+1}=R_i union {s+x : s in R_i, s+x<=2^64-1}. Clipping is exact because subsequent additions are nonnegative. For output bit y at position l, fixed weight bit b and incoming carry c, the unique input bit is a=y XOR b XOR c. The next carry is floor((a+b+c)/2). Starting with carry zero and rejecting a nonzero final carry implements the inverse of non-wrapping addition. Induction on remaining bits establishes that `shifted` represents precisely the translated set. `unite` represents Boolean OR by Shannon expansion at the smallest present variable level; induction on that level proves exactness. Therefore induction on weights proves the final diagram represents R_n. Terminal 1 means every remaining bit assignment is accepted; skipped variables are unrestricted. A `resource` result does not imply nonmembership.

For fixed variable order, reduced ordered diagrams are canonical: a nonconstant Boolean function has a unique earliest essential variable and unique low/high restrictions, which are canonical by induction. Equal-child elimination removes nonessential tests and unique-table interning shares identical triples. Compacting with deterministic low-before-high postorder gives canonical node IDs, including shared subgraphs. Consequently structural equality of successful final diagrams is equivalent to equality of reachable-sum functions. The snapshot verifier compares exactly those IDs and triples to a recomputation; it rejects a graph whose function differs, even if the forged graph is structurally valid. This is an argument about the algorithm, not machine-checked formal verification of the C++ implementation.

Snapshot wire: 8-byte little-endian magic, 8-byte allocated final node count (including implicit terminals), 8-byte root ID, then 24-byte triples (level, low ID, high ID) for IDs 2 onward. Invalid length, magic, bounds, root or canonical node mismatch fails closed. Snapshots can be identical for distinct datasets with identical reachable sets by design. Verification requires reconstruction work and sufficient resources.

## Evidence (locally executed)

GCC 14.2.0, Clang 17.0.0; AMD EPYC 9V74 host. All inherited public, direct backend, structural, index and compiler suites passed. Main legacy public-mode suite: 5,236,536 evaluations, 91,538 resource answers, zero incorrect decisions. Direct backends: 21,012 checks. The new targeted suite passed 113,036 counted checks, 2,099 successful diagram builds, 3,301 resource-limited builds, 225 snapshot checks and five explicit diagram-selection cases (selection count excludes direct builds); separately exercises canonical equivalence, input reversal, tamper rejection, overflow, zero, dense, wide random, bridge and randomized multi-bridge families. 6,266,373 total counted decision/structural checks across full suites and quick holdouts (not unique instances; some are repeated modes and structural checks). ASan/UBSan portable-arithmetic runs passed an additional 491,256 counted checks. Quick holdouts: 180 and 72 cases, 11 and 5 resource answers, respectively, no mismatches. Full extended holdouts were not rerun. One combined command timed out after four inherited structural suites; all remaining structural suites subsequently completed in a separate invocation. See individual result files.

## Benchmarks

`benchmark-results.csv`: 44 inherited one-shot workloads, nine alternating batches, equal cap, v8 versus v9. Geometric mean ratio 1.01413x, min 0.94007x, max 1.44542x; all statuses unchanged. No general one-shot speed improvement claimed; automatic route unchanged and timing differences may reflect measurement noise.

`diagram-benchmark-results.csv`: v8 CompiledIndex versus v9 SuperIndex, same heap budget, same 256 queries, independent bit-mask oracle (bridge cases) or dense DP oracle. Seven alternating batches, medians, fixed seed 91207. On 21 weights v9 takes 37.907 us including construction and queries versus 5481.89 us in v8 (144.614x); query-only 5.29748x; retained payload 1020 bytes versus 8388608 bytes (8224.13x smaller). On 17 weights, build-inclusive 10.1019x faster but query-only 0.824713x. On 25 and 31 weights v8 cannot construct its reusable index even with 64 MiB, while v9 returns exact decisions on all 256 queries. With 31 weights at 256 KiB cap, v9 uses 147456 bytes peak and 1140 bytes retained, 93 nonterminal nodes, and takes 66.34 us including build plus queries. This family has 2^31 distinct reachable sums, since the low 30 single-bit weights have distinct subsets and the additional bridge's high bit separates the two sets. An explicit uint64 list of every sum would take 16 GiB payload, but this is a hypothetical uncompressed list, not a measured v8 allocation. V8's failed compiler attempts are capability comparisons, not speedup ratios. The ordinary dense and full binary compiled cases remain slightly slower under the new dispatch; use the existing CompiledIndex where appropriate. No external baseline or general optimality claim.

## Reproduction

`sha256sum -c SHA256SUMS`; `./run.sh` (full main suite and quick holdouts); `ASC_FULL_HOLDOUT=1 ./run.sh` for extended holdouts; `./sanitize.sh`. `CXX` and `SAN_CXX` override compilers. Both benchmarks are included. Timings are local microbenchmarks, not guaranteed performance.

## Deferred research

Global execution-graph search, LLL-based discovery, arbitrary-dimensional basis reduction, adaptive variable ordering, incremental diagram garbage collection during construction, full trusted/persistent fast-load support, hardware calibration, independently machine-checked proofs, Windows CI and external SOTA comparisons. This is an implemented bounded symbolic compiler, not a resolution of the NP-complete worst case. No repository was modified.
