# ASC-X R9 — operation-level research qualification

**Disposition:** R9 execution and scoped native operation/lifecycle qualification complete. Universal or every-cell operation dominance **not established**. Research only; no release or merge. R8/v15/Phase II frozen. All source revisions and paired experiment cohorts below are separate.

## Executed evidence

| Cohort | Exact | Explicit resource | Timeout | Main result |
|---|---:|---:|---:|---|
| R9 local algebra | 3,360 | 0 | 0 | 7 families × 4 ops × 4 policies × 30 |
| R9.1 local views | 4,200 | 0 | 0 | fresh 3 seeds, 5 policies |
| R9 local lifecycle | 1,590 | 90 | 0 | split/append/witness/conversion |
| R9.2 local adaptive | 1,230 | 30 | 0 | split/witness, fresh 3 seeds |
| R9 native algebra | 11,130 | 210 | 0 | pinned CUDD/Sylvan and ASC controls |
| R9.1 native views | 12,810 | 207 | 3 | matched native and ASC controls |
| Native lifecycle (Sylvan + repaired CUDD) | 5,610 | 270 | 0 | all 14 terminal shards |
| Native adaptive (Sylvan + repaired CUDD) | 3,720 | 60 | 0 | all 14 terminal shards |
| **Total principal observations** | **43,650** | **867** | **3** | **44,520 rows** |

Native-workflow observations include all ASC-X and baseline policies, not just executions of native libraries. No unexpected semantic failures in these completed principal cohorts. Separate diagnostic: 120 exact forced view-to-product conversions, 720 not-applicable numeric cases. Do not mix diagnostics or smoke rows with primary totals. Three local correctness programs report 27,600 + 14,200 + 89,200 = 131,000 checks; some differential checks use inherited ASC implementations, while benchmark validation uses independent explicit mask enumeration/pair sums or symbolic digit oracles. GCC local reproduction, Clang ASan/UBSan, and MSVC/GCC/Clang sanitizer CI passed; adaptive smoke passed ASan/UBSan for all 14 family/task cases.

## R9 mechanisms

- `Session`: immutable manager-local handles, bounded number of retained results, exact key `(left,right,operation)`, commutative normalization except difference, rollback if result insertion fails. This is a whole-result application cache, not allocator accounting or native computed-table equivalence. Native whole-result controls were included.
- `ProductPlan`: one common certified basis across a group of known input recipes; coefficient-space Boolean/Minkowski algebra with numeric fallback. Setup cost includes basis construction. R9.1 caps local block size at 64 because a partial block's distinct subset sums cannot shrink as nonnegative weights are added, and all later local coordinate masks must fit 64 bits. No change to numerical semantics.
- `SplitGraph`: recursively partition exact normalized DAG references by parity. For target t, residues i,j must satisfy i+j<=t and t-i-j even; recurse on (t-i-j)/2, reconstruct `(2x+i,2y+j)`. At a singleton use exact membership of the other operand. Memoized failed states include both references and target; explicit visit budget yields a resource exception, never a false negative. Termination within 64 bits. Reconstruction arithmetic cannot overflow because nonnegative reconstructed summands sum to t<=UINT64_MAX.
- `ViewPlan`: exact pair Boolean views over an immutable shared injective basis, no eager disjoint-box fragmentation. Let A and B be products of coordinate choices. The numeric intersection is the product of coordinate intersections because the basis is injective; union count = |A|+|B|-|A∩B|; difference count = |A|-|A∩B|. Portable two-limb arithmetic covers intermediate counts and exact 2^64. Membership decodes once and applies the Boolean operation to the coordinate predicates. Materialization explicitly invokes disjoint Cartesian-box algebra. Minkowski uses exact local numeric sumsets; absent local closure triggers numeric fallback. No prior-art novelty assertion; these are applications of known factorization and set algebra.
- `SplitPlan` (R9.2): pre-materialize and reuse smaller operand when its count <=4096, otherwise use exact symbolic split. `WitnessPlan`: direct AP/block decode where available, otherwise reusable prefix compilation, walking backward and selecting an original input index only when the target is unreachable without that input. Append uses existing exact R8 incremental paths. No benchmark names or measured oracle in dispatch.

## Principal native R9 algebra

Pinned CUDD commit f54f533303640afd5dbe47a05ebeabb3066f2a25 and Phase II carry/fused/unfused prebuilt adapters; Sylvan v1.12.8 fe8f9463a5f64ea8542534d82dd74a6766de127b and Lace v1.11.1 d6ff29179d9a5035dd91a8f6b58f635964460e34. Native Sylvan fixed LSB Boolean + interleaved relational Minkowski, one/four workers; separate native whole-result cache. Three operands and first output retained through repeat and changed operations. Setup includes native initialization and prebuilt relation. Cold=setup+first+count. Geometric ratios computed on paired exact completions, 30 per cell (three seed clusters). Per-cell strongest baseline below is selected post hoc for conservative reporting, not a deployable selector.

| Candidate/metric | CUDD wins/comparable cells | Sylvan wins/comparable cells |
|---|---:|---:|
| Common-basis plan cold | 27/27 | 27/27 |
| Common-basis plan first | 20/27 | 21/27 |
| Common-basis plan changed | 21/27 | 21/27 |
| Common-basis plan repeat | 0/27 | 0/27 |
| Shared normalized DAG cold | 27/27 | 27/27 |
| Shared normalized DAG first | 9/27 | 13/27 |
| Shared normalized DAG repeat | 0/27 | 27/27 |
| Whole-result cache cold | 27/27 | 27/27 |
| Whole-result cache repeat | 6/27 | 26/27 |

Common-basis cold speedup ranges vs strongest native policies: 2.477–721.353x CUDD and 8.187–6937.830x Sylvan. Shared DAG: 6.044–107.301x CUDD and 30.489–1396.594x Sylvan. Whole-result cache: 2.774–796.520x CUDD and 8.857–7231.150x Sylvan. Native random60 Minkowski refusals leave one noncomparable cell per library; they are not infinite speedups. Resident Boolean/cached repeat defeats R9 in several cells. All 17 R9 workflow jobs passed.

## R9.1 refinement (fresh native cohort, 17/17 jobs)

| Metric | View vs CUDD | View vs Sylvan |
|---|---:|---:|
| Cold | 27/27 | 27/27 |
| First | 23/27 | 23/27 |
| Changed | 23/27 | 23/27 |
| Repeat | 3/27 | 5/27 |
| Membership batch | 25/27 | 25/27 |

Against strongest completed native comparator on the 20-digit symbolic family:

| Operation | CUDD first | Sylvan first | CUDD changed | Sylvan changed |
|---|---:|---:|---:|---:|
| Union | 6.042x | 39.496x | 75.546x | 214.601x |
| Intersection | 5.317x | 30.549x | 36.869x | 150.890x |
| Difference | 8.642x | 44.697x | 55.378x | 163.095x |
| Minkowski | 19.270x | 79.567x | 19.708x | 69.568x |

Membership on symbolic intersection/difference remains slower than native in several cells. View first operation returns reusable exact membership/count representation but not a fully materialized canonical DAG. Forced product materialization is a separately measured diagnostic: median 2.524us union (21 disjoint boxes), 0.271us intersection (1), 1.442us difference (20), 0.090us Minkowski (1). Only symbolic family eligible under current group certificate; other 720 cases are numeric fallback, not applicable to product materialization. R9.1 local fresh holdout: view cold wins 19/28 vs R9 plan; max 25.052x; symbolic union first 48.181x, difference first 24.63x vs plan. View cold vs R8 8/28, membership vs R8 5/28: not a universal replacement. Native per-cell comparisons are conditional on completion and include three Sylvan timeout observations in random60 Minkowski.

## Lifecycle and adaptive qualification

Original CUDD lifecycle and adaptive builds failed (7 jobs each) due to inherited global `Case` ambiguity. This was an adapter compilation defect, not an algorithmic or correctness failure. Namespace-only repair qualified `r9b::Case`, then both CUDD-only retry matrices passed; the original Sylvan matrices passed. No workload, validation or resource cap was relaxed. Failed attempts preserved and excluded from observation totals.

| Task/metric | R9 vs CUDD | R9 vs faster Sylvan |
|---|---:|---:|
| Split cold | 7/7 | 7/7 |
| Split batch | 7/7 | 7/7 |
| Incremental append cold | 7/7 | 7/7 |
| Incremental append operation | 7/7 | 7/7 |
| Prefix witness cold | 6/7 | 7/7 |
| Prefix witness batch | 7/7 | 7/7 |
| Bounded explicit conversion cold | 6/6 | 6/6 |
| Bounded explicit conversion operation | 6/6 | 6/6 |

Conversion benchmark compares exact sorted numeric materialization with cap 262144; symbolic 2^20 operand explicitly refuses. No claim of equivalent library-specific graph snapshot serialization. R9.2 avoids excessive graph split work on small explicit sets and avoids prefix compilation for direct block/AP witnesses. Adaptive split and witness each win 7/7 for both cold and batch against both native libraries (28/28 task/metric/family cells per library). Split batch speedup ranges 1.192–126.835x CUDD and 1.383–310.078x Sylvan. Witness batch speedup ranges 3.288–4.982x CUDD and 3.862–25.616x Sylvan. Local R9.2 split beats R8 on all six comparable small families (1.07–8.93x batch); R8 refuses symbolic split while adaptive completes. Local adaptive witness cold vs R8 1.11–5.56x, all seven families; batch 1.07–247.58x. Symbolic direct witness plan avoids expensive prefix construction; fresh local adaptive candidate 420/420 exact.

## Provenance

Branch `research/asc-x-dominance`, draft PR #3. Source commits:
- R9 base 07395145135cbd07e2d2273998ea1d9ab5d87a6c, run 49035379823 (17/17).
- R9.1 c92bf3be0dd40eb5f17472b5ad622ba04ba8cb2c, run 49035899686 (17/17).
- Lifecycle 496a7067a2b441b36913249ea4bb2788e1fbf083, run 49036198869 (7 Sylvan success; 7 CUDD compile failures).
- Adaptive 0cfea8ace4922f44d7b224fb72bab656f0281281, run 49036483980 (7 Sylvan success; 7 CUDD compile failures).
- Repair bed98071dfb647a603d27827839315ce2b4a83b8, CUDD lifecycle run 49036609691 (7/7); adaptive run 49036609658 (7/7).
- Native base summary 8c4aefd1e4d361800576b68e0e286fc04c27f4ef, lifecycle summaries 06cdbdd0129f431dd36ff5d21055d091e226ac9d / 4585494cf33c35118f6d10fb7d0a9e2983a6e028, adaptive 435119f7d9c2219fd10c8e2009502b695a480afc / 748706589d3036c9115e38454ce4d993e35951c1, R9.1 terminal summary ec72815a062a204f4d86f7697c5deddb78612797. Native summary indexes under `research/asc-x-r9/evidence/` contain per-shard artifact IDs, status and paired CIs. Raw native CSVs retained in original GitHub Actions artifact archives; permanent independent raw artifact mirroring remains open. Local raw CSVs and full local summaries are in this checkpoint ZIP. Duplicate CI triggered by CMake edits is not counted. No pooling of timing ratios across hosts or across fresh cohorts.

## Scientific limits and gate decision

R9 scoped native operation/lifecycle execution is complete, not universal operation dominance. The 210 resource refusals in initial native algebra and 207 resource + 3 timeouts in R9.1 are explicit and retained. Native comparisons are pinned fixed-order carry/vector-compose/relational baselines, not all possible BDD algorithms or variable orderings. Extreme random60 Minkowski cannot be given a finite paired ratio where native refuses. Smaller/large alternative native algorithms and matching strongest alternative sparse/bitset/output-sensitive baselines remain R10/R14. Result views defer materialization, with separate count, membership and conversion evidence. Only three independent seed clusters per family; conditional CIs are not strong population inference. Peak RSS includes launcher/oracle allocation high-water and internal allocator policies differ; no physical memory dominance or exact unified cap claim. Whole-result cache and shared graph logical caps are not GC or concurrency guarantees. Independent human/formal/novelty review remains open (R15), production and release qualification R16. Do not merge.
