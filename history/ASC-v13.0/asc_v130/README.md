# ASC v13.0 — Self-Optimizing Mathematical Knowledge System

Research release, C++20, header-only core, standard-library dependencies only. The optional filesystem object store uses Python 3.10+ and its standard library. v12.0 is preserved byte-for-byte; the existing `decide`, `DecisionIndex`, `WitnessIndex`, `KnowledgeStore`, and other APIs are unchanged apart from version text and internal friend declarations. New mechanisms are opt-in. The qualification is empirical, not a formal verification or state-of-the-art claim.

## 1. Scope and changes

- `ManagedKnowledgeStore`: synchronized bounded symbolic store with explicit leases, generation-checked stale-handle rejection, pressure-triggered reclamation of committed nodes, preservation of a bounded subset of live cache associations, and stable remapping of published roots.
- Portable, canonical multiroot checkpoints: shared nodes are serialized once, with SHA-256 integrity/content identity and atomic restore into a live destination store.
- `OrderedDecisionIndex`: query-only BDD variable-order optimization through exact adjacent-active-variable Shannon transformations, bounded greedy selection, and transactional candidate acceptance. Fixed LSB-first symbolic arithmetic remains unchanged.
- `checkpoint_store.py`: optional filesystem content-addressed object storage with exclusive publication, integrity verification, and deduplication by digest. The directory must be trusted and on a filesystem supporting hard links.
- Concurrent immutable managed queries; exclusive locks serialize mutations. This is not a parallel symbolic construction engine.
- Inherited exact multiset/submultiset reuse and algebraic composition planning are retained; the new collection mechanism preserves still-live cache associations where possible.

## 2. Interfaces

```cpp
#include "asc-v13.0.hpp"
#include <vector>
using namespace asc;
int main() {
    ManagedKnowledgeStore s(4ULL << 20, KnowledgeStore::compact_config());
    std::vector<U> a{1,2,4,8}, b{3,5,11};
    auto x = s.compile(a), y = s.compile(b);
    if (!s.contains(x) || !s.contains(y)) return 1;
    auto z = s.compose(x,y,SetOp::minkowski);
    if (!s.contains(z)) return 2;
    if (s.query(z,20) != Answer::yes) return 3;
    s.release(y); // y and all its copies become invalid; x and z remain live
    s.collect();
    return s.query(z,20)==Answer::yes ? 0 : 4;
}
```

A successful operation publishes a new lease (even if its root equals an existing root). Up to 256 simultaneous leases. Copies of the same handle refer to the same lease; releasing either invalidates both. Store lifetime must exceed handle lifetime; handles are not transferable across stores. An invalid/stale/foreign handle cannot be used to query a different root. Explicit release is required; there is no automatic RAII release on destruction of a handle. A failed operation may trigger one collection and one retry when nonzero fuel was supplied. The supplied fuel is per attempt, not a total including collection. In a low-memory configuration, a request may still return Resource even after collection. Fixed storage for handles, synchronization, stack workspaces, caller buffers and exported destination graphs is excluded from the underlying tracked heap budget, as documented in the header.

### Shared persistence

```cpp
std::array<ManagedKnowledgeStore::Handle,2> roots{x,z};
std::vector<std::byte> bytes(s.checkpoint_size(roots));
if (!s.write_checkpoint(roots,bytes)) return 5;
ManagedKnowledgeStore destination(4ULL<<20);
std::array<ManagedKnowledgeStore::Handle,2> restored{};
if (!destination.restore_checkpoint_trusted(bytes,restored)) return 6;
```

The caller chooses and orders the roots. To save all desired mathematical knowledge, include all desired roots. This is not a dump of ephemeral operation caches, lease generations, or original weight-key associations. Restore creates new leases. A failed restore leaves existing roots and output handles unchanged. `restore_verified(weights, individual_snapshot)` retains the v12 semantic verification path for original weight provenance. Checkpoint restore is **trusted**: a checksum or graph validation does not prove that a graph represents specified original weights, nor authenticate a writer. Do not use a digest from an untrusted source as a signature.

Optional persistence CLI:

```sh
c++ -std=c++20 -O2 -pthread checkpoint-demo.cpp -o checkpoint-demo
./checkpoint-demo write initial.ascchk
ID=$(python3 checkpoint_store.py put ./objects initial.ascchk)
python3 checkpoint_store.py verify ./objects "$ID"
python3 checkpoint_store.py get ./objects "$ID" restored.ascchk
./checkpoint-demo read restored.ascchk
```

The object key is lowercase SHA-256 of the checkpoint payload excluding the 32-byte digest trailer. The stored file includes the trailer. The CLI bounds input size, verifies header/length/digest, refuses corrupt/conflicting existing objects and refuses overwriting an output file. Exclusive same-directory hard-link publication prevents readers seeing incomplete newly published objects. File contents are flushed; POSIX directory fsync is attempted. This is not a database with catalog transactions, hostile-directory security, signed provenance, remote replication or crash-consistency guarantees across filesystems. It validates integrity, not graph semantics; the C++ restore performs structural checks separately.

### Query-only variable order

```cpp
DecisionIndex fixed(4ULL<<20);
if (!fixed.build(a)) return 1;
OrderedDecisionIndex ordered(4ULL<<20);
std::vector<U> profile{3,4,7,9,15,20};
if (!ordered.build(fixed,profile,128)) return 2;
Answer q = ordered.query(7);
```

`build` copies a canonical compiled source; its source's storage is external to the new index cap. The default max_trials=0 just copies. `optimize(profile, max_trials)` caps trials at 4096; each candidate is accepted only if it reduces reachable nonterminal nodes, or ties that number and reduces total profile bit tests (up to 4096 queries). `reorder_pair(a,b,profile,false)` explicitly permits nonprofitable swaps for experiments; a,b are order positions separated only by globally absent variables. Resource exhaustion or rejection preserves the preceding exact graph. Arithmetic composition, canonical persistence and `KnowledgeStore` interning still use LSB-first diagrams; reordered indexes are query-only. Separate source and reordered index budgets do not represent a combined cap.

## 3. Correctness arguments

### Lease-root tracing and compaction

Each interned node references older IDs and tests a strictly earlier order position than its children. Start with terminal IDs 0/1 fixed. Mark every node reachable from a live lease. In increasing old-ID order, every live node's children already have new IDs. Rebuild the node with the same tested variable and mapped child IDs. Induction on the topological order proves the Boolean function is unchanged at every mapped live node. Mapping is injective over retained nodes, so unique-node equality is preserved. Update all live lease roots before releasing the exclusive lock. Cache keys and operations are retained only if their required root IDs survive and are mapped consistently; all other associations are discarded. Weight keys are compacted in increasing old offset order, then rehashed. Up to 256 surviving weight and 256 operation associations are retained in a collection. Losing a cache entry cannot change the mathematical answer. Every published lease has a monotonic nonzero generation; a reused slot receives a fresh generation, so release/slot reuse cannot make a stale handle refer to a new root. Generation exhaustion rejects new leases rather than wrapping. A full store can reclaim nodes only when they are not reachable from any live lease.

### Checkpoint encoding

For an explicitly ordered list of root functions, traverse low child then high child, emitting nodes in postorder. Canonical reduced ordered BDD uniqueness makes this sequence independent of previous node allocation order. Shared subfunctions appear once. Terminals 0/1 are implicit. The little-endian format is: 8-byte magic `0x31504b43435341`, 8-byte node count including terminals, 8-byte root count, 12 bytes per nonterminal (`level,low,high`, each uint32), 4 bytes per root, SHA-256 trailer of 32 bytes. Restore validates bounded counts, size, hash, node references, strict variable ordering, reduction, reachability, postorder and duplicate triples. It interns into a transaction starting at the previous pool boundary. On failure it reverses newly inserted nodes and publishes no leases. Successful restore publishes roots only after validating every node. The same semantics can be restored across processes; the digest is not a mathematical provenance proof or digital signature.

### Adjacent-active-variable exchange

Let F(a,b) have Shannon cofactors F_ij = F(a=i,b=j) for two consecutive active order positions. The original decomposition is `ITE(a, ITE(b,F11,F10), ITE(b,F01,F00))`. Swapping their order yields `ITE(b, ITE(a,F11,F01), ITE(a,F10,F00))`. Both evaluate to F_ij for every pair i,j, including when a cofactor does not depend on either variable. Other nodes retain their relative order; when one active variable is absent from a subfunction, the same identity applies with identical cofactors. Topological reconstruction and exact triple interning preserve truth by induction; reachable-node compaction preserves it again. A candidate is only published after construction, resource checks and optional profitability selection. This is local order search, not a globally optimal BDD ordering algorithm. Worst-case graph size remains exponential.

## 4. Executed empirical qualification

GCC 14.2 and Clang 17; x86-64 Linux, AMD EPYC 9V74. All observed checks below passed without incorrect decisions. Inconclusive Resource is not counted as a negative decision.

| Test suite | Observed count/result |
|---|---:|
| v13 targeted full suite | 1,276,371 counted checks |
| v13 targeted build successes in churn loops | 5,400 |
| v13 explicit/automatic collections | 667 |
| v13 reclaimed nonterminal nodes (cumulative) | 231,059 |
| v13 forced pressure retries | 7 |
| v13 successful multiroot restores | 240 |
| v13 malformed checkpoint rejections | 1,440 |
| v13 variable-order checks | 84,906 |
| v13 variable-order trials / accepted swaps | 9,856 / 3,124 (includes forced swaps) |
| v13 concurrent reader checks (within full suite) | 100,000 |
| v13 ASan+UBSan quick | 157,012 checks |
| v13 portable ASan+UBSan quick (`-U__SIZEOF_INT128__`) | 157,012 checks |
| v13 ThreadSanitizer quick (GCC) | 157,012 checks |
| Cross-process C++ restore via Python store | 120 membership checks; one Python integration test passed |
| v12 inherited targeted | 1,218,739 checks; 5 resource-limited requests |
| v11 inherited algebra/witness | 965,192 counted checks; 4 resource-limited builds |
| inherited public-mode evaluations | 5,236,536; 91,538 resource-limited |
| inherited direct backend | 21,012 |
| inherited compiler-mode evaluations | 1,800; 599 resource-limited |

New randomized tests include original-value set-enumeration oracle, all 65,536 possible targets of an 8-pair correlated-bit problem, adversarial checksum/structure corruption, rollback under zero fuel, overflow and terminal cases, canonical snapshots across different construction order, lease-table saturation, foreign handles, stale handles, cache remapping and concurrent readers during compilation/reclamation. Test counts are checks, not independent problem instances. Sanitizer runs repeat a shortened subset and should not be added as independent cases. All test logs are included. Older structural suites and extended holdouts beyond the listed inherited tests were not rerun this release.

## 5. Benchmarks and limitations

`managed-benchmark-results.csv` uses GCC 14.2 `-std=c++20 -O3 -march=native -pthread`, seed 1302026, 7 alternating batches with median reported. Both versions use matching configurations for comparable workloads. Timing is local/exploratory. The non-evicting baseline row is a single incomplete run, intentionally has no speedup ratio. The stream verifies all positive sums, one negative per job, and an independently known pinned-root answer. Checkpoint timed writes include caller-buffer allocation; restore includes initialization and membership checks. Snapshot byte counts are persisted bytes, not heap usage; checkpoint format also uses smaller records. Source graph construction is excluded from write timing. The ordered-query benchmark uses a separate 256-query profile and 100,000 held-out queries per workload (10% generated positives), independently verified by the equality of the two bit halves. The cold-build benchmark includes fixed-order compilation plus copy/reorder, with separately capped source and destination; retained bytes refer to the final query graph alone. Peak temporary memory is higher.

| Workload | v12 | v13 | Outcome |
|---|---:|---:|---|
| 2,000-job stream, no eviction | 17 complete | 2,000 complete | capability difference; not speedup |
| 2,000-job stream, manual baseline reset | 17.790 ms | 17.620 ms | 1.010x; 118 resets vs 118 collections |
| 64-root checkpoint write | 65.169 us | 21.803 us | 2.989x |
| 64-root checkpoint restore | 172.551 us | 71.128 us | 2.426x |
| 64-root snapshot storage | 116,784 B | 4,788 B | 24.391x smaller; 4,802 vs 373 nodes |
| 10-pair, 100,000 queries | 7.314 ms | 3.748 ms | 1.952x |
| 10-pair query-only retained graph | 37,380 B / 3,113 nodes | 912 B / 74 nodes | 40.99x heap; 42.07x nodes |
| 10-pair cold build | 0.377 ms | 5.888 ms | 15.60x slower |
| 8-pair, 100,000 queries | 6.258 ms | 3.915 ms | 1.598x |
| 8-pair cold build | 0.094 ms | 2.808 ms | 29.80x slower |

Estimated reorder break-even is ~116k queries for the 8-pair workload and ~155k for the 10-pair workload, based on the measured cold build and average held-out per-query savings. This is workload-specific, not a universal routing rule. The stream uses a fixed 512-node pool and 4 MiB cap; both paths peak at 60,704 tracked heap bytes; collection reuses reserved capacity rather than shrinking heap allocation. Manual baseline recovery recompiles the one pinned function. For many costly live roots, retaining them without rebuilding could be more valuable, but that is not measured here.

The 44 inherited one-shot benchmarks use the inherited seeded generator, 9 alternating batches, capped reps as in v12 qualification. All answers and tracked peak-heap measurements match v12. The geometric mean speed ratio is 0.9988x, worst individual 0.9457x. No one-shot improvement is claimed.

## 6. Reproduction

```sh
sha256sum -c SHA256SUMS
./run.sh
./sanitize.sh
./bench.sh
```

The source ZIP excludes executables. `run.sh` compiles and runs the full suites and the cross-process Python integration. `sanitize.sh` runs both quick ASan/UBSan configurations and a GCC ThreadSanitizer run. `bench.sh` prints the two benchmark CSVs to standard output with headings; use `bench.sh managed` or `bench.sh inherited` for a single CSV. Native Windows/MSVC, other CPU architectures, long-running production concurrency, crash/fault-injection filesystem qualification, formal verification, novelty assessment and external SOTA comparisons remain outstanding. There is no global variable-order optimization, parallel graph mutation, disk-backed whole-cache catalog or automatically authenticated provenance. The v12 greedy composition planner remains a heuristic. No repository was modified.
