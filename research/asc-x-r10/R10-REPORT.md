# R10 qualification checkpoint

Status: PARTIAL scientific closure; all three implementations and six local cohorts complete. R9, v15 and Phase II preserved. No merge or release.

Timed commits and workflows:
- R10 afcc8b2c70871663884b9ab74cd710c917e609d2 / 49040263790
- R10.1 9ce20a60321598addf1c136bb33f9ac84739dc84 / 49040861473
- R10.2 cb859eb189f6717c79f9a308ed2746638cb7fec4 / 49041591491
- MSVC explicit iterator header repair a3aef94acbf9cc71599cf72097087772dc4c767a / 49041792107; all portable jobs passed after repair.

R10 introduces reusable buffers and bounded direct result caching; R10.1 adds packed cache keys, hash indexing and exact recipe concatenation for clipped nonnegative Minkowski sums; R10.2 adds in-place backward merge, stack multiplicity grouping, structural sparse index selection, cardinality-aware dense guard and direct Boolean operations. Caller intent is predeclared, not selected by benchmark timings.

Local: 13,230 exact principal observations, 9,263,502 oracle probes, 6,000 operation/cache chain cases, 4,096 exhaustive four-weight cases. R10.2 cold intent beats raw radix and AdaptiveSet 7/7 construction families; query intent beats radix, AdaptiveSet and R8 all 7 first-query, repeated-query and construction-plus-first-query families. Query intent loses 3/7 raw-radix construction cells. R10.2 vs R10.1 local resident: 20/28 cold, 16/28 first, 28/28 identical repeat, 21/28 changed, 24/28 membership.

Native checkpoint: 35/42 retrieved archives, 175 archive manifest entries, 302 source hashes and 4,450 paired ratios independently reconciled. Native observations: 30,872 exact, 270 resource, 28 timeout; local plus native 44,400 observations, 44,102 exact, zero observed unexpected semantic/infrastructure failures. Excludes smoke, diagnostic, redundant CI runs and failed initial MSVC compilation. Native rows by variant: R10 11822 exact/270 resource/28 timeout (13/14 shards); R10.1 12900 exact (11/14); R10.2 6150 exact (11/14). Seven native shards active at checkpoint: R10 CUDD family3; R10.1 and R10.2 CUDD families1/3 and Sylvan family1.

R10.2 vs strongest observed completed native policy per metric:

| Metric | CUDD wins | Sylvan wins |
|---|---:|---:|
| Cold |20/20|24/24|
| First |14/20|21/24|
| Identical repeat |20/20|24/24|
| Changed |17/20|21/24|
| Membership |18/20|22/24|

Identical repeat speedup CUDD 1.280–2.035x, Sylvan 1.417–5.019x. Native comparisons use 512 MiB process caps and 15 second subprocess timeouts, not unified internal allocator budgets. R10.2 repeat length 32 vs 128 in earlier protocols. Paired ratios within host only. Cold includes setup/first/cardinality.

Mixed-cache diagnostic: four prewarmed noncolliding keys, one million randomly ordered operations, 3 seeds x 10 trials. Initial validation checked non-full cardinality only; corrected independent count/positive/mixed-probe validation reran unchanged timing loop and seeds. Verified median ns/call R10 5.610, R10.1 5.851, R10.2 7.817, raw packed lower bound 3.146 (not equivalent public API). R10.2 mixed loss contradicts general hot-cache superiority; R10 vs R10.2 direction changes across runs. Keep alternative variants; no timing-oracle routing.

Full checkpoint ZIP includes frozen source, six raw local CSVs, all 35 retrieved original native ZIPs, reproducibility scripts and detailed report. Permanent raw GitHub mirroring is incomplete. Native qualification remains PARTIAL until all seven active shards terminate and are reconciled. Universal dominance remains unproven even after completion.
