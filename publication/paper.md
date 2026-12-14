---
abstract: |
  A reachable sum can be the answer to one query or an element of a set used in many later operations. These uses put different demands on a representation. We study ASC-X AA, a C++20 implementation that retains finite sets of unsigned 64-bit sums. Its dispatcher can change the coordinate grid of a bitmap, defer a Boolean operation on a certified product, or reuse the input recipes to construct a sumset. We derive the conditions under which these choices preserve membership and cardinality, and bound the work of matching two different grids. A separate GCC replay on grids of steps 3, 5 and 7 finds median first-call time ratios of 1.97 to 3.31 in favor of AA over its word-grid predecessor for three Boolean operations. Across three native runs, 26 of 28 family--operation cells per comparison have a fully paired native policy. In the repaired Clang run, AA was faster on 42 of 52 first compositions and 51 of 52 changed-operand cells across CUDD and Sylvan adapters. Both adapters were faster in every cell when alternating two warmed pairs. For that sequence, geometric mean native-to-AA time ratios were 0.878 and 0.728 under Clang versus 1.206 and 1.532 under GCC. On five new families with fixed policies and one host, AA won 34 of 40 Clang first compositions against the diagram adapters and lost all 40 mixed comparisons. A unit-step bitmap beat AA on 15 of 16 comparable Clang first compositions. We give a tight bound on result publications for original operands and show how cache clearing defeats reuse. These findings do not improve worst-case subset-sum complexity.
author:
- Stamatis-Christos Saridakis
bibliography:
- references.bib
date: 14 December 2026
title: "**Adaptive State Compression: An Exact Adaptive Representation Framework for Reachability and Set Algebra**"
---

# Introduction

Consider two lists of weights $(2,4)$ and $(3,6)$. Their reachable sets are $\{0,2,4,6\}$ and $\{0,3,6,9\}$. An intersection algorithm need only examine multiples of six. A union must retain both two and three. For addition one can instead compute reachability on four positions. Even this small example has three useful coordinate systems. Choosing one representation at input time can impose unnecessary work on a later operation.

The distinction also matters for measurement. If a client repeatedly requests the same intersection, it may receive the identifier of an existing result. Timing these requests answers a different question from timing the first intersection. If a client reads a count, it may read a field that another system recomputes from a graph. A comparison is informative only when the work charged to each phase is visible.

We investigate two questions. Under what checkable conditions may a session change representations without losing a reachable value or inventing one? How does the relative cost of first composition, changing one operand, and reusing a result vary across the archived builds? The first answer is a collection of local correctness arguments, including a work bound for intersecting grids and a closure condition for product addition. The second is a reconstruction of every recorded policy, with explicit denominators and missing cells. We then test the archived interpretation on new inputs using fixed comparators, direct representations and targeted removals. The results characterize this integration of existing ideas. There is no claim of priority for the component algorithms.

# Prior work and problem boundaries

Meet-in-the-middle methods partition choices and match complementary sums [@hs; @ss]. A successful match can supply a witness. Target-bounded algorithms exploit a different parameter, the numeric target, and can compute many reachable values together [@kx; @bring; @chan]. Dense instances admit additional arithmetic structure [@dense]. AA must also represent sets produced by operations such as difference, which can remove zero and thus destroy the interpretation as unconstrained subset sums. We compare neither target-decision running times nor theoretical bounds against those algorithms.

A sorted array, bitmap or run can encode the same integer set. Roaring mixes container types [@roar], and compressed tries can adapt intersection work to the inputs [@trie]. In AA a bit position may mean a different integer in each operand. Its dispatcher must account for the relationship between the steps as well as density. Arithmetic automata [@automata] and short generating functions for lattice-point projections [@bw] provide other ways of exploiting structure. The fixed-dimensional hypotheses of the latter do not follow from a bound on the width of one sum. A sumset is the support of a nonnegative convolution, connecting the sparse route to output-sensitive convolution research [@conv]. AA's bounded transform does not inherit the complexity of those algorithms.

Ordered binary decision diagrams (BDDs) identify identical Boolean residuals under a fixed order [@bry]. A threshold diagram over item decisions [@behle] represents different variables from a diagram over the bits of a reachable sum. The latter counts distinct values. CUDD [@cudd] and Sylvan [@syl] supply general diagram operations. The experimental adapters add arithmetic, ownership and cache policies of their own. The historical ASC solver includes a reduced ordered BDD (ROBDD). AA's offset graph instead factors translations from parity subproblems. Treating the two graphs as interchangeable would give incorrect size predictions.

# Semantics of a session

Let $M=2^{64}-1$, $\mathcal U=[0,M]\cap\mathbb Z$, and let $X$ be a list of elements of $\mathcal U$. Define $$\mathcal R(X)=\left\{\sum_{i\in I}X_i:I\subseteq\{1,\ldots,|X|\}\right\}\cap\mathcal U,
 \qquad A\mathbin{\oplus}B=\{a+b:a\in A,b\in B\}\cap\mathcal U.$$ Addition inside braces is over integers. Boolean operations are ordinary union, intersection and ordered difference. A successful query tests membership. Cardinality counts distinct values, with a separate full-domain flag for $2^{64}$. The empty recipe represents $\{0\}$, whereas a self-difference represents $\varnothing$. A resource exception yields no mathematical conclusion. A timeout is a measurement outcome. An invalid handle violates a precondition.

<div class="prop">

**Proposition 1** (Recipe composition). *For concatenation $X\Vert Y$, $\mathcal R(X\Vert Y)=\mathcal R(X)\mathbin{\oplus}\mathcal R(Y)$. In particular, appending $x$ updates $A$ to $A\cup(A\mathbin{\oplus}\{x\})$.*

</div>

*Proof.* Restrict a selection to its two ranges of indices. Both partial sums lie in $\mathcal U$ whenever their total does, by nonnegativity. Conversely two choices in distinct ranges concatenate to a valid selection whenever their total fits. The two choices for a singleton give the update.$\square$

This argument also permits two copies of one recipe in a sum. Identifying their positions would lose results. It fails for signed extensions if an excessive prefix can later be reduced. At each step equal partial sums can share one witness because all future positions are disjoint from the prefix.

# Representation and execution

![Session dispatch. The three miss routes are tried in vertical priority order. A successful route publishes one result. A failed bounded attempt can fall through where the implementation catches its resource exception.](dispatch.pdf){width=".94\\linewidth"}

## Building the operands

The public type selects `Session<true,true,true>`. A session attempts a common block view when the combined length is at most 64 and some recipe has more than 18 positions. The view requires multiple certified blocks. Without it, the stride engine processes each recipe. Let $n$ count positive weights, $g$ be their gcd and $s$ their total divided by $g$ when the total fits. The all-zero case returns $\{0\}$. Overflow precludes the dense route. Otherwise the dense test is $$s<2^{20}\quad\text{and}\quad
 (n>18\ \text{or}\ \lfloor s/64\rfloor+1\le 2^{n-1}).$$ This is a storage heuristic. A span below 1024 fits sixteen inline words. For these small spans the implementation tests fullness after constructing the bitmap. For larger eligible spans it first tests progression completeness. On a sorted normalized prefix covering $[0,h]$, the translated interval touches that prefix exactly when the next positive weight is at most $h+1$. If it is larger, no subsequent weight can fill the gap at $h+1$.

A bitmap shift visits words downwards, so each translated bit reads the previous state. If the dense test fails and $n\le18$, a sorted sparse construction is used. At most eight values fit inline. Larger sparse storage can use radix or hash lookup. The remaining cases enter a portfolio with progression, dense, block, sparse and offset-graph routes. Eligibility depends on the span, an upper bound on the number of subsets and configured work limits. Failure of a structural test does not certify nonmembership.

## Composition and publication

The following pseudocode abstracts the control flow of `compose` and `miss` in `stride_session.hpp`. The operation is part of every cache key.

> <div class="tabbing">
>
> **Compose**$(a,b,o)$\
> Validate both owners, live identifiers and operation.\
> If $a=b$ and $o\in\{\cup,\cap\}$, return $a$.\
> Return the cached handle on an exact key hit.\
> On a miss require a free live slot.\
> If both are recipes and a common view exists, evaluate the view.\
> Else if both are recipes, $o=\oplus$ and combined length $\le4096$:\
> Try building their concatenation, using stack storage through 64 items.\
> On a caught graph or algebra resource exception, continue below.\
> If still unresolved, use the engines directly when both are numeric,\
> otherwise convert both operands and compose numerically.\
> Append the completed result and its count, cache its identifier, return it.
>
> </div>

The ordered cache for at most six original operands and a capacity through 65535 stores a result identifier plus one at $36o+6a+b$. The reversed slot is populated only for commutative operations. Other paths canonicalize commutative keys and use compact or wide entries. A derived hash slot stores the key as well as the result code. Replacement can force recomputation, but a hash match alone cannot authorize reuse. Clearing the cache preserves all live handles. Repeated eviction can therefore exhaust the default 1024 live slots even if the number of distinct mathematical sets is small.

## Changing bitmap coordinates

Write $A=\{ai:x_i=1\}$ and $B=\{bj:y_j=1\}$ for positive steps and zero-extended bit arrays of $L,R$ words. A bounded aligned progression can supply the same words by masking the endpoints. With equal steps the implementation combines corresponding words and counts set bits. Compatible progressions may instead use interval endpoints. A difference that cuts a hole cannot be returned as one progression.

<div class="prop">

**Proposition 2** (Intersection work on different grids). *Suppose $L,R>0$. Put $d=\gcd(a,b)$, $u=b/d$, $v=a/d$ and $$K=\min\left(\left\lfloor(64L-1)/u\right\rfloor,
             \left\lfloor(64R-1)/v\right\rfloor\right).$$ In the general stride branch, if $au\le M$, intersection takes $K+1$ candidate tests and $\lceil(K+1)/64\rceil$ output words of logical extent. Difference takes an additional $L$ word copies and retains the left grid. If $au>M$, only zero can be shared.*

</div>

*Proof.* The equation $ai=bj$ reduces to $vi=uj$ with coprime $u,v$. Its nonnegative solutions are exactly $(uk,vk)$. The physical extents give the stated limit. Intersection bit $k$ is $x_{uk}\land y_{vk}$. Difference clears exactly those matching left positions. The least positive common value is $au$, proving the last assertion.$\square$

Empty physical inputs use the corresponding set identities. The bound counts zero padding, not just occupied points. Inline allocation can exceed the logical extent. For union the general route scatters occupied indices to $i(a/d)$ and $j(b/d)$ if the highest resulting coordinate is below $2^{20}$. The two maps agree on common values. Counting after OR avoids double counting.

There is a separate word route when the larger step is $r=2^h$ times the smaller, $r\le64$, and the target extent fits. Union uses the finer grid, intersection the coarser one and difference the left grid. Dilation deposits bit $t$ at $rt$ and gathering selects every $r$th bit. In the factor-two deposit, after mask stage $s=16,8,4,2,1$ a source bit $t<32$ occupies $2s\lfloor t/s\rfloor+(t\bmod s)$. Splitting each preceding group into two halves and shifting the upper half proves this by induction. At $s=1$ the position is $2t$. Reversing the stages extracts even positions. Iterating $h$ times on $64/r$ lanes proves the word mapping. Gathering loses off-grid points and is valid only where those points cannot affect the requested output.

## Certified products

A block builder sorts by binary valuation, the number of trailing zero bits. At a cut before valuation $v$, every later sum is divisible by $2^v$. The builder accepts a block if its distinct sums have distinct residues modulo $2^v$, using full values at the last cut. The common view requires a fitting total, at most 64 local values per block and a bounded construction budget.

<div class="prop">

**Proposition 3** (Product decoding and addition). *Under these checks, a tuple of block values is uniquely determined by its sum. If both operands are boxes on the common basis, intersection is coordinatewise. Their sum is a box of local sumsets whenever every local sum is present in its basis.*

</div>

*Proof.* Read the first residue, find the unique local value and subtract it. Induction decodes every coordinate. Conversely each tuple uses disjoint positions and its total fits. Equality of represented values thus means equality of tuples. For addition, projecting a pair of tuples produces a local sum at every coordinate. In the reverse direction choose a realizing pair independently at every coordinate. Closure puts the resulting tuple inside the certified product, so its total fits.$\square$

As a two-coordinate illustration of the identity, $\{1,8\}$ and $\{2,16\}$ as recipes allow local choices $\{0,1,2,3\}$ and $\{0,8,16,24\}$ when grouped by base-eight digit. These short recipes take the numeric route in AA. Addition gives sixteen distinct values. The union of the two reachable sets has only seven. Taking products of coordinate unions would give nine, adding spurious combinations such as $1+16$. AA retains whole-box predicates for Boolean views. It multiplies local overlap sizes to obtain the intersection count and uses inclusion--exclusion in wide arithmetic for union. It precomputes overlaps for at most eight inputs. Closed sums can retain a single box. A failed closure check delegates to the portfolio. Subsequent use of a view as a derived operand can force materialization into disjoint boxes and conversion to a graph.

## Sparse and graph fallback

A sorted merge suffices for explicit Boolean algebra. For eligible sparse sums the dispatch compares pair work with a normalized transform cost and a visit budget. After subtracting minima and dividing differences by their common gcd, multiply the two indicator polynomials. Zero-padding beyond the sum of degrees prevents cyclic overlap. Each coefficient is at most the smaller input cardinality, checked below the prime $998244353$. A power-of-two transform through $2^{23}$ is supported by its multiplicative group. The default point budget is $2^{20}$. Nonzero coefficients therefore give exactly the support before restoring coordinates and clipping. The alternative is bounded pair enumeration.

The offset graph represents a reference as a translation of a normalized set. Its terminals denote $\varnothing$ and $\{0\}$. Nonterminals combine even and odd quotient sets $L,H$ as $2L\cup(2H+1)$. Subtracting a minimum $2q$ reduces both quotient offsets by $q$. For $2q+1$ the old even class becomes odd with offset reduced by $q+1$, and the old odd class becomes even with offset reduced by $q$. Interning the normalized pair shares translations. Disjoint parity makes counts additive.

For a sum after removing both minima let $B$ be the remaining bound. Write the two input parities as $i,j$ and $i+j=2c+p$, $p\in\{0,1\}$. The output quotient equals the sum of child values plus $c$. Recurse with bound $\lfloor(B-p)/2\rfloor-c$, omitting negative cases, translate by $c$, and union branches of the same parity. The identity follows by expanding $(2x+i)+(2y+j)$. Induction on remaining width with singleton clipping proves the recurrence. The bound belongs in the memo key. Ordinary Boolean operations split independently by parity. This argument concerns successful graph operations, not the availability of enough nodes or fuel.

## Provenance and cost

Original recipes can index one mask per sum, use a certified decoder or rebuild through a portfolio. A split can partition a concatenated witness, scan two explicit sets monotonically, probe the larger from the smaller, or use split graphs. Append returns a fresh session. The implementation rejects derived identifiers for these provenance operations. Explicit enumeration defaults to a cap of 262144 values and may also encounter structural limits.

In a 64-bit word model, normalized dense construction takes $O(n(1+\lfloor s/64\rfloor))$ word updates after scanning the recipe, with linear space in the word extent. Sparse Boolean merge takes linear time in the two list lengths. Pair addition can visit their product before sorting. A transform of length $N$ costs $O(N\log N)$ field operations and $O(N)$ workspace. A closed box sum with local cardinalities $p_i,q_i$ tests at most $\sum_i p_i q_i$ pairs with a local lookup per pair. Its masks occupy one word per block in logical extent, apart from the shared basis. Fragments and graph intermediates can grow rapidly. Total session space includes live results, shared objects and conversion buffers. Constant-time identifier lookup and stored counts give no bound on the cost already paid.

For comparison, in width $w\ge2m$ the recipe $2^j+2^{m+j}$ for $0\le j<m$ gives identical low and high blocks. An ordinary ROBDD without complemented edges in low-first order requires $2^m-1$ low tests, since each prefix fixes a different future obligation. The high tests require $2^m+2^{m-1}+\cdots+2$ residuals, plus $w-2m$ shared zero tests. Interleaving matching bits costs three tests per pair plus that suffix. Exponential growth in the first order as width increases is a statement about that representation only. The same sums form a single progression of step $1+2^m$. This example explains why diagram size in the older solver cannot predict AA cost.

## How often does dispatch pay for a transition?

<div class="prop">

**Proposition 4** (Original pairs within a cache epoch). *Consider an ordered-cache session with $1\le n\le6$ originals and limit $H\le65535$. Restrict requests to these originals. Within a period between cache clears, successful requests publish at most $$D(n)=2\binom{n}{2}+n(n+1)/2+n^2=(5n^2-n)/2$$ new results. This is tight with sufficient slots. In $q$ calls spanning $e$ such periods the number of publications is at most $\min(q,eD(n),H-n)$.*

</div>

*Proof.* Union and intersection of identical handles return immediately. Each of the remaining unordered pairs for either operation fills both orientations on its first success. Addition also caches the diagonal. Difference uses every ordered pair. Original slots cannot evict each other. Each first success appends exactly one result, irrespective of equality of represented sets. Summing by period and applying the capacity check gives the bound. Taking every recipe equal to $(1)$ realizes every key, since all four operations then produce small sets. Exhaust the keys in each period with sufficient capacity.$\square$

This distinguishes the cost of selecting a route from that of executing it. For a successful original-only trace let $J$ index publications. Charge $T_j$ for all representation work on miss $j$, including failed attempts followed by fallback, conversion, counting and construction. Let $V$ be the cost of relocating existing storage during vector growth. Excluding initialization and clears, total work is $$\Theta(q)+O\left(V+\sum_{j\in J}(1+T_j)\right).$$ Indeed, validation and the ordered probes take bounded word work. Only a miss enters construction. For example, an eligible concatenation scans at most $m$ combined weights to copy them and another $m$ to select a numeric route. A tiny bitmap then takes $O(mB+B)$ word work for $B$ normalized words. A caught build failure leading to fallback also pays for the subsequent composition. The cost of converting a derived view includes materialization, graph construction, snapshot and restoration, each charged on every actual conversion. Derived keys can collide, so the bound $eD(n)$ does not extend to such traces.

For one fixed original key with no clears, construction occurs at most once. With two copies of $(1)$, asking for their union and clearing after each request fills 1022 result slots at default capacity. The next request refuses although the answer is always $\{0,1\}$. A direct test reproduced this trace and all six values of $D(n)$ over two periods. Cache invalidation can raise retained slot use linearly even when the answer size is constant.

# Experimental reconstruction

## Data and controls

We analyze three GitHub Actions runs (Table 1). We verified all 70 native ZIP digests against the artifact records, checked internal hashes, and compared the 26 installed implementation headers with the original Git blobs. Two additional archives record SDK checks. Integration and publication logs establish release provenance separately from the benchmark. The native runs used the reference checkout, with a header overlay for the two later runs. Their timings predate the final tag.

<div id="tab:runs">

| Run | Actions ID  | Shards | Exact | Resource | Timeout | Fail | Total |
|:----|:------------|-------:|------:|---------:|--------:|-----:|------:|
| O   | 49130744904 |     14 |  3699 |       99 |     108 |    0 |  3906 |
| E   | 49159438604 |     28 |  7392 |      195 |     222 |    3 |  7812 |
| R   | 49163434037 |     28 |  7398 |      197 |     216 |    1 |  7812 |

: Full observations, including historical controls. Fail denotes an execution failure. Smoke rows are separate.

</div>

Each shard fixes one family, C++ compiler and library. O uses GCC and seeds 48601, 48607 and 48611. E and R use GCC and Clang with seeds 69203, 69209 and 69217. R revises failure accounting on the same inputs. Each seed has three repetitions and four operations. Smoke seeds 48600 and 69200 are excluded from ratios. Per-shard pseudorandom order, including policy order, was reconstructed from seed 486121. The harness launches a separate process per policy with a 512 MiB address-space limit and a 15 second timeout. The time limit includes verification. The recorded drivers are GCC 13.3.0 and Clang 18.1.3. The CUDD build uses a static C library and an optimized C++20 adapter. The Sylvan build uses CMake Release with pinned Lace. Compiler labels refer to the adapter toolchain, not every linked object.

Each case has three recipes. The first six families contain nine positions per recipe: small integers in $[1,128]$ (F0), random 60-bit values (F1), random 64-bit values (F2), paired bits with side-dependent perturbations (F3), repeated shifted triples (F4), and a mixture of small and near-maximum values (F5). F6 uses $d=19+(s\bmod 3)$ base-eight positions for seed $s$. At each position the first recipe supplies digit one and the other recipes supply two and three in seed-dependent order. The first two sets have only zero in common. Their union, intersection, difference and sum have sizes $2^{d+1}-1,1,2^d-1,4^d$, respectively. There are four carry-free choices per digit for the sum.

CUDD policies include carry arithmetic with uncached, map, direct and packed variants, plus fused and unfused relations for addition. Sylvan policies include one and four workers and three cache variants. Both packed adapters use the project's own packed cache. Historical internal controls enter the inventory only. AA is measured separately in each library shard. Accordingly the two libraries' AA denominators need not agree.

## What the timers include

Setup includes manager initialization where applicable and three operand builds. First composition uses operands $(0,1)$. Next the harness measures 32 calls on the same pair, followed by one call on $(0,2)$. It times a single count, an average over 4096 counts and a batch of 256 membership probes on the first result. Finally it touches both pairs and issues 32 requests chosen by a fixed binary sequence. We call this last phase *mixed* to match the archive. The operation never changes within that sequence. We also compute a cold proxy by adding setup and first times within each row. This excludes launch and oracle creation. Peak resident set size (RSS) is sampled after checks and includes the oracle and runtime.

The original verifier checks count, explicit positives where feasible, sampled queries and a batch total. Repeated and mixed checks apply to retained outputs, not a trace of every intermediate call. We independently rebuilt the public AA cases with GCC 14.2, using widened integer enumeration and ordered sets for F0--F5 and digit counts plus sampled queries for F6. All 448 combinations of family, seed including smoke, operation and right side passed. The first-result counts agree with all 18,489 exact full observations and 2,055 exact smoke observations. This corroborates stored counts, not every historical membership response. The local harness shares the input specification and shuffle convention. Additional frozen tests completed 107,328 progression/bitmap cases and 19,203 derived-chain and overflow cases.

## Estimand and coverage

For each run, compiler and adapter, a cell $c$ is one family and operation. Keep native policies $P_c$ with nine exact pairs. For metric $t$ and paired index $i$ define $$q_c=\min_{p\in P_c}\operatorname{median}_{i=1}^{9}
 \frac{t_{cpi}}{t_{c,\mathrm{AA},i}},\qquad
 G=\exp\left(\frac{1}{|C|}\sum_{c\in C}\log q_c\right),
 \quad C=\{c:P_c\ne\varnothing\}.$$ Thus $q_c>1$ favors AA for a time metric. The policy can change by metric and cell. This is a retrospective native envelope with selection and evaluation on the same observations. It is not a deployable policy. The median of ratios need not equal a ratio of medians. A second implementation recomputed the 2,600 available metric cells and 100 aggregate ratios.

All 2,520 full AA observations completed exactly under the harness. In every cohort $|C|=26$ of 28. F1 union and addition lacked complete native coverage. No penalty was substituted. Four execution failures involved the Clang four-worker Sylvan addition on F1, three in E and one in R. The process returned zero without a valid result row. The cause remains unresolved. R passed its revised CI audit despite the missing evidence. Resource reports and timeouts also exclude individual policies in otherwise comparable cells.

# Results

In the repaired Clang run, AA had lower aggregate time for seven of nine timing metrics against each adapter and lower whole-process peak RSS. The two timing disadvantages were repeated and mixed requests. These ten measures overlap: setup contributes to the cold proxy, and both count tests read the same stored field. Counting favorable metrics cannot predict total application time. Tables 2 and 3 distinguish the individual phases.

<div id="tab:warm">

| Run | Build | Adapter | Repeated $G$ | Wins | Mixed $G$ | Wins |
|:----|:------|:--------|-------------:|-----:|----------:|-----:|
| O   | GCC   | CUDD    |       1.2452 |   26 |    1.3789 |   26 |
| O   | GCC   | Sylvan  |       1.6629 |   26 |    1.5075 |   26 |
| E   | GCC   | CUDD    |       1.2225 |   26 |    1.3225 |   26 |
| E   | GCC   | Sylvan  |       1.5732 |   26 |    1.4719 |   26 |
| E   | Clang | CUDD    |       0.7176 |    2 |    0.8339 |    0 |
| E   | Clang | Sylvan  |       0.8255 |    3 |    0.7813 |    0 |
| R   | GCC   | CUDD    |       1.3417 |   26 |    1.2060 |   23 |
| R   | GCC   | Sylvan  |       1.6917 |   26 |    1.5319 |   26 |
| R   | Clang | CUDD    |       0.7430 |    1 |    0.8777 |    0 |
| R   | Clang | Sylvan  |       0.8324 |    2 |    0.7282 |    0 |

: Repeated and mixed time ratios. Counts are strict AA wins out of 26. The R Clang CUDD repeated comparison has one tie. All other nonwins in this table are losses.

</div>

The clearest reversal occurs after both keys are warm. In E the GCC comparison favors AA in all 52 mixed cells across the two adapters. In R it favors AA in 49. The three losses are F0 union, intersection and difference against CUDD, with ratios 0.428, 0.396 and 0.425. The Clang comparison favors the adapters in every mixed cell in both runs. Repeated calls under Clang show a similar aggregate disadvantage, with a few exceptions (Figure 1).

![Each point is one available cell. Diamonds show geometric means. The logarithmic axis separates ratios favoring the native adapter (left of one) from ratios favoring AA (right). Vertical displacement within rows separates ordered points.](latency.pdf){#fig:latency width=".98\\linewidth"}

These differences concern short calls. In R, taking the median across 26 cell medians for the CUDD comparison, mixed requests cost 6.56 ns for AA and 9.41 ns for the selected adapters under GCC. The corresponding Clang values are 9.72 and 8.64 ns. For a paired estimate, we subtract the selected native time from AA time within each repetition, take the median within each cell, then the median across cells. This gives Clang mixed penalties of 1.19 ns against CUDD and 2.94 ns against Sylvan. The corresponding repeated penalties are 2.84 and 2.31 ns. Small changes in generated code or timer overhead could matter at this scale. Fixing the native policy to packed caching throughout R gives mixed geometric means of 1.207 and 1.532 under GCC, 0.878 and 0.728 under Clang, in CUDD and Sylvan order. Thus the qualitative reversal survives this policy restriction. Repeated magnitudes are more sensitive: the GCC Sylvan ratio rises from 1.692 to 2.483 against packed alone.

<div id="tab:rest">

| Metric            | GCC CUDD | GCC Sylvan |  Clang CUDD | Clang Sylvan |
|:------------------|---------:|-----------:|------------:|-------------:|
| Setup             |   267.19 |    1494.23 | 289.16 (26) | 1397.37 (26) |
| Setup plus first  |   243.65 |    1189.68 | 238.69 (26) | 1018.30 (26) |
| First composition |     4.27 |      10.79 |   4.33 (19) |    6.74 (23) |
| Changed operand   |    13.82 |      20.96 |  18.15 (25) |   25.26 (26) |
| Repeated pair     |    1.342 |      1.692 |   0.743 (1) |    0.832 (2) |
| Mixed pairs       |    1.206 |      1.532 |   0.878 (0) |    0.728 (0) |
| Membership batch  |    15.55 |      15.20 |   8.79 (26) |    9.27 (26) |
| Single count      |   685.19 |    1001.57 | 329.23 (26) |  750.87 (26) |
| Batched count     |    20906 |      19858 |  18061 (26) |   23694 (26) |
| Peak RSS          |    1.916 |      1.907 |  1.903 (26) |   1.903 (26) |

: Run R. Geometric means of native cost divided by AA cost over 26 comparable cells per column. Parentheses give strict AA wins under Clang. Each metric selects its own policy. RSS measures whole-process space.

</div>

Setup dominates the cold proxy (Table 3). The first operation alone is far less uniform. For GCC CUDD, AA wins 18 of 26 first calls, with a ratio range of 0.364 to 3336.17 and a median of 1.624. F3 addition contributes the upper extreme. Its AA and native marginal medians are 108.45 and 353153 microseconds. The geometric mean of 4.27 should not be read as a typical first-call gain. For Clang CUDD, AA wins 19 first calls and the minimum ratio falls to 0.217. Changing the right operand favors AA in 25, 25, 25 and 26 cells in column order.

The large count ratios reflect an interface asymmetry. AA stores cardinality when publishing a result. The adapters compute counts from the diagram, with traversal work that can recur on each request. Charging publication and readout separately exposes this choice. Caching the same scalar in each adapter would test a different question. Likewise, the RSS ratios describe processes that coexist with verification data. They cannot establish the storage cost per represented value.

## Which paths were measured?

Rebuilding each native input with the frozen selection rules exposes a gap. F0 produces inline bitmaps of step one. F4 produces inline bitmaps with steps 1, 2 and 4. F1, F2, F3 and F5 use sparse operands, and F6 admits a common view. Thus the original Boolean pairs do not exercise the arbitrary-ratio branch of Proposition 2. Their timings cannot substantiate a speed claim for it.

We therefore replayed the preserved stride pilot separately on a Linux x86-64 runner reporting an AMD EPYC 9V74, using GCC 14.2 at `-O3 -DNDEBUG`. This secondary analysis reuses the pilot's eight seeds 48321--48328. Its family labels are local to the pilot. Each of six families has four operations, five repetitions and four shuffled policies (P, R, Z and AA). All 3840 rows passed the pilot oracle. This harness uses one process and longer 4096-call repeat batches. Its times are never pooled with the native study.

The designated pilot family 5 uses nine weights per recipe, each a random integer in $[1,96]$ scaled by 3, 5 or 7. A replay of the generator confirmed these exact gcds and the inline bitmap route for all eight triples. Z tests occupied values against the other set for intersection and difference and divides numeric values by the common step for union. AA uses the common-index scan and precomputed scatter multipliers. Table 4 compares these implementations. Addition takes the recipe route and provides a useful control.

<div id="tab:pilot">

| Operation    | AA first | Z first | First ratio | Changed ratio | Setup plus first |
|:-------------|---------:|--------:|------------:|--------------:|-----------------:|
| Union        |   1011.5 |    3380 |       3.309 |         3.835 |            2.316 |
| Intersection |      435 |    1077 |       2.537 |         3.122 |            1.588 |
| Difference   |      536 |  1106.5 |       1.966 |         2.792 |            1.435 |
| Addition     |   1106.5 |  1146.5 |       1.018 |         0.991 |            1.007 |

: Secondary pilot only. Each ratio is the median of 40 paired Z/AA times. Absolute columns are marginal medians in nanoseconds. Changed uses steps 3 and 7 instead of 3 and 5.

</div>

AA took less time on all 40 first calls for each of the three Boolean operations in this family. This pattern is specific. Across the other five families the 20 first-call median ratios range from 0.971 to 1.121. Even on the designated family, the difference membership batch favors Z (ratio 0.949). The pilot was selected after identifying the coverage gap, reuses historical seeds and lacks a second local compiler. It supports a narrow implementation comparison, not attribution to one instruction or a claim about unseen grids.

# Matched replication on new inputs

The archived reversal could reflect different hosts, the choice of policy or the short batches. We asked whether it would persist on one host with fixed policies and longer batches. We also asked when a client could use a single conventional representation. We fixed the design before collecting new timings and kept this study (S1) separate from the archive.

## Design and verification

We compiled the same translation unit with GCC 14.2 and Clang 19.1.7 from the Zig distribution, using GNU C++20, `-O3`, `-DNDEBUG`, generic x86-64 tuning, system libstdc++ and identical C archives. Both executables ran on logical CPU 2 of one Linux environment reporting an AMD EPYC 9V74. A fresh process had a 1 GiB address-space limit and a 12 second deadline. We shuffled blocks and policies with seed 381415. Compiler pairs ran consecutively, with each compiler first in 1494 pairs. We fixed the packed carry adapter for CUDD and packed one-worker Sylvan. No fastest-policy selection enters S1.

We used six new seeds, 827401 through 827406, three repetitions and all four operations. For A and B the three recipes have nine weights each. One weight is the grid step and eight multiply it by integers from 2 through 96. A uses steps $(11,13,17)$ and B uses $(3,24,96)$. C has five coefficients in $[1,63]$ and four more scaled by 4096. D adds a perturbation in $[0,6]$ to each of nine small multiples of 113. In E, each of ten or eleven base-16 digits independently admits $\{0,1,2\}$ on the left, $\{0,3\}$ on the first right and $\{0,4\}$ on the second. Two identical weights give the ternary choice. E has only two distinct digit lengths. These designed inputs were withheld from the archived comparisons. They are deliberately sensitive to the routes under study.

A sorted vector merges shifted copies and a unit-step bitmap uses descending shift and OR. Both compute sums by applying the right recipe to the left set, store counts and memoize by right index for a fixed left operand and operation. This specialization removes general handle checks. The vector refuses beyond $2^{20}$ values and the bitmap at extent above $2^{22}$ bits. Warm loops use 4096 calls. Membership still covers 256 probes. Each ratio is the median of 18 paired time ratios within one family and operation. We take an equal-weight geometric mean over complete cells. The cold proxy adds setup and first before division.

Across all controls and probes, 5796 of 5976 processes passed the harness checks. In E the bitmap refused all 144 requests and the vector refused all 36 additions. No process timed out or failed. For A--D we checked every expected value and cardinality, which together imply equality for a set with accurate count. For E the intersection contains only zero and the sum has $6^d$ elements for $d$ digits, since digit choices do not carry. We checked cardinalities and sampled membership. An independent calculation enumerated masks for A--D and checked both E alphabets and the digit formulas. This checks expected counts and reported first counts. It cannot certify every query on E.

<div id="tab:matched">

| Build | Control | $W/N$ |   Cold |  First | Changed | Repeat | Mixed |  Probe |
|:------|:--------|------:|-------:|-------:|--------:|-------:|------:|-------:|
| GCC   | CUDD    | 18/20 | 159.98 |  6.826 |  26.738 |  0.512 | 1.189 | 17.256 |
|       | Sylvan  | 18/20 | 488.26 | 10.468 |  42.200 |  0.573 | 1.211 | 16.124 |
|       | Vector  |  7/19 |   2.54 |  2.188 |  10.910 |  0.311 | 0.699 |  2.761 |
|       | Bitmap  |  6/16 |   0.90 |  0.782 |   1.483 |  0.204 | 0.701 |  0.294 |
| Clang | CUDD    | 16/20 | 162.71 |  3.849 |  27.636 |  0.533 | 0.667 | 15.565 |
|       | Sylvan  | 18/20 | 499.80 |  6.174 |  44.659 |  0.560 | 0.670 | 13.991 |
|       | Vector  |  7/19 |   2.47 |  1.132 |   8.866 |  0.119 | 0.447 |  1.417 |
|       | Bitmap  |  1/16 |   1.06 |  0.193 |   0.719 |  0.119 | 0.455 |  0.145 |

: S1 control time divided by AA time. $W/N$ counts cells with faster AA first composition over eligible cells. Cold includes setup. Probe denotes a membership batch.

</div>

## What persisted?

AA won 34 of 40 Clang first cells against the two diagram adapters (Table 5). Both adapters won every Clang mixed cell. GCC reversed every such mixed comparison. Both adapters won every repeated cell under *both* compilers. Thus even a GCC mixed advantage gives poor guidance for a stream of identical requests. Comparing AA directly, Clang divided by GCC gave 1.708 for first, 2.318 for repeated and 1.677 for mixed. Dropping each seed in turn gave ranges $[1.684,1.724]$, $[2.312,2.320]$ and $[1.676,1.682]$. These are sensitivity ranges within one recording. Shared load and binary layout remain uncontrolled.

![First-call control/AA ratios on a logarithmic color scale. Each family shows union, intersection, difference and addition. Crosses denote refusals. The color saturates at a factor of sixteen in either direction.](matched.pdf){#fig:matched width="\\linewidth"}

The direct controls change the interpretation (Figure 2). On the 16 cells shared by all controls, vector/AA first ratios are 0.970 under GCC and 0.521 under Clang. Including the three additional E cells takes both means above one, although AA wins only seven of nineteen. The bitmap wins fifteen of sixteen Clang first cells and every comparable membership batch under both builds. A client with a known small extent and fixed operands has a strong reason to test a plain bitmap. The separate cost of allocating a diagram manager dominates many cold comparisons. Stored counts and diagram counts likewise have different cost contracts.

## Which mechanisms matter?

We generated a second namespace from the reference headers and compared one change at a time against the same copy with all switches off (sham). Both use 16384 slots so even a run publishing all 8196 compositions fits. A separate untimed trace confirmed 36 general-grid entries in A, 36 power-of-two entries in B, 48 short concatenation attempts across A--D and 72 view operands in E. Inline construction and emission occurred in A and B only. Table 6 includes C and D as inactive controls for this switch.

<div id="tab:remove">

| Removal        | Scope        | Cells | GCC first | Clang first | GCC changed | Clang changed |
|:---------------|:-------------|------:|----------:|------------:|------------:|--------------:|
| Stride         | A Boolean    |     3 |     1.225 |       1.077 |       2.879 |         2.146 |
| Word transform | B Boolean    |     3 |     1.052 |       1.052 |       0.487 |         0.387 |
| Inline bitmap  | A--D         |    16 |     0.868 |       0.997 |       1.005 |         1.002 |
| Concatenation  | A--D sums    |     4 |   218.357 |     174.346 |     524.939 |       626.766 |
| Stack buffer   | A--D sums    |     4 |     1.078 |       1.074 |       0.983 |         1.003 |
| View plan      | E            |     4 |   778.603 |     342.438 |    6952.806 |      9451.290 |
| Cache          | A--D Boolean |    12 |     0.930 |       0.744 |       1.082 |         0.969 |

: Removal time divided by sham time in S1. Each row gives the number of eligible cells per build. Values above one favor retaining the mechanism. Boolean rows exclude addition.

</div>

Removing concatenation forces numerical addition. Removing the view plan changes both input construction and the subsequent route. These large penalties measure whole fallback paths. Removing the power-of-two transform *improved* changed time in all three B cells under both compilers. The changed right grid has ratio 32 to the left, compared with eight on the first call. Operand and timing order also change, so the ratio alone cannot explain this result.

Bypassing the cache increased repeated time by factors of 761 and 225 and mixed time by 321 and 166 under GCC and Clang respectively. This includes allocation and retaining duplicate results. Even the sham divided by AA gave 1.065 and 1.172 for first calls. Small differences such as those for stack storage are therefore weak evidence of intrinsic benefit. The complete tables include single and repeated counts, high-water memory, all seed omissions and every removal, including regressions.

# Limitations and implications

The archived workload is small in number of distinct recipes. F3 and F4 vary order rather than the underlying sets. The paired seeds are odd, so F6 keeps the same first right coefficient. Repetitions share machines and inputs. R repeats E's seeds. The timing distributions therefore describe a finite design. We report all cell ratios instead of a confidence interval that would treat these repetitions as independent workloads. The missing cells are structurally difficult and exclusion changes the estimand.

The archived compiler contrast is observational. Ten of fourteen Clang shards in R used a Xeon 6975P-C, compared with three GCC shards. The drivers, binaries, scheduler and hosts vary together. The fastest native mixed policies mostly return results from a cache implemented in the same research project. These measurements do not identify a bottleneck in either BDD library. S1 holds the host and C libraries fixed and varies the C++ build. Its longer batches and new recipes preclude attributing cross-study differences to any one change. The controls differ in cache specialization. A useful extension would vary batch length within a build, equalize count caching, separate selection and evaluation samples and repeat on independent machines. Process high-water memory includes oracle preparation and startup. It cannot resolve representation storage.

The present experiment does not measure a long stream of new handles, reclamation, witness throughput or a full memory budget. A completed local proof obligation does not verify the entire implementation. The historical candidates have no common exhaustive ranking here. The principal practical conclusion is conditional: for a workload dominated by cache hits, evaluating only construction and first composition can recommend the slower implementation.

# Reproducibility and conclusion

The frozen software is [AdaptiveStateCompression v16.0.0-rc1](https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/releases/tag/v16.0.0-rc1).

Release: `17c4253f06dbd9f5fa78003dda0d42b2e0321888`.

Reference: `73e8e3cd9ab8d37a6450cac7069b5b38e382293e`. The [publication directory](https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/tree/research/ascx-aa-publication/publication) contains the raw ZIPs, source checks, case generator, analysis scripts, proof supplement and per-policy tables. No benchmark was rerun to replace a failed comparator. The software license is MIT within the rights held by its contributors.

For finite reachability sets, the appropriate coordinates depend on the operation. Matching grids can avoid examining unrelated positions, a closed product can avoid explicit expansion, and retained recipes permit sumset reconstruction. In the repaired archive under Clang, AA won 42 of 52 comparable first compositions, 51 of 52 changed-operand cells and all 52 membership batches. For repeated requests it won three cells, tied one and lost 48. It lost all 52 mixed cells. The matched study reproduces the Clang mixed disadvantage. The direct controls show that a small known universe can favor a single bitmap. A client should measure extent, frequency of new compositions and cache reuse before choosing a representation.

#### Preparation disclosure.

OpenAI ChatGPT with Codex assisted with drafting, source inspection, literature retrieval, analysis code and technical checks. The accompanying simulated review is not external peer review.
