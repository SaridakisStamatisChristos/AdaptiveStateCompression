# Exact ROBDD sizes of structured subset-sum families

Scope: nonnegative integer subset-sum reachable sets, membership represented by a reduced ordered binary decision diagram (ROBDD) over exactly 64 output bits. Count *nonterminal* nodes only. This is a mathematical analysis of known ROBDD principles applied to these families; it is not a novelty or SOTA claim. The proofs concern final canonical diagrams, not the size or time of intermediate construction. All sums in the families below fit uint64. For a universe of `w` bits the same arguments replace 64 by `w`, provided the occupied positions fit.

## Lemma: counting residual functions

For a fixed variable order, reduce a Boolean decision tree by identifying equal nonconstant residual functions and suppressing tests whose two successors are equal. Each remaining test corresponds to a distinct residual function whose earliest essential variable is that test's variable. This follows inductively from Shannon decomposition: the two child residual functions determine the parent, and distinct reduced child pairs at the same variable give distinct functions. Thus a count by earliest essential variable is exact, with terminals excluded. This is the standard canonical ROBDD argument, not an ASC-specific invention.

## Theorem 1 — binary powers

Let `0 <= n <= 64` and `W={2^0,...,2^(n-1)}`. Each selection is a distinct binary pattern in bits 0 through n-1. The reachable set is the complete interval `[0,2^n-1]`, including the entire uint64 universe when n=64. Membership requires all remaining 64-n bits to be zero. The low n variables are inessential; each of the 64-n remaining variables has exactly one nonconstant residual function, namely that all remaining constrained bits are zero. Hence:

- `|R|=2^n`;
- `N=64-n` for LSB-first order (in fact every order).

The `2^64` cardinality is represented by the API's `full` flag, not a wrapped integer.

## Theorem 2 — bridge family

For `2 <= n <= 32`, let

`W_n={4^0,4^1,...,4^(n-1), 2^(2n-1)+1}`.

Let `b` be the bridge selection and `a_j` the ordinary selections. The bridge top bit `h=2n-1` is distinct from every even ordinary position. Adding its low 1 to `a_0` yields `(y_0,y_1)=(a_0,0)` when b=0, and `(1,0)` or `(0,1)` when b=1. There is no carry above bit 1. Consequently `y_h=b`, each even bit from 2 through 2n-2 is independent, each odd bit from 3 through 2n-3 is zero, and each bit above h is zero. All choices of the n+1 item bits map injectively into the output: read b from h, read a_0 from the low pair and b, and read the other ordinary bits directly. Even at n=32, no bit above 63 is set.

Thus `|R(W_n)|=2^(n+1)`.

Count nonterminal nodes in LSB-first order:

1. After testing `y_0` there are two distinct essential functions of `y_1`: when `y_0=0`, low second bit 0 requires b=0 and low second bit 1 requires b=1; when `y_0=1`, second bit 0 permits either b and second bit 1 rejects. These are distinct, and `y_0` is essential. So the low two positions contribute 3 nodes.
2. There are exactly three nonrejecting residual functions after these positions: the top bit must be 0, must be 1, or is free. Their middle even variables are inessential. At each of the n-2 middle odd positions, all three residuals require zero and have distinct nonzero continuations, distinguished by the top bit. This contributes `3(n-2)` nodes. For n=2 this term is empty.
3. The top position contributes two nodes, requiring top bit 0 or 1. The free-top residual skips it. Both constrained top nodes share the same accepting high-zero suffix.
4. The `64-2n` bits above the top position contribute exactly one shared zero-test node each.

By the residual-function lemma no other nodes occur and none of those counted are equal. Summing gives `N=3+3(n-2)+2+64-2n=n+63`.

## Theorem 3 — separated correlated bits: exponential lower bound and ordering remedy

For `1 <= m <= 32`, let `P_m={2^j+2^(m+j):0<=j<m}`. The two m-bit blocks of any sum are identical (no carries), and higher bits are zero. Hence `|R|=2^m`.

With LSB-first order, all m low bits occur before any of their high-bit counterparts. At low bit j, the `2^j` possible assignments to the previously examined bits yield distinct residual functions, since those assignments impose different later equality constraints. Each residual still depends on the next low bit. Therefore the low block contributes `sum_{j=0}^{m-1}2^j=2^m-1` nodes.

At high bit m+j, every surviving prefix fixes one of `2^(m-j)` possible strings for the remaining high bits. Each distinct nonconstant residual function accepts exactly its fixed high string and the common all-zero suffix. All have that bit essential; the high block contributes `sum_{j=0}^{m-1}2^(m-j)=2^(m+1)-2` nodes. Above the two blocks there are `64-2m` shared zero-test nodes. Thus:

`N_LSB=3*2^m-3+64-2m`.

In the interleaved order `0,m,1,m+1,...,m-1,2m-1`, followed by the higher bits in increasing order, every equality pair contributes exactly three nonterminal nodes: test its first bit, then one of two tests requiring the matching second bit. Both matching branches share the suffix containing the remaining pairs. All these nodes are distinct and essential by the residual-function lemma. Thus:

`N_interleaved=3m+(64-2m)=64+m`.

This family proves that **no general polynomial-size guarantee in the number of items holds for the fixed LSB-first representation as bit width grows** (take width `w=2m`). The result does not establish a lower bound for all variable orders or all exact representations. In the fixed 64-bit implementation m is bounded at 32. The interleaved formula is for the prescribed order, not a claim that the heuristic optimizer always finds it. Arithmetic composition continues to use LSB-first order.

## Executed finite qualification

`tests/v15_diagram.cpp` checks all 31 legal bridge sizes and all 65 binary-power sizes, plus paired m=1..12 and prescribed-order changes for m=1..8. Positive samples, independent bit predicates, exhaustive small domains, exact cardinality and node counts are checked. The proof does not rely on these finite tests. `benchmarks/v15_symbolic.cpp` measures structured and unstructured cases, including memory and resource-limited outcomes. Its explicit MITM comparator is independently implemented. The numerical results are local measurements, not general time bounds or external BDD-library comparisons.
