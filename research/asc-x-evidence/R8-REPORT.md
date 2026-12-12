# ASC-X R8 research checkpoint

## Verified evidence
- R7 recovery: 94/94 manifest entries; six suites each under GCC, Clang and Clang ASan/UBSan; four cross-platform CI jobs passed. Frozen source: 1f9b40d8bb642c54ca58adfdab86ec9581fb783b.
- R8 source: 666d9cb3aef1ae9733313f2c103f013c89aff0b2. Common-basis product algebra with exact fallback, validated graph/AP snapshots, logical rollback, sparse merging and batch queries. Four remote compiler/sanitizer jobs passed (49032762972).
- R8 local holdout: 1050 exact observations, seven families, five policies, 30 observations each. R7/R8 scalar cold ratios 1.019–1.402; first batch ratios 2.347 dense and 2.445 repeated digits. Some sparse queries and first batches lose; raw radix wins random64 and near-overflow cold and AdaptiveSet wins random64 cold. Preserve losses.
- Native CUDD R7 (49032066170): six shards, 1620 exact observations, 90/90 geometric aggregate comparisons favor R7 vs five policies. Strongest per-metric comparator cold range 85.112–967.647x; first query 5.496–158.892x. Random60 pending. See R7-native-observed.json.
- Native Sylvan v1.12.8 / Lace v1.11.1 (49033091758): six shards, 1260 exact observations, 36/36 geometric aggregate comparisons favor R7 vs one/four-worker fixed-order vector-compose baselines. Strongest per-metric comparator cold range 377.089–34770.940x; first query 6.338–215.195x. One near-overflow first-query paired loss to single-worker baseline; all other observed Sylvan paired cells 30/30 wins. Random60 pending. See R8-sylvan-observed.json (70ea46239d911dae2a1281664de38efcc095c4c6). Source 01bee48c537afbbfa16bcbf6dca5574c4a9c9217.
- Native timings include construction/setup and count; only three seed clusters; separate runner cohorts. No cross-host ratios or universal dominance.

## Gates
D0–D7 PARTIAL. D8 BLOCKED. Complete both random60 shards, retrieve full raw artifacts, compare native algebra under matching lifecycle contracts, add output-sensitive and alternative baselines, resolve sparse performance losses, implement unified allocator and physical reclamation/GC, stress failure atomicity and concurrency, independently verify mathematical and novelty claims. Logical rollback retains capacity and clears memo. Full historical evidence mirror remains outstanding; full local archive retained separately.

Keep v15, main, Phase II and R7 frozen. R8 isolated. Draft PR #3 remains unmerged; no release or SOTA declaration.
