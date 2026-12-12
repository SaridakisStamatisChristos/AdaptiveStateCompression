# v15.0 qualification ledger

| Gate | State | Evidence |
|---|---|---|
| RC2 immutable baseline | PASS | evidence/v15/rc2-manifest-verification.txt, archives/ASC-v14.0-consolidated-rc2.zip |
| Generated full and symbolic headers | PASS | evidence/v15/generation.txt |
| P0 diagnostic improvements and explicit capacity | PASS (scoped) | tests/v15_diagnostics.cpp, tests/v15_large_graph.cpp |
| P1 standalone symbolic library | PASS | symbolic-only CMake tests and independent installed consumer |
| P2 mathematical family-size results | PROVED (human-checkable, family-specific) | docs/SYMBOLIC-THEOREMS.md; finite tests |
| P3 local structured/unstructured benchmarks | PASS | evidence/v15/symbolic-benchmark.csv and inherited/hotpath CSVs |
| P4 independent MITM comparison | PASS (local) | benchmarks/v15_symbolic.cpp |
| P4 external CUDD comparison | BLOCKED | no installed binding; evidence/v15/external-dd-install.txt |
| P5 GCC 14.2 and Clang 17 portable | PASS | evidence/v15/*-ctest.txt and full outputs |
| P5 targeted sanitizer and strict warnings | PASS | evidence/v15/sanitizers-final.txt, tsan.txt, warnings-final.txt |
| Native MSVC and native Ubuntu | UNVERIFIED | existing CMake presets, no execution in these environments |
| Whole-program formal verification | UNVERIFIED | local lemmas inherited; new proofs are not whole-program machine checks |
| External independent review of v15 | UNVERIFIED | user-supplied independent report qualified RC2, not this new version |
| Publication novelty / SOTA | UNESTABLISHED | prior-art map and local comparisons only |
| License and public release | PENDING USER AUTHORIZATION | no assigned license or remote changes |

P0–P3 and the executable portions of P4/P5 were performed. Some P4/P5 gates remain open, so this is not a fully qualified final public release.
