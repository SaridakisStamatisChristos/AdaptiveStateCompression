# ASC-X R7 — research-only checkpoint

Parent: 25e957b3ab0a1591853afa0dc0d7600d676a6326 (Phase II).
This branch contains a staged import of the certified block and product-set kernels and their independent oracle test. The complete local R7 research bundle contains additional portfolio, DAG, sparse, dense, NTT, lifecycle, evidence and native qualification adapters; import is incomplete. Do not interpret this subset as the complete R7 implementation.

Local results: six GCC correctness suites passed. Product test: 4,608,000 Boolean probes, 566 certified sums, 2,434 deliberate fallback refusals. Structured 20-block Minkowski result has 3^20 states in one box. Block decoder represents 6^20 states using 120 local entries in a structured example. No general complexity breakthrough or SOTA claim.

R7 holdout: 840 exact timed observations, 30 per policy/family, four policies, seven families. DecisionIndex comparisons favored portfolio on all 21 aggregate metrics. Optimized radix and AdaptiveSet still win several cells. Native CUDD/Sylvan comparisons, exact allocator limits, complete sanitizer and Windows verification remain open. No merge or release authorization.

Next: import full R7 source and evidence unchanged under research/asc-x/, verify SHA256 manifests, run portable tests and pinned CUDD benchmark, qualify Sylvan, address losing cases. Never overwrite Phase II or main.
