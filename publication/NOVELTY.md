# Prior art and contribution challenge

Search date 14 December 2026. Targeted searches of publisher records, arXiv, authors’ papers and technical documentation. Keys resolve through references.bib. Searches included subset sum witness recovery, arithmetic progressions, pseudopolynomial algorithms, strided intervals, arithmetic automata, threshold BDDs, compressed set intersection, dynamic bitmap containers and sparse convolution. This is a focused review, with no claim to systematic completeness.

|Closest mechanism|Overlap|Surviving distinction and its limit|
|---|---|---|
|hs, ss|Partition a recipe and match complementary sums|Split is an interface with original-position semantics. No new meet-in-the-middle bound.|
|kx, bring, chan|Compute reachability through a target, including sumset algorithms|AA retains reusable sets for binary operations. No target-time advance.|
|dense|Progressions within structured sums|AA checks full coverage before replacing a bitmap by a progression. No additive-combinatorics theorem claimed.|
|bry, behle, cudd, syl|Canonical fixed-order Boolean DAGs, ordering, caching|A function of sum bits differs from feasibility on selection bits. The offset graph also differs from an ROBDD. No priority in interning or ordering.|
|roar, trie|Sparse/dense switching and compressed intersection|The unit of AA dispatch is an operand pair with potentially different numeric steps. No measured advantage over these structures.|
|automata, bw|Arithmetic relations, structured lattice projections|A bounded finite block certificate is a narrower construction. No novel projection complexity.|
|conv|Nonnegative convolution support gives sumsets|AA also exploits recipe concatenation or local closure. No new convolution bound.|

The strongest objection is that familiar components suffice to explain the design. What remains testable is the specific dispatcher, the derivation of its coordinate-dependent work, and the contrast between first computation and cached access in the released comparison. A matched ablation against plain arrays, a run container and fixed-step bitmaps is needed for attribution. CUDD and Sylvan here are adapters, not optimal implementations of all relevant operations. The Chan record was checked under its actual arXiv title. Journal years refer to issue dates. The manual describes concepts, not the tested CUDD revision.

## S1 amendment

The original-key publication bound describes this ordered table and its shortcuts. Its counting argument alone is elementary. The new empirical contribution is the joint comparison of dispatch, fixed wrappers and direct representations, including a common-coverage reversal and a changed-call regression. These data do not establish priority, general optimality or a new complexity class.
