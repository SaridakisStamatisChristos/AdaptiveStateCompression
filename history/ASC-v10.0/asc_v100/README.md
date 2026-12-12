# ASC v10.0 — Adaptive symbolic optimization engine

Research successor to ASC v9.0. Standalone C++20, standard library only. Exact decision on unsigned 64-bit nonnegative integer subset-sum. `resource` means no conclusion, never a negative answer. Original v9.0 header included byte-for-byte unchanged. No repository changes or global optimality, novelty or SOTA claim.

## New architecture

- **Symbolic garbage collection:** `DecisionIndex` reclaims unreachable nodes between complete weight transitions, remaps surviving IDs, reconstructs the unique table and invalidates the memo epoch. It does not collect while a symbolic operation is in progress. Canonical compaction still happens at the end. `collections()` and `transitions()` include work from retried attempts (failed appends restore their prior counters).
- **Multiplicity scheduling:** on inputs of at least 64 weights, sort a fixed-size stack buffer and encode equal weights into binary multiplicity bundles. The number of representable copies is bounded by UINT64_MAX/weight. Smaller inputs preserve input order. The order of Boolean variables is still fixed LSB-first.
- **Transactional incremental compilation:** `DecisionIndex::append(weights, fuel)` extends the existing function without replaying prior weights. A failed append leaves the original canonical graph and its answers intact; a failed ordinary build invalidates the prior graph. The original graph remains resident during append and is charged to the same budget.
- **Exact cardinality:** `DecisionIndex::cardinality(value, full)` returns the exact count of distinct reachable unsigned 64-bit sums. `full=true,value=0` represents 2^64; otherwise `value` is the count. Returns false if unavailable or temporary allocation fails. Querying cardinality mutates peak accounting; use external synchronization with concurrent operations.
- **Trusted persistent restoration:** `restore_trusted_snapshot(bytes, fuel)` validates the graph format, edge ordering, reduction, uniqueness, reachability, canonical numbering and inclusion of zero. It does NOT authenticate the snapshot or establish correspondence to original weights. Use the existing `verify_snapshot(weights, bytes)` for semantic validation against weights from untrusted provenance. A failed restoration invalidates the old index. The v9 snapshot wire format remains compatible.
- **Hierarchical hybrid compilation:** `HybridIndex` finds cuts where the suffix GCD exceeds the entire prefix sum. Each normalized independent group can use a complete band, factor/interval/bitmap index or symbolic BDD. The global heap cap accounts for dynamically allocated child objects and their tracked heap payloads. Sorted work and suffix buffers are also budgeted. Failed candidates are released before trying alternatives. `SuperIndex` adds strategy 4 and uses a bounded structural hint to try hybrid compilation first when suitable; otherwise it retains its previous factor/coordinate/diagram routes and attempts hybrid fallback. The main one-shot `auto` route and 27 accepted mode strings are unchanged. The hybrid index deliberately rejects fewer than two groups; `SuperIndex` handles single-group fallback.

## Usage

```cpp
#include "asc-v10.0.hpp"
#include <vector>
std::vector<asc::U> initial{1, 4, 16, 64};
std::vector<asc::U> additions{256, 1024};
asc::DecisionIndex d(1ULL << 20);
if (d.build(initial)) {
    bool committed = d.append(additions); // false => old index remains valid
    auto q = d.query(5);
    asc::U count; bool full;
    bool counted = d.cardinality(count, full);
    std::vector<std::byte> bytes(d.snapshot_size());
    if (d.write(bytes)) {
        asc::DecisionIndex restored(1ULL << 20);
        // Only use this path for trusted snapshots.
        bool ok = restored.restore_trusted_snapshot(bytes);
    }
}
asc::SuperIndex planner(64ULL << 20);
if (planner.build(initial)) {
    auto q = planner.query(5);
    auto strategy = planner.strategy(); // 1=factor,2=coordinate,3=BDD,4=hybrid
}
```

## Exactness arguments and scope

Let R be the set of representable sums in [0,2^64-1]. The existing carry transducer implements non-wrapping translation and Boolean OR implements R <- R union (R+x). For nonnegative weights, clipping outside this domain at any transition loses no future representable sum. Processing order therefore does not change the result. A bundle sequence of sizes 1,2,4,...,last covers all integer counts from 0 to the number of copies: if earlier bundles cover [0,k], a next bundle of size <=k+1 gives an adjacent or overlapping interval [size,size+k]. Counts exceeding UINT64_MAX/x cannot participate in any representable sum, so capping them is safe. Each bundle multiplication is consequently overflow-free.

All nonterminal BDD edges point to older IDs because children are interned before their parents. At a transition boundary, only the current root is needed. Marking precisely its descendants, then traversing old IDs in increasing order and replacing each surviving edge with its already computed child ID, gives an isomorphic graph. Moving nodes toward smaller IDs cannot overwrite a node that has not been processed. Rebuilding the unique table preserves reduction and invalidating memo epochs prevents stale IDs from being reused. Final canonical low-before-high postorder numbering is unchanged. For append, the retained old graph is not mutated; working copies are charged to the same budget, and the old graph is swapped back on exhaustion. The commit therefore represents R_old extended by the new weights, while rollback preserves R_old exactly.

For cardinality, let C(v) count satisfying assignments from the variable level of node v through bit 63. For a nonterminal at level l, sum its two child counts, multiplying each nonterminal child by 2^(child_level-l-1) for skipped variables. False terminal contributes zero; true contributes 2^(63-l). Children precede their parents so a single forward pass suffices. For a nonconstant reduced function, the full-domain count is strictly less than 2^64, so each nonterminal count and final shift is representable; constant true is handled separately. Time and temporary storage are O(number of nodes). No enumeration of distinct sums is necessary.

For hybrid compilation, for any valid cut with upper weights divisible by g and lower sum strictly less than g, T=gq+r, 0<=r<g, has a subset representation iff the normalized upper group can realize q and the lower group can realize r. Repeating the argument from the highest group down is exact. Each group base is its GCD, which is a multiple of the relevant suffix GCD and hence larger than the preceding total at a cut. Each normalized group uses an exact local solver; a complete lattice band has no holes by the usual contiguous-coverage induction. Saturating spans at UINT64_MAX/base is safe for unsigned targets. If cumulative prefix sum overflows, further cuts are prohibited. The structural hint is only a cost heuristic, not a premise of correctness. Global worst-case exponential complexity remains possible.

All arguments are implementation-level mathematical reasoning, not machine-checked formal verification. Heap caps cover tracked allocation payload, not caller buffers, fixed object/stack memory or allocator metadata. Multiplicity scheduling uses up to 32 KiB of stack scratch; symbolic recursive depth is bounded by 64 bits. The 4096 limit is per build/append call, not the cumulative number of weights in a sequence of successful appends. Diagram construction limits allocated nodes to 262144 and charges visits/probes against a finite fuel budget. Hybrid local builds each have their own bounded work budgets; the global heap cap is shared. These are not wall-clock guarantees.

## Evidence

GCC 14.2.0, Clang 17.0.0, AMD EPYC 9V74 host. All final test binaries compiled and passed. Main inherited suite: 5,236,536 evaluations across 24 legacy modes, 91,538 resource answers, zero mismatches; 21,012 direct backend checks. Additional compiler modes exercised in targeted suites. Inherited structural suites and the full extended randomized holdouts passed; 1,800 and 720 evaluations respectively, 96 and 38 resource answers, zero mismatches. The new incremental/canonical/cardinality suite: 108,202 membership/equivalence/structural checks and 7,104 cardinality checks, 5,577 committed appends, 423 rollback checks, 301 snapshot restorations, 2,610 collection attempts. The new hybrid suite: 120,395 checks, 1,403 successful builds, 1,997 resource-limited builds, 400 symbolic groups and 400 hybrid planner selections. Total 6,505,543 counted correctness/structural checks across full suites and holdouts (not unique problem instances), plus 515,167 checks in separate ASan/UBSan runs with portable arithmetic enabled. The original v9 manifest passed verification and the preserved source matches the original exactly. A test assumption about the absence of independent cuts in {3,5} was corrected to {3,3,5}; {3,5} actually has a valid cut. No incorrect solver decisions were observed.

## Benchmarks

All local C++ measurements use GCC -O3 -march=native, fixed seeds and alternating batches (median of nine batches), identical cap within a comparison. The four CSVs and source programs preserve results. Cases chosen to exercise mechanisms, not representative of all inputs.

- `benchmark-results.csv`: 44 inherited one-shot `auto` workloads; v9/v10 geometric mean ratio 0.992707, minimum 0.926786 (GCD negative), maximum 1.04150 (residue minimum bound); all answer statuses and tracked peaks unchanged. The default one-shot algorithm is unchanged; timing differences may reflect noise.
- `symbolic-benchmark-results.csv`: explicit DecisionIndex build plus queries. Bridge30 1.90463x faster, peak 147456 -> 36864 bytes; 32 KiB and 64 KiB caps now succeed where v9 failed. For 64 copies of 1000000007, 6.15263x faster; 512 and 4096 copies now build successfully under the same 64 MiB cap where v9 fails (not speed ratios). Ordinary dense explicit symbolic compilation 3.00988x faster, peak 589824 -> 36864 bytes. Updating and querying each of 30 successive prefixes is 6.92649x faster than rebuilding each prefix, with peak 37656 versus 36864 bytes and identical retained 432 bytes. This is a workload-level rebuild-vs-incremental comparison, not a single-call speedup.
- `hybrid-benchmark-results.csv`: SuperIndex versus SuperIndex, construction plus 256 queries validated by a separate bit-mask/upper-band oracle. 49/53/57/61 weights with separated binary bridge and arbitrary large odd scale: 18.8194x, 268.934x, 664.796x, 1106.47x faster respectively at 64 MiB. On 61 weights, 63251.5 -> 57.165 us; peak 25166312 -> 38104 bytes. At 32 KiB all four v9 builds fail while all v10 builds succeed. The largest measured retained payload reduction is 16777216 -> 1772 bytes (9467.95x) on 53 weights. Hybrid tracked heap includes child object payloads. Resource-failure rows have ratio -1; these are capability improvements, not like-for-like speedup claims.
- `restore-benchmark-results.csv`: v10 verified reconstruction versus trusted restore for locally produced snapshots of 64,512,4096 repeated weights. 4.545x,7.84546x,6.55448x faster respectively. The fast path provides structural validation only, not the same provenance assurance as reconstruction; comparison is valid only when bytes are already trusted. Caller-owned snapshot buffer excluded from heap peaks in both paths.

## Reproduction

`sha256sum -c SHA256SUMS`; `./run.sh` compiles/runs every full test, both full holdouts and all four benchmarks; `./sanitize.sh` compiles the main, symbolic, incremental and hybrid tests under ASan/UBSan and runs quick variants with portable arithmetic. `CXX` and `SAN_CXX` override compilers. Source/test logs and benchmarks included. Timings are local microbenchmarks, not guaranteed performance.

## Outstanding work

General dynamic BDD variable ordering (the carry transducer still relies on LSB-first ordering), general LLL/lattice basis reduction, globally optimized execution-graph search, hardware calibration, machine-checked proof, native Windows qualification, external SOTA comparisons and novelty assessment. The hybrid planner is bounded and heuristic. Incremental extension is append-only, not arbitrary insertion/deletion with witness reconstruction. Trusted restore is not cryptographic authentication. No universal acceleration or worst-case complexity breakthrough is claimed. No repository was modified.
