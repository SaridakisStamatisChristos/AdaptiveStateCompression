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

## Final claim reconciliation

|Paper claim|Evidence and direct check|Strength|
|---|---|---|
|Recipe, step and closure propositions|PROOFS P1–P4, check.py, tests.txt, stride/grid.txt|Proof of identities plus finite checks|
|Transform support and normalized graph|P5–P6, convolution.hpp, offset_dag_r8.hpp|Mathematical argument subject to stated guards|
|Different variable orders|P7 and check.py enumeration, v15_diagram in tests.txt|Historical model, no AA speed implication|
|All 2520 AA full rows exact|analyze.py asserts nine AA observations per cell. observations.csv carries phase and status|Harness label with count corroboration|
|26/28 coverage|cells.csv empty selection at family 1 ops 0,3 in all ten cohorts|Complete conditional coverage accounting|
|Table 1 and failures|results.txt, raw paired.csv and jobs files|Archived, no diagnosis of failed library internals|
|Table 2, Figure 2 and Table 3|summary.csv, cells.csv, ratios.csv, audit.py and crosscheck.txt|Conditional empirical ratios only|
|No arbitrary stride Boolean pair in native suite|routes.csv, oracle.cpp and dispatch predicates|Reconstructed from deterministic inputs, no recorded branch trace|
|Table 4|stride/pilot.csv, comparison.csv and steps.csv|Post hoc GCC comparison to Z only|
|Historical broad dominance, universal speed, field workload validity|Missing common experiment, external workload and controls|Unsupported|

## S1 amendment

|Statement|Evidence|Qualification|
|---|---|---|
|At most (5n²−n)/2 new publications per epoch|Proposition 4, P8, strengthening/slots.cpp|Ordered cache, original operands only|
|Clang first 34/40, mixed 0/40 against diagram adapters|strengthening/raw.csv and summary_s1.csv|Fixed packed policies and new cases only|
|Bitmap first 15/16 faster than AA under Clang|strengthening/cells_s1.csv|All E comparisons refused, excluded|
|Word removal benefits changed calls in B|strengthening/trace.csv and cells_s1.csv|Three cells per compiler, route effect|
|All 5976 records accounted for|strengthening/review.py and audit.txt|Internal second calculation, no outside attestation|
