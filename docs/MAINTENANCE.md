# v15 maintainability campaign (development branch)

The immutable reference is ASC 15.0.0, whose original standalone SHA-256 is
`348d7bfef9ad6e3d38127e5785360fc34dfa8245482f4688cd0411e0e8a2316b`.
No algorithm, mathematical threshold, fuel default, packed key or result contract was changed.

## Source layout

Use `<asc/asc.hpp>` for everything, `<asc/core.hpp>` for one-shot solving, and
`<asc/diagram.hpp>` for a standalone symbolic library. The latter now includes the persistent
`WitnessIndex`, along with `DecisionIndex`, `OrderedDecisionIndex`, exact set operations and
`DecisionIndex::split_sum`. One-shot `recover_witness` still needs the full solver as its fallback.
The internal `symbolic_kernel.hpp`, `decision_index.hpp` and `witness_index.hpp` are separate;
`detail/symbolic.hpp` remains a compatibility include. The generated full and symbolic
amalgamations are distributions, not the maintained source of truth.

## Typed modes

`asc::ExecutionMode` is an enum class with all 29 historical names (`auto_`, `static_` avoid
C++ keywords). The legacy `asc::Mode` string-view alias and string entry points remain available.
This deliberately avoids breaking callers that store `asc::Mode` values in containers. Strings
are parsed at the API boundary, and internal comparisons use enumerators. `predict` retains
its documented `adaptive` alias behavior. `parse_mode` rejects unknown names; `mode_name` is the
reverse mapping. Existing string APIs continue to report `Answer::invalid` for unknown names.

```cpp
std::array<asc::U,3> weights{3,5,11};
auto a = asc::decide(weights,16,64ULL<<20,asc::ExecutionMode::auto_);
auto b = asc::decide(weights,16,64ULL<<20,"auto");
```

## Diagnostics and policy

`Stats` preserves its original aggregate fields and layout; read-only value snapshots group
all counters into execution, reductions, planning and search metrics. Existing profiled timing
and always-available counters are unchanged. Named profitability constants in `detail` explain
historical target and scale thresholds; they are not correctness assumptions. The symbolic carry
kernel, one-shot dispatcher, switching policy, target splitting and witness traversal use more
descriptive parameter and local names. Other internal names are retained where broad renames
would add review risk without a semantic benefit.

## Verification

The new modes test compares typed and legacy dispatch against the exact frozen v15 header,
including answer, resource status, all stored counters and tracked heap use. A separate
symbolic-only test independently decodes both memo-key layouts on two million random inputs
and verifies original-item witnesses against enumerated reachable sums. All historical tests
remain in the project. The independent review supplied by the owner is evidence in its own
right, not a local rerun of the reviewer's unavailable source code.

The feature freeze is retained. External CUDD and contemporary subset-sum comparisons,
publication novelty, whole-program formal assurance and licensing remain separate gates.
