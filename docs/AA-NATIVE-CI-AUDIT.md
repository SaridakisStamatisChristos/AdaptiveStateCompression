# AA integration and native execution audit — 2026-12-13

AA was integrated into main by owner-approved merge of PR #4, commit 49f4cff8a4684b80e15cc10092fe950036b2f11e. The six cross-platform integration jobs passed before and after the merge. The 26 source blobs are unchanged. This is a public API integration, not universal performance certification.

## Preserved native run

Original run: https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/49159438604 (27/28 successful jobs; no modification or deletion of original artifacts).

All 28 archives and 56 smoke/full CSVs were replayed against the new policy. 140 internal evidence hashes and 3,808 source hashes matched. Full observations: 7,812, including 7,392 exact, 222 timeout, 195 resource and three comparator execution failures. All 1,008 AA full observations were exact. The three failures were Sylvan four-worker Minkowski executions on family 1 under Clang (the subprocess returned 0 but emitted no valid row). Root cause in the comparator remains undetermined.

The following speedups use the fastest native variant per family/operation cell with all nine paired exact repetitions, median of paired ratios and geometric mean across cells. Each reported cohort has 26 comparable cells.

| Metric | GCC CUDD | GCC Sylvan | Clang CUDD | Clang Sylvan |
|---|---:|---:|---:|---:|
| Repeated | 1.2225 | 1.5732 | 0.7176 | 0.8255 |
| Mixed | 1.3225 | 1.4719 | 0.8339 | 0.7813 |

All 52 GCC mixed cells won; zero of the 52 Clang mixed cells won. The prior 0.80 cell floor and aggregate gates are not weakened. Historical, full lifecycle and memory qualification remain open.

## CI policy

The original pinned harness, benchmark seeds, resource caps, repetitions and competitors are unchanged. The new tools/aa_native_ci.py audits the full expected observation identity set, exact row shape, numeric values and harness exit consistency. Internal execution failures, any semantic or infrastructure failure, malformed/duplicate/missing observations, unexplained process exits and no exact AA observations remain hard failures. External execution failures alone generate PASS_WITH_COMPARATOR_FAILURES and a CI warning with INCOMPLETE coverage, not a scientific win. Resource/timeout rows remain explicit. All rows and machine-readable audit results are retained. The execution job does not evaluate performance gates: its audit reports NOT_EVALUATED.

Twelve policy unit tests passed locally. Replay: 55 CSVs PASS, one PASS_WITH_COMPARATOR_FAILURES, no hard failures. Future live execution must confirm the revised workflow. No library source was changed in the repair.
