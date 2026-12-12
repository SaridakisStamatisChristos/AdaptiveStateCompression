# ASC v11.0 — Algebraic Execution Graph Engine

Standalone C++20 continuation of ASC v10.0; no third-party libraries. Local CPU execution. The original v10.0 header was recovered from the research archive, whose complete SHA-256 manifest passed, and matched the separately supplied header byte-for-byte. It is included unchanged. The prior public one-shot and batch APIs remain available; v11 extends the symbolic API rather than replacing the proven baseline pathways.

## New API

```cpp
#include "asc-v11.0.hpp"
#include <vector>
using namespace asc;
int main() {
    std::vector<U> a{3,5,11}, b{2,7,13};
    DecisionIndex x, y, combined;
    if (!x.build(a) || !y.build(b)) return 1;
    if (!combined.compose(x,y,SetOp::minkowski)) return 2;
    // Exact reachability of independent groups, with overflow clipped.
    if (combined.query(18) != Answer::yes) return 3;
    U l=0,r=0;
    if (DecisionIndex::split_sum(x,y,18,l,r)!=Answer::yes) return 4;
    std::vector<U> all=a; all.insert(all.end(),b.begin(),b.end());
    WitnessIndex tree;
    std::vector<std::uint8_t> selected(all.size());
    if (!tree.build(all)) return 5;
    if (tree.witness(18,selected)!=Answer::yes) return 6;
    // selected[i] is 1 exactly when original item i was chosen.
    return 0;
}
```

### Operations and ownership

- `DecisionIndex::compose(a,b,SetOp::unite/intersect/difference/minkowski[,fuel])`: constructs a canonical exact graph over unsigned 64-bit sums. Minkowski addition is **non-wrapping** and discards sums larger than UINT64_MAX. The inputs are immutable and may refer to the same graph (Minkowski of a graph with itself treats its two copies independently). The output must be distinct; alias rejection preserves the output. Other unsuccessful compositions invalidate the destination, returning false; input graphs remain valid. The output's cap includes its own workspace, imported copies and final graph, but excludes external input objects and their original allocations. Fuel is shared across retries for one composition. All set results, including the empty set and sets not containing zero, support query, cardinality, equivalence, append (union with a shifted copy), and canonical snapshots.
- `DecisionIndex::split_sum(a,b,target,left,right[,fuel])`: returns Yes with two members summing to target, No if impossible, Resource if unavailable or search fuel exhausted. Identical output references are invalid. It uses a fixed 1,024-entry negative memo on the stack, no dynamic heap. Output references are cleared on non-Yes results.
- `recover_witness(weights,target,mask,cap[,stats[,fuel]])`: reconstructs original item indices using recursively compiled halves, exact target splitting, and an exact decision-oracle fallback. Output mask belongs to the caller; non-Yes clears it. Fixed `fuel` is an outer recursion/oracle-call budget, not an instruction or wall-clock limit; the bounded graph/split operations have their own fixed fuel. If child proof reconstruction fails after a valid split, Resource is returned rather than a false negative.
- `WitnessIndex(cap)`: owns original weights and a balanced tree of compiled ranges, with at most eight weights per leaf. Internal nodes first attempt symbolic composition, then direct compilation on failure. `build(weights[,fuel_per_node])` returns false and invalidates the index on failure. `query(target)` checks exact membership; `witness(target,mask[,fuel_per_split])` extracts an original-item witness from reusable child functions. Source input is copied, so later caller mutations do not alter the tree. Inputs capped at 4,096 items, matching inherited symbolic build limit. Mask length must match the input length. Query is read-only. Non-Yes clears the output. The global heap cap includes tree storage, copied weights, allocated child objects and child graphs; fixed stack/object metadata and allocator overhead are excluded, as in the original tracked-budget convention.

### Persistence

Snapshots retain the v10 wire layout. Legacy magic `0x31444442435341` remains canonical for graphs containing 0; new magic `0x32444442435341` denotes graphs excluding 0 (including the empty set). Canonical postorder, ordered child levels, unique nodes, graph reachability and tag semantics are checked on trusted restoration. Existing v10 snapshots remain readable. The new tag is not readable by v10. Structure validation is not authentication: use `verify_snapshot(original_weights, bytes)` for ordinary reachability sets of untrusted provenance. Algebraic snapshots without original weights need external provenance or recomputation of the composition; a standalone proof-carrying verification protocol is not implemented.

## Correctness arguments (human reasoning; not machine-checked)

### Set operations

The inherited ROBDD variable order is least-significant bit first. Each node represents a Boolean function of the remaining output bits. The Shannon expansion of intersection or difference is obtained by applying the same operation to corresponding low/high cofactors of its operands. Terminal identities implement the exact Boolean truth table. `intern` merges equal nodes and removes redundant tests, preserving the represented function. The recursion advances to higher variable levels, terminating at Boolean constants. By induction on remaining levels the result equals the specified set operation. Import copies each source in topological order using a mapping to the destination's unique table. It changes no Boolean function. Canonical compaction removes unreachable nodes and renumbers low-before-high.

### Clipped Minkowski addition

Let A and B be sets of unsigned 64-bit values. The target function is C(t)=exists a in A, b in B such that a+b=t with no overflow. At bit j with carry c, choose operand bits x,y in {0,1}; set output bit (x+y+c) mod 2 and next carry floor((x+y+c)/2). Recurse on the matching cofactors of A and B. For each output bit, Boolean union of the two or more matching operand transitions implements existential choice. An absent operand cofactor contributes false. At bit 64, accept exactly if both operands have accepted and final carry is zero. Induction on the remaining bit positions establishes soundness and completeness for every represented target. Since addition of nonnegative numbers never decreases a partial sum, clipping after each independently compiled group does not exclude any globally representable sum. Memo keys for sum recursion encode both node IDs, level and carry in a disjoint namespace from Boolean-union keys. The bounded direct-mapped cache uses exact key comparison; collisions lose performance but cannot create false hits. Fuel or capacity exhaustion fails the composition rather than publishing an incomplete function.

### Target split and witness

For a fixed target, at each bit the second operand bit is uniquely determined by the chosen first operand bit, target bit and incoming carry: y=t_j XOR x XOR c. DFS explores the two possible x choices and the corresponding cofactors, rejecting final overflow. Only fully explored negative subproblems are memoized; exceptions from fuel exhaustion do not publish negative certificates. Successful recursion reconstructs the operand values on return. A tree node's function is exactly the clipped sum of its children's functions, or an exact direct compile of the same original range. Therefore every positive target has a split into two attainable child targets. Induction down the tree yields disjoint original-item witnesses. Leaf enumeration explicitly checks the sum without overflow. For any successful witness, every bit is 0 or 1 and the original item sum equals the target. An exhausted split is Resource, never No.

### Complexity and constraints

With complete memoization there are at most 2*64*|A_nodes|*|B_nodes| distinct carry-transducer subproblems, plus Boolean-union work and intermediate nodes. Actual memo storage is bounded and may evict entries, so this is not a bound on total recursive calls without the fuel limit. Boolean graph sizes can grow exponentially on unstructured instances. Witness tree query follows one or both branches per internal node; leaf work is at most 256 subset candidates with at most eight terms each. Splitting uses bounded recursion (64 levels) and bounded fuel per call. Tree construction may retain more memory than a single decision index; for cold single queries the old one-shot routes may be better. No claim is made of general polynomial-time subset sum, globally optimal transformation synthesis or novelty.

## Executed evidence (this build)

Toolchain: GCC 14.2.0, Clang 17.0.0, Linux, AMD EPYC 9V74. Native tests used `-std=c++20 -O3` (remaining quick inherited tests `-O2`). Sanitizer targeted quick run used `-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -U__SIZEOF_INT128__` to exercise portable arithmetic.

| Suite | Observed result |
|---|---|
| Inherited 24-mode public differential suite | 5,236,536 calls; 91,538 Resource; 0 mismatches |
| Inherited direct backends | 21,012 checks, 0 mismatches |
| Other 3 compiled modes (bdd/compile/super) | 1,800 calls, 599 Resource, 0 mismatches |
| New membership and cardinality | 651,014 counted checks |
| New direct target splits | 182,758 |
| New chained-set splits | 120,000 |
| New persistent tree membership/witness cases | 9,920 |
| New original-item recovery cases | 1,500 |
| New successful algebraic compositions in main randomized loop | 6,000 |
| New successful snapshot restores in main randomized loop | 600 |
| New successful tree builds | 496, 526 successful internal compositions |
| New resource-limited builds/calls in tracked targeted loop | 4 |
| New quick sanitizer checks (sum of five counted categories) | 81,175; no ASan/UBSan diagnostics |

New full counted check categories (membership/cardinality, splits, chained splits, tree cases, recovery) sum to 965,192. This does not double-count builds or snapshot statistics. Resource cases are not claimed as correct yes/no decisions. Four tree builds did not fit the tested cap. Full inherited radix, affine, decomposition, planner and v6 structural suites passed. A combined run timed out during the later structural suites; v7, coordinate index, v8, v9, v10 and hybrid suites were rerun in quick mode and passed. Both shortened holdouts passed (180 + 72 evaluations). Full extended holdouts, full later structural suites and complete inherited sanitizer reruns were not executed to completion in this campaign. The earlier v10 evidence is historical and not transferred as new evidence.

Independent reference models are explicit clipped set enumeration for new symbolic operations, original-index sums for witnesses, and inherited DP/MITM reference solvers. Dedicated boundaries include empty results, full 2^64 domain, arbitrary nonzero-only graphs, source/destination alias rejection, zero fuel, zero heap, corrupted or forged snapshots (inherited), chained composition, overflow, rebuild invalidation, resource failure and mask cleanup. No incorrect answer observed. Independent human/agent review and formal machine verification remain outstanding.

## Performance evidence

`algebra-benchmark-results.csv`: GCC 14.2 `-O3 -march=native`, deterministic seed 110421, 7 alternating batches, median times. Composition batches use 20 repetitions; witness batches 3. Warm-ups outside timed regions. All query answers or recovered witnesses are checked before timing; the timed paths also enforce successful build/answer. Composition compares v10 DecisionIndex rebuilding the combined raw weights with v11 composing two retained exact graphs, then 256 queries. Cold variant includes both operand builds. The destination cap is 64 MiB; cold measured aggregate peak is included in CSV and fits the same cap. Reuse row peak is destination-only; source retention is external. `new_retained_heap` in composition rows refers to destination only. Witness baseline is a self-reduction adapter using the actual v10 decision API; v10 does not expose a native witness API. Each witness batch recovers 64 positive targets. Cold includes construction of the v11 tree; query-only excludes it. Baseline witness memory is not measured (NA).

| workload | reuse speedup | cold speedup |
|---|---:|---:|
| Composition: 2,000 repeated weights | 8.22x | 0.66x |
| Composition: 31-weight bridge | 2.85x | 0.78x |
| Composition: 192 dense weights | 3.77x | 0.84x |
| Witness: 64 dense weights | 4.02x | 1.02x |
| Witness: 26-weight bridge | 2.45x | 2.02x |
| Witness: 128 repeated weights | 6.10x | 4.12x |

`inherited-benchmark-results.csv`: 44 original workloads, 9 alternating batches, capped repetitions at 10 for this exploratory rerun. All answer and tracked peak fields match v10. Geometric mean speed ratio 1.000289x; worst 0.892905x on uniform. Short timing batches and host noise limit interpretation; no broad superiority claim. Composition cold regressions are deliberately retained: use only when already-compiled operands or repeated work justify the cost. The witness tree uses retained heap (about 12–54 KB on the measured workloads).

## Reproduction

`./run.sh` reproduces the executed test scope; `./run.sh full` attempts all inherited full suites and full holdouts. `./sanitize.sh` reproduces the new targeted quick sanitizer run. `./bench.sh` reruns both benchmark sets. `sha256sum -c SHA256SUMS` verifies this package. The v10 input is unchanged (SHA-256 `6fc5030d561e826c15a4889bf8a24b3ca9f8830bcfa0b5b5f763af0117fe5304`).

## Remaining work / decisions

Fixed LSB-first variable ordering retained; dynamic reordering and global graph cost optimization deferred. Internal tree compilation chooses composition then direct fallback; it is not a globally optimal planner. Cross-problem graph sharing is explicit through user-owned DecisionIndex operands; automatic persistent global cache/deduplication and proof-carrying algebraic snapshots remain unimplemented. No automatic one-shot routing changes were made. No repository was modified. Windows/MSVC, independent external SOTA baselines, novelty research and formal machine verification remain pending. The local evidence supports empirical correctness and measured reuse improvements, not production/SOTA certification.
