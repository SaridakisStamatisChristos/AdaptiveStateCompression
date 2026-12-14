# Implementation map

Paths are relative to include/asc/detail/aa/research. verification.txt records all 26 original paths and SHA-256 values. The physical closure includes other templates. Only the public specialization is evaluated.

|Source and symbol|Decision or invariant|
|---|---|
|asc-x-r10/r104-word/stride_session.hpp, Session|Issue owner, reserve result vector, attempt common view for ≤64 items total and maximum recipe length >18. Otherwise build StrideEngine. Result caches Count.|
|r103/i_basis.hpp, i_view.hpp|Accept more than one certified block with ≤64 rows per block and work allowance 262144. Precompute pair overlaps for ≤8 inputs. Build original operands by self-intersection.|
|r104-word/stride_engine.hpp, build|Refuse >4096 items on this route. Let n count positives. Zero positives give {0}. With representable total and normalized span s below 2^20 use dense when n>18 or floor(s/64)+1 ≤ 2^n/2. For s<1024 populate 16-word inline storage then detect completeness. Otherwise test completeness first. Outside dense use sparse for n≤18, inline up to eight values. Else delegate.|
|r104-word/word_grid.hpp, rescale_word|Unsigned masked permutations. Ratio one is identity. Virtual bounded aligned progressions supply words on demand.|
|r104/hot_cache.hpp, cache.hpp|Ordered original table for 1–6 recipes and limit ≤65535. Compact or wide fallback. Hash collisions may displace derived keys. No eviction of live results.|
|r104/lifecycle.hpp|WitnessPlan indexes masks for ≤18 items with sufficient row budget. Otherwise try certification through 64 positions, then portfolio. SplitPlan tries combined certification for larger recipes fitting 64, two explicit sets under default 4096 values each, one small plus queries, or R9 split graphs. Append copies to a new session.|
|asc-x/src/algebra.hpp and convolution.hpp|Bounded pair enumeration or normalized transform if planned and pair cost exceeds 4N bit_width(N) or visit budget. Applies to eligible sparse pairs, not all session sums.|
|asc-x-r8/src/portfolio_r8.hpp|Build tests completeness then normalized dense. A block probe precedes sparse when safe and the cardinality bound exceeds the sparse budget or expected queries ≤64. Otherwise it can follow sparse. Last build route is offset DAG. Composition includes progression, shared basis products, concatenation, graph and explicit routes.|
|asc-x-r8/src/offset_dag_r8.hpp|Normalized translated parity graph. Default portfolio build ceilings include 2,000,000 nodes, 4,000,000 memo entries and 100,000,000 fuel. Counts are semantic values.|
|r103/i_product.hpp and asc-x-r8/src/product_sets_r8.hpp|Local mask boxes and disjoint fragment algebra. View conversion can allocate or refuse.|

For r103 and r104 rows the asc-x-r10 prefix is implicit. Each session defaults to 1024 live slots and expected query hint 256. The default values cap is 262144. Result publication follows computation. A derived view used as a further operand can require box materialization, graph conversion and snapshot restoration. Memory includes live results, input recipes, backing storage, shared basis, temporary copies and allocation overhead. Repeated cache clearing can exhaust capacity even for mathematically identical requests. The compact table size is not a bound on session memory.
