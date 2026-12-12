# Q5 terminal qualification: independently reproducible closure
Owner-approved protocol amendment da67aca2da4a402d5025b5e7d28f445c27bc48a5 removes external reviewer script/seed/log dependency. No literal replication of external results is asserted.
Run 48998746842, source b9e6b5ea1e869fdf4220d3df1aec446e61db53a1. Initial diagnostic compile error in 48998641862 (const array indexing) corrected without changing protocol or production. Shards 6–15 all collected and verified against internal archive SHA256 manifests. The exact seeded vectors are emitted in every large/sweep trial.
## Large algebra
Three independently enumerated random60 18-weight instances; 36 native runs, all exact. Five materialized algebra cases plus split-sum per seed, both engines. Process cap 3GiB; per-ASC graph/manager nominal 2GiB, 2^25 node slots, fuel 1e9, 120s. Each materialized result checked by exact cardinality, all enumerated positives and 8192 holdouts. Ratio CUDD/ASC is paired geometric mean; diagnostic timings descriptive (3 seeds), not a new uninstrumented benchmark claim.
| Operation | ASC median s | CUDD median s | CUDD/ASC |
|---|---:|---:|---:|
| Union | 1.948 | 0.053 | 0.02851 |
| Intersection | 1.812 | 0.071 | 0.03957 |
| Difference | 1.767 | 0.130 | 0.06672 |
| Minkowski (17 weights + last weight) | 3.745 | 10.605 | 2.88099 |
| Minkowski (18 weights + {0,1}) | 3.406 | 10.407 | 3.03467 |
| Split queries (200,000 per run) | 0.362 | 0.432 | 1.17887 |

Maximum materialized result 7,461,002 ASC nonterminals; corresponding CUDD 7,461,001. Peak ASC destination occupied slots before compaction 7,786,199, CUDD resident unique-table entries peak up to 8,869,761 in these cases. Different accounting definitions: ASC measures resident occupied nonterminal slots in one graph, CUDD includes dead entries/constants/projections across one manager. Peak RSS, native memory and ASC budgeted bytes separately preserved. All 1,200,000 split queries exact, with 599,764 positive witnesses verified for no-wrap equality and membership; no resource outcomes. CUDD split baseline enumerates the two elements of the right-hand operand, not a general symbolic witness algorithm.
## Resource grid
144 trials: 54 exact, 90 expected refusals, zero unexpected errors. All three seeds agree on first passing settings within the finite grid:
- 17 weights: ASC and CUDD nominal memory 256 MiB (128 fails); node cap 2^22 (2^20 fails).
- 18 weights: both nominal memory 512 MiB (256 fails); node cap 2^24 (2^22 fails).
- ASC fuel 10^8 (10^7 fails); CUDD carry adapter fuel 10^7 (10^6 fails), at both sizes. Fuel counters have different work-unit semantics and are not directly comparable.
- ASC failures: memory 15, node limit 15, fuel 18. CUDD native errors: memory limit 15, too many nodes 15, native error zero on adapter fuel exhaustion 12. CUDD max-memory/max-live are native controls, not process aggregate caps or exact-equivalent ASC accounting.
- All 109 contract assertions pass (reasons, clamp visibility, append rollback, successful reuse, failed nonalias compose invalidation, split no mutation).
Conclusion: Q5 VERIFIED for the owner-approved independent, finite resource grid and large algebra/split scope. Not universal continuous thresholds or equivalence of memory accounting. Original reviewer artifacts are explicitly outside scope. External human audit remains external.
