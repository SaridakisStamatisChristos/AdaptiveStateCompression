# ASC v12.0 — Persistent Mathematical Knowledge Engine

Research release, C++20, header-only, no external dependencies. The inherited v11.0 implementation is preserved in `asc-v11.0.hpp`; `asc-v12.0.hpp` adds a new opt-in `KnowledgeStore` plus a friend declaration and version label. The existing one-shot and compiled APIs are otherwise unchanged. The v11.0 source and archived header were verified against the supplied manifest (see `baseline-verification.txt`).

## Contract

Exact subset-sum reachability and Boolean set algebra over nonnegative uint64 values. Sums outside the representable domain are rejected rather than wrapped. An invalid handle means the requested computation was not completed; query on an invalid handle returns `Answer::resource`, never `Answer::no`. Handles are immutable identities inside a single live store, not portable IDs. Store and handles are single-threaded; handles must not outlive their store. A failed operation does not mutate prior published functions. Heap accounting includes owned arrays and transient compilation, excluding stack, allocator metadata, caller-owned inputs/outputs and graphs. Exported DecisionIndex allocations use that destination's separate cap.

## Usage

```cpp
#include "asc-v12.0.hpp"
#include <vector>
using namespace asc;
int main() {
    KnowledgeStore store(64ULL << 20);
    std::vector<U> a{1, 1, 2}, b{1, 1, 1, 1}, c{5, 7};
    auto x = store.compile(a), y = store.compile(b), z = store.compile(c);
    if (!store.contains(x) || !store.contains(y) || !store.contains(z)) return 1;
    if (store.equivalent(x,y) != Answer::yes) return 2;
    auto sum = store.compose(x,z,SetOp::minkowski);
    if (!store.contains(sum)) return 3;
    auto answer = store.query(sum, 12);
    DecisionIndex exported;
    if (!store.export_graph(sum,exported)) return 4;
    std::vector<std::byte> bytes(exported.snapshot_size());
    if (!exported.write(bytes)) return 5;
    // Persist bytes using caller-controlled file or database storage.
    KnowledgeStore another;
    auto restored = another.restore_trusted(bytes); // externally trusted provenance ONLY
    return another.query(restored,12) == answer ? 0 : 6;
}
```

For a snapshot claimed to represent an original weight multiset, use `restore_verified(weights, bytes)` instead. It reconstructs the mathematical function, compares canonical graph structure exactly, imports it, and registers the validated weight key for subsequent reuse. It is not a cheap provenance check. For algebraic snapshots without original weights, externally trusted provenance is required; structural validity is not authentication. Canonical snapshot bytes are the portable content identity; in-process root IDs are not portable. The API does not provide disk I/O, a cryptographic content hash or an authenticated archive.

`compose_many(std::span<const Handle>, SetOp, fuel_per_merge)` accepts 1–64 operands for union, intersection and clipped Minkowski addition. Difference is rejected because reordering changes semantics. Successful intermediate merges remain valid if a later merge fails. `compile` accepts up to 4096 original weights; zero weights are omitted from canonical multiset keys. It first checks exact multiset cache, next tries a bounded near-submultiset extension, otherwise invokes v11's symbolic compiler and imports its canonical result. Reuse never changes the multiset semantics. Explicit `compose` may use algebraic operands that are not original subset-sum sets.

## Mechanisms and correctness arguments

1. **Shared canonical pool:** terminals 0/1 and ordered binary nodes `(level,lo,hi)`. Equal children are eliminated; exact node triples are interned by open addressing. Each nonterminal edge points to an earlier node at a strictly higher bit level. Induction on remaining levels establishes that two functions are equal iff their canonical roots match inside the pool. Hash collisions only affect work; triple equality is checked.
2. **Exact multiset memoization:** sorting and removing zeros preserves reachable sets. Stored keys include all remaining weights and multiplicities; hash and length are only filters, and all elements are compared. A cache entry is committed only after a successful compilation or verified import. Thus identical normalized inputs can reuse a previously established root without recompilation. Different multisets may converge to the same semantic root after compilation.
3. **Cross-instance extension:** select a cached proper submultiset with at most eight missing weights (bounded scan of 256 key slots, only for input length >=16). Two-pointer matching verifies every cached multiplicity. For the residual multiset M, iterate R <- R union (R+x), with clipped arithmetic. Induction on M establishes exact reachability. If fuel or pool space runs out, discard the uncommitted nodes and try the inherited compiler. Candidate profitability is heuristic, never a truth condition.
4. **Shared-pool algebra:** Boolean apply recursively combines corresponding cofactors. Minkowski addition enumerates the four bit pairs at each level, propagates carry, unions compatible successors and rejects final carry. Induction on remaining bits establishes the represented sum relation. Memo keys encode exact operand IDs and relevant level/carry; operation-cache keys include operand IDs and operation type. Commutative operations normalize operand order, difference does not. Operation-cache collisions replace a record and cannot generate false hits.
5. **Transaction and reclamation:** a transaction appends nodes after a fixed old prefix. A failed transaction deletes inserted hash slots in reverse order, restoring the pretransaction probe chains. No older node can reference newer IDs. At successful commit, mark only new nodes reachable from the result, remove their temporary hash entries and reinsert reachable new nodes in ascending topological order with remapped children. The old prefix and published IDs remain fixed. Remapping is injective on retained new nodes; uniqueness and semantics are preserved. Memo epochs are invalidated across reclamation. This is transient-node reclamation, not eviction of committed knowledge.
6. **Persistence:** export marks one root's reachable nodes and copies in canonical low-before-high postorder; independent import uses exact triples. Structural restore checks ordered edges, reduction, canonical postorder, uniqueness and format. Verified restore additionally reconstructs semantics from original weights. External snapshot tampering is not authenticated by this format.
7. **Greedy algebraic planner:** for commutative/associative operations, prioritize cached merges and otherwise choose minimum estimated node-count product (Minkowski) or sum (Boolean). Reordering preserves union/intersection; clipped addition on nonnegative integers is associative because an intermediate sum outside uint64 cannot become representable after further nonnegative addition. The heuristic is bounded, not optimal. The planner uses per-merge fuel, not a single global fuel budget.

## Complexity and resource limits

Membership visits at most 64 bit levels, semantic equality inside one live store is O(1). A normalized weight cache lookup takes O(n log n) for sorting plus bounded probing and exact comparison; near-submultiset detection costs up to O(256 n) after sorting. Boolean operations may require O(Na Nb) memoized subproblems under adequate caching; clipped addition includes level and carry. Direct-mapped memo collisions can cause repeated work, so fuel limits are enforced. No polynomial worst-case guarantee is claimed; symbolic graphs may grow exponentially in input complexity. Pool capacity is fixed (2..262144 nodes including terminals), no automatic eviction of committed roots. Pool tables, cache keys and memo arrays are bounded. The compact profile uses 512 nodes, 1024 key weights, 64 key records, 512 memo slots, 64 operation-cache slots. It reserves 34,048 bytes on the measured x86_64 ABI; default profile reserves 673,792 bytes. Constructor chooses compact profile for cap <1 MiB; initialization/build may still fail if budget is insufficient. Configuration is customizable. Cold compilation uses additional heap in the same store cap. Snapshot export allocates a mapping sized to the pool's currently occupied nodes within the destination cap.

## Executed qualification (this release)

- GCC 14.2.0, `-std=c++20 -O3`: new full test 1,218,739 counted checks, 2,395 successful randomized direct compositions, 344 snapshot restorations, 242 rollback checks, 5 resource-limited randomized requests, 2,000 successful family extensions, 1,200 successful planned compositions, no observed incorrect decisions. In the first randomized section: 3,293 weight/operation cache hits, 478,762 intern hits and 69,656 transient nodes reclaimed. Metrics do not include later family tests.
- Clang 17 `-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`: new quick test 134,951 checks; same count on portable build with `-U__SIZEOF_INT128__`; no sanitizer diagnostics. These are separate runs of the same quick suite, not independent samples.
- Inherited full main suite: 5,236,536 public-mode evaluations, 21,012 direct backend checks, 91,538 resource answers, zero mismatches.
- Inherited full v11 algebra/witness suite: 651,014 membership/cardinality checks, 182,758 splits, 120,000 chain splits, 9,920 tree checks, 1,500 witnesses; four resource-limited tree builds, zero mismatches.
- Inherited compiled-mode test: 1,800 checks, 599 resource answers, zero mismatches.
- All 44 inherited one-shot benchmark cases returned identical decisions and tracked heap peaks. Geometric mean speed ratio 1.0042x, worst 0.914844x. Benchmark repetitions shortened to <=10 per batch (inherited timing harness). No universal speed claim.
- The entire older structural/holdout matrix was not rerun this release. Native Windows and external independent review remain outstanding. No machine-checked proof or novelty claim.

## Benchmarks

`knowledge-benchmark.cpp` uses independent dense DP for per-target validation before timing, deterministic seeds, GCC 14.2 `-O3 -march=native`, AMD EPYC 9V74 x86_64, nine alternating batches, median elapsed wall time. One-shot comparison uses v11 DecisionIndex directly, not the general auto solver. Cold initialization is included for dataset workloads. Baseline graphs are built separately and released; `v11_sum_retained_bytes` is the sum of their measured retained sizes (what they would occupy if all were retained, excluding object metadata), not actual simultaneous peak. `v12_retained_total_bytes` is actual reserved pool allocation. Composition cases exclude operand compilation on both sides; old memory columns describe the result graph only, new columns include entire pool. Manual retained-result comparator is included to avoid conflating automatic caching with improved query execution. Full measured CSV is authoritative.

| Workload | v11 us | v12 us | Ratio |
|---|---:|---:|---:|
| Cold single | 100.363 | 147.645 | 0.680x |
| 64 permuted multisets, default | 6432.579 | 473.581 | 13.583x |
| 65 related datasets, default | 6854.962 | 656.830 | 10.436x |
| 64 unrelated dense datasets | 8338.332 | 8684.629 | 0.960x |
| 64 permuted multisets, compact | 6344.915 | 419.890 | 15.111x |
| 65 related datasets, compact | 6709.911 | 574.585 | 11.678x |
| 128 warm cached compositions vs recompiling | 56217.801 | 62.025 | 906.373x |
| 128 warm cached compositions vs manually retained v11 result | 60.222 | 60.722 | 0.992x |
| First composition, precompiled operands | 548.145 | 274.708 | 1.995x |

For the 65 related datasets, the sum of individual v11 node counts is 4091 versus 129 shared nodes, a 31.7x structural reduction. Compact store reserves 34,048 bytes versus the sum of individual retained graph allocations 50,652 bytes, but one-shot v11 keeps just one graph at a time; it uses less peak memory than the compact store (36,864 vs 70,912 bytes on these cases). Default store reserves substantially more. For unrelated cold instances there is little performance advantage, and a single cold compile is slower. Use the existing v11 one-shot route if repeated computation is not expected.

## Reproduction

Run `./run.sh` for full targeted and inherited main/algebra/compiled-mode tests, `./sanitize.sh` for both sanitizer configurations, `./bench.sh` for the two benchmark CSVs. Outputs included in archive are the executed results. `sha256sum -c SHA256SUMS` verifies all packaged files. Logs are local exploratory measurements, not CI results.

## Open research

Dynamic variable ordering, full pool checkpoint including all cache keys, cryptographic content addresses and authenticated provenance, root retirement and eviction, concurrent sharing, globally optimal execution graph selection and broader hardware calibration remain unimplemented. Current persistence operates on individual canonical graphs, not a complete cache database. No source repository was modified. Exact algorithms still face worst-case exponential growth.
