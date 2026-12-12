# Native ASC v15 versus CUDD 3.0.0: completed campaign

ASC baseline 796b42644cbaf2b1f9244cba498b259ab0521312. CUDD pinned revision f54f533303640afd5dbe47a05ebeabb3066f2a25. Initial run https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/48986636663 at 32fded2c8b4593595fbd50a8092e66c407fdd6b5. Final run https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/48987003896 at 572ecfff2dd36b1b18d5c55ee25e5a7e79d17006. Final artifact 16621434676 (SHA-256 4c98285abc0a168dacef6dd527c26c5ee10c24209eea01f1dfd32eed64ebdd43) includes environment.txt. Initial build failure was missing aclocal-1.14; autoreconf -fi repaired it without changes to the comparator or CUDD source revision.

Final run: 1,000 deterministic cases, 171,984 membership probes, 384,384 algebra probes, 354/354 exact timing trials (126 cold, 84 warm, 144 algebra); zero reported mismatches or resource/timeouts. The initial successful run repeated the same seeded correctness suite, not distinct inputs.

Ratios of 3-trial medians, geometric mean across cases:
- Initial cold fixed-order construction: ASC 21.143x faster (includes setup).
- Initial fixed-order query: ASC 2.577x faster.
- First construction excluding manager/index setup: ASC 3.696x faster.
- Same-manager/index rebuild: ASC 4.077x faster.
- Precompiled Minkowski: ASC 2.318x faster on 6 pairs; correlated case 1.017x, near parity.
- Precompiled union, intersection, difference: CUDD 4.364x, 4.233x, 4.446x faster respectively.
- Initial cold whole-process peak RSS ratio CUDD/ASC 1.568x; includes oracle and verification allocations. Warm phase captures peak RSS before validation.

Fixed-order graph sizes match in 12 of 14 cases; CUDD complements save one node in bridge_32 and overflow. At 12 correlated pairs CUDD sifting reaches 76 nodes, ASC bounded search 6,184, from 12,325. At 8 pairs CUDD reaches 72 vs ASC 432. Different algorithms and optimization budgets. CUDD Boolean operations use operands in a shared manager, whereas ASC DecisionIndex imports separate operands; this compares public interfaces, not isolated Boolean apply kernels. KnowledgeStore and AdaptiveSet not timed. No blanket CUDD or SOTA superiority claim; no ADD/ZDD comparison or newer revision sweep. Three repeats per case are exploratory comparative evidence. Internal allocator metrics are not equivalent. No production code change or merge.

The source/protocol for the extension is at https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/tree/572ecfff2dd36b1b18d5c55ee25e5a7e79d17006/benchmarks/cudd. These CSV and JSON files are extracted from actual completed job logs.