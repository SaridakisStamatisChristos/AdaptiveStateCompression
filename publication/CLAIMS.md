# Evidence ledger and research scope

| Claim | Type | Primary locator | Boundary |
|---|---|---|---|
|Frozen AA is the public specialization|identity|include/asc/aa.hpp, verify.py and verification.txt, tools/verify_aa.py|No AB–AO|
|Release is a prerelease|provenance|log-49223732120.txt, git tag, two SDK reports|Asset itself not independently downloaded|
|Lattice and recipe identities|deductive|stride_engine.hpp, stride_session.hpp and proof supplement|Assumes valid representations and sufficient resources|
|Order sensitivity|deductive|docs/SYMBOLIC-THEOREMS.md|Historical ROBDD model only|
|Relative costs|observational|raw ZIPs keyed by artifacts.json|Conditional on policy coverage, compiler and workload|
|Dominance, full memory, lifecycle, novelty priority|open|No exhaustive evidence|Excluded|

## Lineage

The earliest preserved header is history/asc-v2.0(1).hpp. The archived README sequence records preprocessing (2.1), arithmetic and recursive structure (3, 3.1), decomposition (4), planning (5), bounded search (6), discovery (7), factorization (8), symbolic compilation (9), optimization (10), execution graphs (11), persistence and adaptation (12–14). The consolidated v15 solver and symbolic interfaces survive separately. Historical evidence/v15/symbolic-benchmark.csv concerns RC2, v15 and MITM only. No timing is carried into AA.

The ASC-X branch uses its own numbering. Follow the offset graph and portfolio in asc-x-r8, R9 views, R10 inplace execution, R10.3 basis, product and bounded J cache (7dbf289), R10.4 lifecycle (0c2e7a7), repair and R–W (369c5b4), X–AA (b2e0359), native protocol (ac38c38), include fix (73e8e3c). Later candidates through a201d1d are archived. Main integrated AA at 49f4cff and revised external failure accounting at 4af219c. The scope is finite set operations, their cost and the consequences of changing coordinates. Earlier solver optimizations are context only. No v1 source identity is inferred.
