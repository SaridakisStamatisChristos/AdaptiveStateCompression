# Prior-art map and bounded research claims

ASC is an engineering synthesis of exact representations and adaptive execution for subset sum. The following literature and implementations are relevant comparators, not evidence that ASC invented the underlying mechanisms. The consolidated experiments compare executable baselines; theoretical literature is not a measured runtime baseline.

- Horowitz and Sahni (1974), *Computing Partitions with Applications to the Knapsack Problem*: [bibliographic record](https://dblp.uni-trier.de/rec/journals/jacm/HorowitzS74.html). Meet-in-the-middle is established prior art.
- Schroeppel and Shamir (1981), *A T=O(2^(n/2)), S=O(2^(n/4)) Algorithm for Certain NP-Complete Problems*: [DOI](https://doi.org/10.1137/0210033). Four-list space reduction is established prior art.
- Bringmann (2017), *A Near-Linear Pseudopolynomial Time Algorithm for Subset Sum*: [preprint](https://arxiv.org/abs/1610.04712). Important theoretical randomized pseudopolynomial comparator; not implemented or benchmarked here.
- Chan (2026), *A Deterministic Near-Linear Time Algorithm for Subset Sum*: [preprint](https://arxiv.org/abs/2601.01390). Relevant modern deterministic theoretical comparator; not implemented or benchmarked here.
- Bringmann and Wellnitz, *On Near-Linear-Time Algorithms for Dense Subset Sum*: [preprint](https://arxiv.org/abs/2010.09096). Density and number-theoretic structure matter to algorithm selection.
- Bryant (1986), *Graph-Based Algorithms for Boolean Function Manipulation*: [DOI](https://doi.org/10.1109/TC.1986.1676819). Canonical ROBDDs and Boolean apply are established mechanisms.
- Rudell (1993), *Dynamic Variable Ordering for Ordered Binary Decision Diagrams*: [bibliographic reference](https://refs.drheap.org/rudell1993dynamic/). Dynamic ordering is established prior art.
- [Boost.DynamicBitset](https://www.boost.org/library/latest/dynamic_bitset/): executed version 1.83 with tracked payload allocator in an independent dense DP.
- [Z3](https://github.com/Z3Prover/z3): executed 4.13.3.0 using exact integer equations and Boolean selection variables, 1s per-instance solver timeout, no equivalent memory limit.

The 17 frozen cases include exact positive and negative instances, integer boundaries, structured large values and tight caps. The independent dense kernel intentionally measures a simple DP rather than duplicating ASC preflight; out-of-range wins partly reflect that baseline difference. Comparisons among independently implemented algorithms are scoped to their completed exact decisions, and do not establish superiority across all problem distributions. Z3 answers 12 definitively and returns unknown on five; no speedup is computed against unknown. No direct comparison with modern near-linear theoretical algorithms or mature external BDD libraries was executed. Novelty assessment remains incomplete; no SOTA, priority or patentability claim is supported.
