# ASC v14.0 Consolidated RC2 — Release gates

RC2 is a repair-only successor to frozen RC1. The original C0–C5 ledger remains in `RC1-RELEASE-GATES.md`. The new review dispositions, reproducible experiments and limits are in `RC2-REPAIR-REPORT.md`.

| Gate | RC2 evidence | Status |
|---|---|---|
| Historical provenance | RC1 archive and immutable original research files verified; RC1 header frozen | PASS |
| Must-fix findings | 0/600 Minkowski failures in independent reproduction; witness contradiction tests | PASS (bounded empirical) |
| Configurability and API | 25 targeted contract checks, >262144-node graph, 4200-item input | PASS (documented bounds) |
| Regression | 26/26 GCC and 26/26 Clang portable CTest, all 19 inherited ports | PASS |
| Performance | 44/44 decision and tracked-heap agreement, 1.012227 geometric mean ratio | PASS on tested suite |
| Formatting/warnings | Token-equivalent separate whitespace reflow, zero requested GCC warnings | PASS on output; exact clang-format invocation unavailable |
| Targeted ASan/UBSan | New contract, shortened two-distribution reproduction, large graph | PASS |
| Small-stack | Linux 64 KiB pthread, 4200 items | PASS for tested workload |
| Native MSVC and Ubuntu | Not executed | OPEN |
| RC2 full TSan / independent review / whole-program proof | Not executed; RC1 evidence preserved | OPEN |
| License and public release authorization | Not assigned/authorized | OPEN |

Disposition: local empirical RC2 candidate; maintain the feature freeze. Do not equate observed zero mismatches with proof of general correctness. Do not claim public release, SOTA, or universal performance superiority.
