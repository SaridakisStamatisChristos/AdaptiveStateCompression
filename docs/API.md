# API and migration contract

## Stable surface for RC2

Existing v14 ordinary call patterns remain source compatible; recompile all header-only consumers. Added overloads can require explicit function-pointer types and added aggregate fields can affect structured bindings. The supported surface is the `asc` namespace entry points and compiled classes below; the rest of the historical namespace remains visible for research and regression compatibility, not a newly promised stable API. See `declaration-inventory.csv` and actual public sections for exact overloads. Use `<asc/core.hpp>` for decision APIs without explicit thread headers, `<asc/symbolic.hpp>` for witnesses and variable ordering, `<asc/stores.hpp>` for persistent/concurrent stores and adaptive algebra, or `<asc/asc.hpp>` for everything. The internal `detail/` headers remain implementation fragments.

| Surface | Responsibility |
|---|---|
| `U`, `Input`, `Mode`, `Answer`, `Stats` | uint64 input, spans, named backend selection, results, profiling |
| `decide`, `evaluate`, `decide_coordinates`, `decide_batch` | decision, explicit scales, profiled/batch execution |
| `CoordinateIndex`, `FactorIndex`, `CompiledIndex`, `HybridIndex`, `SuperIndex` | compiled representations and strategy selection |
| `DecisionIndex`, `OrderedDecisionIndex` | canonical fixed-order symbolic functions and optional query-only reordered graphs |
| `recover_witness`, `WitnessIndex`, `WitnessStats` | original-item witnesses |
| `KnowledgeStore`, `ManagedKnowledgeStore` | shared graph ownership, caching, composition, managed leases and checkpoints |
| `AdaptiveSet`, `Run`, `SetOp` | exact representation conversion, set algebra, batch operations |
| `FactorCertificate`, `checkpoint_sha256` | structural certificates and content digest |

`Answer::yes` means an exact reachable sum; `no` means exact infeasibility; `resource` means no definitive answer within the attempted backend limits, not false; `invalid` means an invalid request where the interface distinguishes that case. Boolean build APIs return false for unsupported/resource/invalid failures, not proof of an empty mathematical set. `AdaptiveSet::Kind::empty` is a valid empty set; `unavailable` is not. Target zero is reachable for every subset-sum input, including empty input. Values are nonnegative; mathematical sums beyond uint64 are discarded, not wrapped. Input spans and output buffers remain caller-owned; obey their lengths, non-overlap requirements and lifetime. Symbolic compilation defaults to 4096 elements and 262144 total nodes, configurable through `SymbolicLimits`; independent non-symbolic planners may retain their own feasibility limits. Fuel is a local bounded-work counter, not a guaranteed wall-clock deadline or global accounting of every step; retry/fallback can spend multiple local budgets.

### Modes

`auto` is the unchanged default; the 29 accepted mode strings (including compatibility aliases) are `bdd`, `super`, `compile`, `dag`, `ntt`, `quarter`, `mitm`, `blocks`, `grow`, `trained`, `noshift`, `auto`, `threshold`, `dense`, `runs`, `sparse`, `local`, `direct`, `static`, `basic`, `nooffset`, `noband`, `full`, `credit`, `free`, `nomargin`, `predict`, `adaptive`, `schedule`. `predict` is an explicit compatibility alias for `adaptive`, not a separate predictor. `schedule` uses a deterministic midpoint switch by default. `trained` retains the historical, named 1389 target-per-item heuristic, not a learned model. Explicit research modes may exhaust resources earlier or bypass optimization; they must never return a wrong exact result. NTT remains opt-in. Unsupported names return invalid.

### Configurable limits and diagnostics

`SolverLimits::work_limit` defaults to 4,000,000. It controls the formerly hard-coded planning word-update gates, quarter-list work limit and compiled factor fuel. Pass a `SolverLimits` to the new `evaluate`, `decide` or `decide_coordinates` overload; `CoordinateIndex(cap, work_limit)`, `CompiledIndex(cap, work_limit)` and `SuperIndex(cap, limits)` accept equivalent controls. This setting does not replace the heap cap, all local fuel counters, or every algorithm-specific feasibility constraint.

For `evaluate`, `Stats::limit_reason` is cleared on definitive or invalid answers; a resource result reports the last identified cause (`memory`, `fuel`, `item_limit`, `work_limit`, `node_limit`) or `unspecified` when no single cause is established. `decide_coordinates` and selected index builders also expose reasons. This is diagnostic information, not a proof that increasing a specific limit will succeed. Some specialized bool/handle-returning operations retain their original failure contracts.

`SymbolicLimits {max_items, max_nodes}` is accepted by `DecisionIndex`, `WitnessIndex`, `AdaptiveSet`, `HybridIndex`, and via `KnowledgeStore::Config::symbolic`; `recover_witness` has a trailing-limit overload. `OrderedDecisionIndex` accepts a node limit. The current memo encoding supports at most 524288 total nodes including both terminals; larger DecisionIndex requests are clamped. A fixed KnowledgeStore pool is configured independently with `Config::nodes`, and must also fit its byte cap. `decide_batch` never throws on size mismatch: `BatchStats::status` is `invalid` and available output slots are marked invalid. For a valid batch the status is `resource` if any target is unresolved, otherwise `yes`; consult each output for reachability.

### Lifecycle and resource boundaries

- `DecisionIndex::build` invalidates the previous graph on failed rebuild; `append` instead provides transactional preservation on failure. Distinct algebra destinations are required where aliasing is rejected. Check each boolean return before querying. Do not retain internal node IDs.
- `KnowledgeStore` handles are bound to their originating store and its lifetime. `ManagedKnowledgeStore` additionally checks generation and lease ownership. Explicit `release` invalidates all copies of that handle. Collection protects live leases and may discard unleased cache entries. Keep the owner alive through queries; no use after destruction. Maximum 256 managed leases. Query locking permits concurrent readers; mutations are exclusive. Ordinary mutable indexes do not promise concurrent mutation safety. Never mutate operands during a parallel query/composition.
- `AdaptiveSet::from_ranges` accepts ranges of integer coordinates on the origin-zero grid, not arbitrary-offset lattices: positive stride, valid endpoints, products representable as uint64; require sorted, disjoint, nonadjacent maximal runs; noncanonical input is rejected. `query_batch` writes caller output. `compose_batch` checks unique destinations and no destination/operand alias across jobs, and aggregate destination-cap limits before mutation. On rejected preflight no jobs run; inspect each success flag for accepted batches. Individual failures need not undo other independent jobs. Caller storage, immutable input/source graphs and threads/runtime stacks are excluded from destination heap cap.
- Witness buffers must match the input length. A successful mask selects original item positions, not compressed multiplicities. For valid-sized buffers the recovery APIs clear non-success masks; invalid-size requests must not be interpreted as witnesses. Check `Answer::yes` before use.
- Cardinality uses `(value, full)` so 2^64 is representable as `full=true`; do not interpret zero value alone as empty. Failure means unavailable count.
- Tracked heap measures charged array payload only; not allocator overhead, RSS, fixed objects, stack, thread stacks, caller buffers or borrowed sources. Composition reports destination-owned memory unless explicitly aggregated. A retry or fallback is bounded individually, not an elapsed-time SLA. See benchmark memory tables for process RSS and retained source costs.
- Snapshots and checkpoints distinguish trusted structural restoration from verified reconstruction using the actual original weights. SHA-256 is content identity/corruption detection, not a signature, provenance proof or authorization. Validate semantic associations before inserting into a weight cache. No automatic trust in an externally supplied digest. Filesystem helper is optional Python; it is not an authenticated database.

## Migration

Replace old header with `asc.hpp` or use compatibility include `asc-v14.0.hpp` in this distribution. Existing namespace, mode names and signatures are retained. The modular install exposes the opt-in headers listed above and `<asc/asc.hpp>`. CMake requires C++20 and Threads. Example: `examples/basic.cpp`. No automatic migration of trusted checkpoint provenance is performed. Persist original weights alongside verified associations if future verification is needed.

## v15.0 additions

`<asc/diagram.hpp>` and the separate `asc-symbolic.hpp` amalgamation expose DecisionIndex and OrderedDecisionIndex without the solver, witness tree, stores or thread layer. `ASC::symbolic` is independently installable (`ASC_BUILD_FULL=OFF`). The original complete standalone `asc.hpp` remains available. `asc::version` is `"15.0.0"`.

`SymbolicLimits::effective_max_nodes()` reports the encoded ceiling after clipping, and `node_limit_clamped()` reports whether clipping took place. Defaults remain 4096 items/262144 total nodes. Maximum representable total capacity is 2^27; no full-capacity build guarantee is implied. `DecisionIndex::symbolic_limits()`, `KnowledgeStore::symbolic_limits()`, `WitnessIndex::symbolic_limits()`, `HybridIndex::symbolic_limits()` and `AdaptiveSet::symbolic_limits()` return the original settings. OrderedDecisionIndex has direct equivalent accessors.

The four additional owners expose `limit_reason()` for their last mutating operation; const reads do not modify it. For per-call diagnostics use the extra overload of `DecisionIndex::split_sum(a,b,target,left,right,fuel,&reason)` or `WitnessIndex::witness(target,mask,fuel,&reason)`. The older forms still work. Resource and invalid statuses remain distinct; where a bool interface cannot distinguish structural inapplicability from a limit, `unspecified` is retained. A caller should not retry blindly based on a single reason from a multi-strategy planner.

Set `ASC_NO_INT128=1` to force portable modular arithmetic, rather than undefining a compiler capability macro. In CMake use `ASC_PORTABLE_ARITHMETIC=ON`.
