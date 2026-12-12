# Q1 terminal qualification — VERIFIED
Run 48998746842, source b9e6b5ea1e869fdf4220d3df1aec446e61db53a1. Diagnostic build generated from exact ASC header SHA256 b0618fdad119d17a4971e1261313f51206ab92ebce53ceb78db7de457d6218af and CUDD pinned f54f533303640afd5dbe47a05ebeabb3066f2a25. Initial compile-only run 48998641862 failed on const access in the diagnostic DP and was repaired; no measurements or production changes from that run.
All 6 Q1 ordering shards complete: 74 policy/workload cells x 30 paired repeats = 2,220 matched pairs / 4,440 exact timed observations, no refusals/timeouts. All 24 diagnostic/reference pairs have matching fingerprints, node counts and exact cardinality (48 observations). Independently seeded training/profile and holdout query sets; independent ordered-graph cardinality DP validates the optimized graph, all enumerated positives where available, and 8192 holdout probes in each run. Profile-dependent variation is reported by median; no assumption of fixed optimum. 
## Peak accounting and ordering example (correlated 12 pairs, case 5)
| Policy | Median final nonterminals | Peak occupied ASC slots | Peak CUDD resident entries | Peak CUDD live | Peak CUDD allocated |
|---|---:|---:|---:|---:|---:|
| ASC fixed | 12325 | 28681 | n/a | n/a | n/a |
| ASC ordered | 6184 | 26698 (old+candidate; source retained separately) | n/a | n/a | n/a |
| CUDD carry | 12325 | n/a | 28748 | 20582 | 29638 |
| CUDD fixed substitution | 12325 | n/a | n/a | 24062 | 89936 |
| CUDD post-sift | 76 | n/a | n/a | 24098 | 89936 |
| CUDD automatic sift | 120 | n/a | n/a | 582 | 2044 |
| CUDD automatic window3 | 3540 | n/a | n/a | 9016 | 32704 |
| CUDD prescribed interleave | 76 | n/a | n/a | 5351 | 20440 |
CUDD resident count includes dead entries, constants and projections; ASC counts occupied nonterminal slots in a single working graph; ordered peak counts old plus candidate before compaction, not source graph. ASC heap high-water and process RSS are separate measurements. Native public peak counters are not identical metrics; zeros in raw fields for inapplicable instruments mean not measured. No universal equality of peak counters claimed.
## Interpretation
Ordered ASC reduced the median final graph in 10 of 12 cases (unchanged in two), with 11 accepted swaps in correlated case 5; native post-sift and interleave produce much smaller graphs there (76 vs 6184). Automatic sifting triggers 7 reorders, window3 6, in that case. The bounded ASC optimizer is expensive relative to fixed construction: measured diagnostic build+optimization ratio ranged ~14 to ~4881 across cases. No timing superiority inferred from instrumentation alone; frozen uninstrumented measurements remain primary. Holdout query times are not uniformly improved. This is a finite diagnostic study, not a proof of globally optimal ordering.
## Closing gate
All frozen diagnostic cells complete, exact output/fingerprint and cardinality checks passed. Fixed ASC and carry intermediate high-water instrumentation is now measured under defined accounting; original production baseline untouched. Q1 VERIFIED. Q5 separately verified in Q5-TERMINAL-RESULTS.md under owner-approved independent reproduction. No external reviewer scripts required.
