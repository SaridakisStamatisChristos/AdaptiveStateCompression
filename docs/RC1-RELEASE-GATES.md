# Consolidation evidence ledger — RC1

Predecessor: ASC v14.0. Frozen source SHA-256: `150cbafc94e9201849af49ccefc8f94c8b759bf441c73d3fc3cbe6b92d6d1b05`. Consolidated generated header SHA-256: `b724e48914d2939d5597a7e1e7da87b306912118622d9512b44399ec72a3bf11`. No repository/branch or release authority was supplied; no v15 initiated. Original archives are the rollback checkpoints.

| Campaign | Delivered | Disposition |
|---|---|---|
| C0 historical recovery | 14 checkpoints, 384 internal manifest entries verified; full hashes and declaration inventory | Provenance integrity PASS; license decision OPEN |
| C1 architecture/API | 18 modules, deterministic standalone generation, shared symbolic kernel, checked zero-stride guard, CMake install, unchanged default dispatch | PASS (local) |
| C2 correctness | 99 full archived C++ suites, 19 full consolidated ports before and after refactor, both full extended holdouts, additional contract and failure-injection tests | Empirical PASS |
| C3 performance | 17 frozen instances, 8 executable configured algorithms, 9 rotated batches, 44 inherited benchmarks, 10 symbolic cold/warm rows, RSS and external Z3 | Bounded empirical PASS; no universal or SOTA claim |
| C4 engineering assurance | GCC and Clang portable 22/22 CTest, selected ASan/UBSan and TSan quick tests, targeted static analysis, installed consumer, six checked mathematical lemmas | PARTIAL: native Windows/Ubuntu and whole-program assurance open |
| C5 synthesis/release | API, math, migration, prior art, evidence, reproducibility, sealed RC1 | RC package delivered; public release BLOCKED |

## Observed qualification

- Public modes: 5,236,536 evaluations, 91,538 resource answers, zero mismatches; 21,012 direct backend checks. Additional compiler-mode test: 1,800 checks, 599 resource. v14 targeted 1,716,319 checks. These and other counters are overlapping evaluations, not unique instances. The holdout runs of 1,800 and 720 evaluations recorded 96 and 38 resource answers respectively.
- Original v2 contract: 2,223,936 checks (250,952 resource); new contract 93,062 checks; fault injection 59,240 checks, four transactional append rollbacks and 36 commits. Canonical comparison 1,542 checks. No observed wrong decisions. See actual test logs, not cumulative historical marketing counts.
- v14 vs RC: 44 inherited decisions and tracked peak values identical, geometric mean speed ratio 0.989871, minimum 0.790698. Frozen 17-workload ratio geometric mean 1.0181. Ten symbolic cold/warm ratios approximately 0.963–1.030. Regressions retained. v2.0 vs RC: 15 comparable exact cases, geometric mean 1.9281, max 115.9755, worst 0.3137. v2.1: 16 comparable cases, geomean 1.5866. Unresolved cells are not latency wins.
- Frozen exact completion: v2.0 15/17, v2.1 16/17, v13/v14/RC each 17/17, independent dense 6/17, Boost 6/17, independent MITM 7/17. Z3 12/17 with no equal heap cap. See raw and summary CSVs, bootstrap intervals describe timing batches, not population-level statistical guarantees. Isolated process RSS measurements include runtime and caller overhead. Fixed object sizes on tested x86-64: DecisionIndex 752, AdaptiveSet 1480, KnowledgeStore 936, ManagedKnowledgeStore 5152 bytes.
- Environment: Debian 13 x86-64, GCC14.2, Clang17, 4 CPU cgroup quota, 4 GiB cgroup memory, Boost1.83, Z3 4.13.3.0. Native Ubuntu and Windows not executed. The MSVC preset is supplied but unqualified. Sanitizers cover selected final-header quick suites, not every historical configuration. Static analysis targeted the contract harness, not a full independent source audit. Six SMT local lemmas passed; the first modular-add bit-vector attempt timed out, followed by a successful bounded integer proof. Full source formal verification is open.

## Decisions and residual risks

Preserved v14 default routes and explicit research modes; no major features added. Shared symbolic arithmetic but retained owner-specific allocators, lifetimes and cache policies to reduce semantic drift. API compatibility includes legacy research helpers; they are not newly stabilized. Fixed a zero-stride helper guard and explicit initializer-list header dependency. Full archived C++ suites and final ports executed; archived ancillary Python/demo files are retained, and final cross-process persistence test passed. Native platform, independent review, formal proof of whole implementation, stronger external algorithm comparisons and license confirmation are not completed. No claims of universal performance, indefinite resource availability, novelty, production security or release readiness.

Next gate actions: authorize license and external review; run the unchanged CMake/test presets on native Windows and Ubuntu, record compiler/OS evidence, repair any failures without new features; determine required formal proof and comparison scope before authorizing a public tag. Preserve this sealed RC1 and use a separate working copy for new qualification.
