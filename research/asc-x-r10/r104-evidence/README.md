# R10.4 supplemental evidence and recursive repair

The timed research source is pinned to commit `dfe3cf6c7f5acb74b2356910517cd0f5d9b9eb8a` (parent `0c2e7a77fd971f2360bf538b66be9cb7959563a1`). Main and historical controls remain unchanged. Candidate P is not promoted. Q is a separate local experiment; it was not included in the frozen native qualification and may not be represented as native-qualified.

- `measure_memory.cpp`: isolated single-thread C++ allocation payload accounting; excludes allocator metadata, C allocations, process RSS and cross-thread lifetime, not a production-wide enforceable memory cap.
- `test_tsan.cpp`: independent concurrent session owner issuance; not an assertion that one session supports concurrent mutation.
- `repair_q.hpp`, `bench_q.cpp`, `run_q.py`, `test_q.cpp`: additional structurally routed split and single-recipe materialization experiment. Protocol and negative data must be retained.
- `analyze.py`: paired per-cell median ratios, descriptive cell-resampling intervals, coverage and unresolved cells. No imputed refusal/timeout wins.
- `reproduce-local.sh`: build from source, execute the local cache, sparse, lifecycle, Q, memory and sanitizer cohort. Run with `bash research/asc-x-r10/r104-evidence/reproduce-local.sh /absolute/empty/output`. Native full qualification is separate, in the R10.4 pinned GitHub Actions workflow. Re-run the historical R10.3 reproduction script from its preserved evidence archive.

Qualification links (timed source commit): [general](https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/49091830983), [portable](https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/49091827431), [native](https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/49091827407).

Acceptance remains gated on full native evidence reconciliation, historical per-family thresholds, complete memory accounting and complete independent lifecycle qualification. Do not advance to R11 merely because a workflow is green.
