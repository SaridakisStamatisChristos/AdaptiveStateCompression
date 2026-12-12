# ASC Consolidation — master handoff

## Lifecycle and authority

Predecessor: ASC v13.0. Latest feature-development checkpoint: ASC v14.0 source and research package, hashes in SHA256SUMS. User direction: finish v14 then consolidate. Feature-development milestone delivered; consolidation is the next separate campaign, not completed by this handoff. No repository/branch was supplied or modified. Preserve historical versions; never overwrite research evidence. Do not start a v15 feature campaign until consolidation is complete and explicitly authorized.

## Recoverable historical inventory

`historical-artifact-inventory.sha256` records every original version archive available in the active runtime, and original v2.0 header. Before using an archive, verify its digest and extract into a version-specific directory; verify its internal manifest if present. Some prior archives are not embedded in this new package; obtain them from earlier delivered files. Do not infer completion of older claims solely from conversation summaries. Use source/test logs and reproducible commands.

| Version | Main capability to audit and consolidate |
|---|---|
| 2.0/2.1 | exact sparse/runs/dense, fast preflight, MITM, blocks |
| 3.0/3.1 | signed radix, affine, congruence, multiplicity, bounded DFS |
| 4.0 | core-exception join and four-list MITM |
| 5.0 | two-scale packing, multiple target execution, residue minima |
| 6.0 | hierarchical compression, grouped search, NTT (opt-in) |
| 7.0 | generalized coordinate plans, compiled coordinate index, DAG |
| 8.0 | factorized compiler, structural certificates |
| 9.0 | canonical ROBDD, symbolic carries, equivalence |
| 10.0 | incremental/transactional graph updates, hybrid index, counting |
| 11.0 | set algebra, target splitting, original-item witnesses |
| 12.0 | interned knowledge store, exact cache, reusable composition |
| 13.0 | managed leases, reclamation, checkpoints, concurrent readers, ordering |
| 14.0 | unified exact representation algebra, lattice recognition, bounded parallel batches |

## Consolidation campaign (proposed gates)

C0 — Freeze and establish provenance. Pin v14 header, archives, toolchain, test data, hashes and license/provenance status. Inventory every public type, mode and helper; label internal vs public. Preserve v2.0 and each version unchanged. No readiness claim without evidence.

C1 — Architecture and API consolidation. Separate coherent internal modules (budget/checked arithmetic, reductions, dense/sparse/runs, exponential backends, coordinate/factor compilers, symbolic core, algebra, witnesses, managed store, persistence, parallel dispatch). Retain a generated standalone C++20 header and backwards-compatible v14 API. Define exact Resource/Invalid semantics, object lifetime, alias behavior, cap scope, fuel scope and concurrency. Keep research modes available but separate default routes. Avoid duplicating symbolic logic where one implementation can be proved equivalent.

C2 — Correctness and defect closure. Build a single versioned deterministic qualification matrix with oracle tests, minimized counterexamples, boundary/overflow, false certificate rejection, state lifecycle, cache collisions, malformed snapshots, failure/rollback, concurrent reads/writes, witness identity and algebraic properties. Re-run every historical suite against its archived source and port applicable cases to the consolidated implementation. Preserve negative results and distinguish counters from unique instances. No semantic change solely to satisfy path-specific tests.

C3 — Performance consolidation. Freeze representative and adversarial holdouts before tuning. Compare original v2.0, v2.1, v13, v14, consolidated build, tuned dense bitset and credible external exact solvers where meaningful. Include cold vs warm, identical semantics, memory including sources and runtime where measurable, real CPU and workloads, multi-thread overhead and confidence intervals. Identify true wins and regressions, choose defaults only after evidence. Retain opt-in NTT and parallel composition where justified; do not imply universal speedup.

C4 — Portability and assurance. CMake build with GCC/Clang/MSVC, Windows and Ubuntu, sanitized Linux configurations, portable arithmetic, static analysis, thread safety, snapshot trust/provenance, failure injection. Machine-check selected high-risk lemmas if available; human proofs clearly separated. Native Windows and external SOTA are not currently qualified.

C5 — Research synthesis and release. Consolidate mathematical definitions, invariants, prior art, bounded complexity claims, benchmark artifacts, API reference, examples, migration notes, reproducible build and verification scripts, license confirmation. Classify every claimed optimization by measured regime. Tag a consolidated release only after gates; if repository created later, keep branch isolated and do not merge without approval. Use an evidence ledger and publish unresolved obligations.

## Current outstanding evidence

All current v14 targeted tests, full v13 managed-store tests, public-mode/direct tests, three sanitizer quick runs and inherited 44-workload benchmarks passed as recorded. Full historical structural/holdout matrix not rerun in v14. The newest representation layer does not alter inherited one-shot dispatch. Parallel composition of eight small jobs is slower than serial; leave opt-in. Symbolic-to-lattice recognition is bounded and only recognizes complete lattices on the origin-zero grid. Sparse intervals are singleton records. Learned policy and parallel shared-graph mutation not delivered. Tracked heap excludes stacks, fixed object storage, runtime and external operands; actual total memory comparison remains a consolidation task. No globally optimal strategy, novelty, production qualification, or general polynomial-time subset-sum claim.

Next action: initiate C0 by verifying historical inventory and deriving a complete versioned capability/verification ledger before structural refactoring. Do not add new features during consolidation unless necessary to fix a verified defect or satisfy explicitly approved compatibility/qualification requirements.
