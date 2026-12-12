# ASC v14.0 Consolidated RC2 — Review repair campaign

## Scope and baseline

The supplied 11-item engineering review is the repair scope. Feature development remains frozen. The extracted RC1 manifest passed before changes. `asc-rc1-frozen.hpp` is a byte-for-byte copy of the original consolidated header; its SHA-256 is `b724e48914d2939d5597a7e1e7da87b306912118622d9512b44399ec72a3bf11`. All original research checkpoints and RC1 evidence remain preserved. The specifically named `asc_v14_fixed.hpp` and `repro_knowledgestore_minkowski.cpp` were not available after searching the mounted files and file Library. The repairs and independent reproductions were written against the recovered RC1 implementation, not copied from those unavailable files.

## Findings and disposition

| Review item | Change | Evidence/disposition |
|---|---|---|
| 1. KnowledgeStore Minkowski exhaustion | On actual node-pool exhaustion, roll back, export the two existing roots to budgeted scratch DecisionIndexes, compose using remaining fuel, release input scratch graphs and import only the final canonical graph. Cache the successful result. No fallback on fuel exhaustion. | PASS on both independent 300-case suites; 380 successful scratch retries; budget/fuel rollback tested. |
| 2. Contradictory witness rejection | Extract the suffix recovery loop into an internal oracle-injectable helper. Only the initial exclusion/inclusion impossibility can prove global `no`; after a prior proven reachable suffix, contradictory negatives return `resource`. | PASS on injected exclusion, inclusion, initial negative and inconclusive-oracle cases. |
| 3. Fixed work thresholds | `SolverLimits::work_limit`, `Budget::work_limit`, coordinate/compiled-index configuration, and bounded quarter-list work are wired to the default 4,000,000 setting. Preserve independent algorithm-specific feasibility and local fuel limits. | PASS: explicit-scale instance returns `resource/work_limit` at default and exact `yes` at 100,000,000; memory cap still enforced. |
| 4. Resource reason codes | `LimitReason` and `Stats::limit_reason`; typed memory, fuel, item, node and work failures on identified paths. `unspecified` remains an honest fallback for composite/unknown failures. | PASS on tested explicit reasons; diagnostic granularity is not guaranteed across every boolean/handle-returning API or heuristic combination. |
| 5. Mode semantics | `predict` is an explicit compatibility alias of named `adaptive` (the historical default-margin controller); `schedule` is accepted and switches at/after the midpoint by default, with explicit force point in the low-level solve helper; historical `1389` is named and documented as a heuristic, not a trained model. | PASS: alias, public schedule and actual low-level scheduled switch. No existing spelling removed. |
| 6. Batch validation | `BatchStats::status` signals invalid-size requests without throwing; marks all supplied outputs invalid. A valid batch reports `resource` if any target remains unresolved, `yes` otherwise. | PASS. Individual `Answer` semantics unchanged. |
| 7. Large sorting arrays | The four fixed 4096-element uint64 sorting arrays are replaced by budgeted heap scratch (small 64-item local buffer where appropriate). Verified-import scratch is allocated only after its temporary graph is released. | PASS: 4200-item store and adaptive build on a 64 KiB Linux pthread stack. This is a targeted stack test, not a universal minimum stack guarantee. |
| 8. Symbolic limits | `SymbolicLimits` propagates through DecisionIndex, KnowledgeStore, managed compile, hybrid/super, WitnessIndex, witness recovery and AdaptiveSet. OrderedDecisionIndex has a configurable node limit. Default 4096 items/262144 total nodes retained. Node capacity is bounded by the 19-bit packed memo IDs (524288 total nodes, terminals included); a larger requested DecisionIndex ceiling is clamped. Other algorithms' separate fixed-size guards remain. | PASS: 4200 input items and independent 376572-nonterminal-node graph; 20000 exact membership and 50 split checks. |
| 9. Formatting | Separate local Git commit with whitespace-only reflow, max 100 columns and a `.clang-format` configuration. Clang token streams identical before/after in both arithmetic branches. | Target met; exact clang-format tool not executed (unavailable, installation attempts failed). |
| 10. Modular includes | Retain 18 implementation modules and generated standalone `asc.hpp`; expose `<asc/reductions.hpp>`, `<asc/core.hpp>`, `<asc/symbolic.hpp>`, `<asc/stores.hpp>` and the full `<asc/asc.hpp>`. Only stores explicitly pulls threading/concurrency headers. | All five public headers compiled in isolated translation units. Standard-library transitive includes are implementation-dependent. |
| 11. Conversion warnings | Explicit integer-to-double casts in policy cost/gain and backend selection; no implicit narrowing in the reviewed implementation expressions. | PASS: native and portable GCC warning scans with `-Werror`. |

## Minkowski qualification

Fixed seed `20261212`; weights uniformly generated by `1 + rng()%999`, independent pairs, fresh default 16384-node store per trial, 64 MiB heap-payload cap. `fixed_10` uses exactly ten weights per side; `mixed_1_to_10` draws each side's size from 1 to 10. Both runs compare every representable target from zero through the sum of all input weights to an independent byte dynamic-programming oracle, plus range boundary and cache/handle checks. The baseline uses the frozen RC1 header, not the compatibility forwarding include.

| Distribution | RC1 failures / 300 | RC2 failures / 300 | RC2 oracle checks |
|---|---:|---:|---:|
| 10 + 10 | 300 | 0 | 3010986 |
| Mixed 1–10 + 1–10 | 80 | 0 | 1716060 |
| Total | 380 | 0 | 4727046 |

A scratch composition may still legitimately return an invalid handle if the remaining aggregate cap, fuel or committed pool cannot fit the result. The contract test deliberately forces failure at 1 MiB and verifies the unchanged committed-node count and old handles. No unlimited resource claim is made. The direct operation and its retry share the remaining arithmetic fuel; export work itself is not charged to the symbolic fuel counter. Heap accounting charges scratch arrays and all simultaneously retained scratch graph allocations; fixed stack/object payload, caller data and allocator overhead are excluded.

## Qualification results

- GCC 14.2 native full CMake suite: 26/26 passed.
- Clang 17 portable arithmetic (`-U__SIZEOF_INT128__`) full CMake suite: 26/26 passed.
- Full inherited public-mode evaluations: 5236536, direct backend checks: 21012, zero mismatches; all 19 inherited suite ports rerun in each matrix. Original v2 contract and fault-injection suites passed. Original archived 99-program matrix is preserved RC1 evidence, not rerun here.
- New contract: 25 checks, including explicit resource diagnostics, failed scratch/zero fuel rollback and injected witness contradictions.
- New large graph: 376572 nonterminal nodes, 20000 membership checks, 50 target splits, exact distinct count, peak heap 8713192 bytes.
- Clang ASan/UBSan: targeted contract, two shortened Minkowski distributions (30 pairs each), and large graph passed. These are not whole-program formal assurance.
- Linux supplementary small-stack test: 65536-byte pthread stack, 4200-item store/adaptive build PASS.
- RC1 to RC2 inherited benchmark, 44 cases, same configured caps: 44/44 exact decision equivalence and 44/44 tracked-heap equivalence. Geometric mean speed ratio 1.012227; worst 0.846547 on `register_small`. Short timing batches are noisy; no aggregate acceleration claim beyond the measured sample.
- Source warning scan: RC1 had 82 warnings with GCC `-Wall -Wextra -Wconversion -Wmisleading-indentation`; repaired header has zero with those flags and `-Werror`, both native and portable.
- Formatting: 100-column maximum, 6269 generated header lines. Native and portable compiler token streams unchanged between logic and formatting commits.

## API examples

```cpp
asc::Stats stats;
asc::SolverLimits limits;
limits.work_limit = 100000000;
limits.symbolic.max_items = 10000;
limits.symbolic.max_nodes = 524288;
auto answer = asc::evaluate(weights, target, 64ULL << 20, "auto", stats, limits);
if (answer == asc::Answer::resource) {
    // Inspect stats.limit_reason; unspecified means no unique identified cause.
}
asc::DecisionIndex graph(64ULL << 20, limits.symbolic);
```

The `decide` and `evaluate` normal call patterns remain compatible. Header-only clients must recompile: diagnostic fields and configuration structures have changed layout; code using untyped function addresses or structured bindings may need adjustment. The standalone header and modular entry points provide the same implementation. No remote repository modified and no public tag created. Local logic and formatting commits are exported in `patches/`.

## Outstanding gates

Native Windows/MSVC and Ubuntu remain unqualified. RC2 sanitizer coverage is targeted; no new full ThreadSanitizer, formal implementation proof, external independent review, or SOTA/novelty claim. The previous RC1 checked local lemmas and historical evidence are not silently promoted to new whole-program proofs. Licensing remains unapproved. The specifically referenced repro/fixed header could not be inspected, so the exact user repro remains to be run externally if supplied. `clang-format` executable remains unavailable in this environment. No new feature-development version was created.
