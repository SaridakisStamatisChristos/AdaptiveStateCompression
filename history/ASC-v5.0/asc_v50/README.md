# ASC v5.0 — Adaptive Mathematical Transformation Planner

C++20 standalone exact decision solver for nonnegative uint64 subset sum. Successor to v4.0, whose source is preserved byte-for-byte. The existing public evaluate/decide interface, 22 modes, default cap and Answer semantics are retained; Stats gains counters (recompile callers). Only auto routing changes. `resource` remains inconclusive. The memory cap tracks dynamic array payload, not stack, allocator overhead, input or process RSS. No repository was modified.

## New mechanisms and correctness arguments

### Two-scale lattice planning and multi-target Boolean generating function

For each candidate base B, consider only usable positive weights x<=T. Write x=B*q+D*r, where D is the gcd of their nonzero ordinary remainders modulo B and r=(x mod B)/D. Let R=sum(r_i), S=R+1. For a subset, its two coordinate sums Q and P satisfy 0<=P<=R<S. The packed weight x'=S*q+r therefore gives subset sum Z=S*Q+P, from which Q=floor(Z/S) and P=Z mod S are uniquely recovered. The original feasibility condition is B*Q+D*P=T. Set g=gcd(B,D), L=B/g. If g does not divide T, reject. Otherwise the permitted residual coordinates P solve (D/g)*P=T/g (mod L); the multiplier is invertible for L>1. Intersect the resulting arithmetic progression with [0,min(R,floor(T/D))]. An empty progression proves no. For every remaining P, Q=(T-D*P)/B is a nonnegative integer. The set of packed targets is exactly {S*Q+P}. The forward implication follows by packing a feasible subset's coordinates; the reverse implication follows by uniquely decoding a reachable packed target. This includes multiple compatible target pairs, not just unique carry-free transforms.

The planner only admits S<B and a maximum packed target less than T/2. Arithmetic is unsigned and bounded: D*P<=T; S*Q+P<=B*Q+D*P=T. Computing R stops before S>=B, so summation cannot overflow. The packed targets vary affinely with P, so their maximum is attained at one of the progression endpoints. The encoding preserves the sorted order: within one quotient, r is nondecreasing; across a quotient boundary all residues are below S. Items above T are excluded before any in-place transform. If there is one target, replace the problem in place and continue existing exact reductions; if there are several targets, evaluate the Boolean generating function product of (1+z^x') by a bitset and query all target coefficients. Positive weights larger than the largest packed target cannot participate. A missing coefficient for every compatible pair proves no. Work or memory gates return inconclusive, not no. The bitset must process all weights even if the maximum target is hit, unless a certified target is returned.

Candidate discovery: up to six bases from three four-element sorted samples (GCD of values and GCD of local differences). Base hints >=65536, 24–4096 usable weights, T>=2^30. Uniform nonzero sampled residues favor the inherited affine path. Candidate plans are ranked by largest packed target, with memory/work gates for multi-target plans. Up to three strict target-decreasing passes, then the inherited recursive reduction engine. This is a bounded heuristic planner, not exhaustive discovery of optimal bases or globally optimal strategy ordering. The multi-target bitset uses O(Smax/64) words and O(n*ceil((Smax+1)/64)+K) word/query operations for K compatible targets; candidate scans are O(n log U) in Euclidean GCD arithmetic for a fixed number of candidates. Multi-target work gates: four million estimated word updates and fewer than one million target queries. Single target transformations may continue through any existing backend. No FFT or approximate arithmetic is used.

### Bidirectional minimum-residue certificates

For a modulus m, store the minimum reachable subset sum <=T for each residue, plus an explicit presence flag. Start from residue 0 with sum 0. For each usable x, the next state is the minimum of the old witness and a witness from the shifted predecessor residue plus x, provided the sum is <=T. Each transition uses the previous layer, not a partially updated layer. By induction the minima are exact: a larger partial sum with the same residue cannot make a smaller future sum using the same remaining nonnegative weights. Zero-residue items cannot improve a minimum. An absent target residue proves no; a minimum exactly equal to T proves yes. A smaller witness for the target residue is inconclusive, and early exit in that case is safe. When the total sum fits uint64, also test the complement target total-T: complementary index subsets establish exact equivalence. If the total overflows, skip the complement. This catches residues that are reachable in an unbounded cyclic filter but cannot be achieved below the actual target. O(n*m) time and O(m) fixed stack space, m<=257 and helper n<=512. Auto uses discovered moduli 65..257 after a failed core join; fallback tests 127 and 251 on 8..256-item wide instances. No heap is allocated by this certificate.

### Leave-one-out GCD constraint propagation

Compute prefix and suffix GCD arrays. For each item x_i, let h=gcd(prefix[i],suffix[i+1]), the GCD of all other weights. Exclusion is possible only if h divides T; inclusion requires x_i<=T and h divides T-x_i (handle h=0 as exact zero). If neither branch can work, reject. If one branch is impossible, the other choice is forced for every solution. These constraints are computed on the original instance and can be applied simultaneously; if forced inclusions exceed T, reject. Remove forced items and subtract the included weights, then resume reductions if progress was made. This is necessary-condition propagation, not a sufficient test for the undecided remainder. O(n) GCD operations and fixed arrays for n<=256. Two disjoint end-pair GCDs of 1 safely rule out any useful leave-one-out divisor. Auto invokes this only after inherited recursive methods stall. Tiny fallback instances retain their existing bounded-search route.

## Validation and reproduction

Linux x86_64 AMD EPYC 9V74, GCC 14.2.0 and Clang 17.0.0. All executed tests are included. From this directory:

```sh
for f in test structural-test new-structural-test decomposition-test planner-test holdout-test; do
  g++ -std=c++20 -O3 -Wall -Wextra "$f.cpp" -o "$f" && "./$f" || exit 1
done
clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all test.cpp -o test-san && ./test-san quick
for f in planner-test decomposition-test holdout-test; do
  clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -U__SIZEOF_INT128__ "$f.cpp" -o "$f-san" && "./$f-san" quick || exit 1
done
g++ -std=c++20 -O3 -march=native benchmark.cpp -o benchmark && ./benchmark > benchmark-results.csv
sha256sum -c SHA256SUMS
```

Full test results: 4,800,158 public-mode evaluations (82,697 resource outcomes); 21,012 direct backend checks; 391,002 inherited structural checks; 36,001 inherited decomposition checks; 62,281 new digit checks; 80,000 new residue checks; 16,000 GCD propagation checks; 3,000 new integration checks; 1,800 holdout calls. Total 5,411,254 checks, no observed incorrect decisions or tracked heap budget violations. Dedicated planner tests found 12,031 active plans, 1,851 multi-target plan exercises (including deliberate edge examples), 3,293 exact plan rejections, 69,343 residue-bound decisions, and 7,232 forced choices. The separate holdout uses an independent uncompressed two-dimensional Boolean grid (not the packed bitset), 600 randomized instances with 24–48 weights, randomized order and three memory caps: 985 yes, 605 no, 210 resource. There were 644 actual single-target transformations and 66 actual multi-target decisions, and 415 zero-heap decisions. Additional sanitizer checks: 443,803, including portable modular arithmetic with native 128-bit disabled in the three focused suites. Counts are check executions, not unique instances. No formal checker or independent human reviewer was used. Inherited path-specific zero-heap test initially failed because a new residue certificate bypassed the expected bounded-search path; route narrowed to n>=8 and full suite rerun unchanged. No incorrect decision was found by that test.

## Benchmark evidence

37 synthetic cases: 32 inherited, five added. Same input, cap and auto mode for each version, GCC -O3 -march=native, median of nine alternating batches, fixed seeds and repetitions in source. New positives constructed from explicit selected indices. New negative cases checked independently using necessary coordinate congruences, residual-sum bounds or minimum cost of 15 exceptional elements. The two tight quarter cases retain independent materialized MITM references. Baseline resource vs exact decision is not a like-for-like speedup. Final CSV is authoritative; exploratory CSV predates gating repairs and additional case. On final run, inherited geometric mean speedup 0.988894, worst 0.826921 (wide_20); a previous post-gating run showed 1.00657 mean, so small aggregate effects are timing-sensitive. Some inherited cases regress; no universal speedup claim.

| Workload | v4.0 us | v5.0 us | v4.0 tracked bytes | v5.0 tracked bytes | Status |
|---|---:|---:|---:|---:|---|
| Two-scale positive | 398.201 | 53.852 | 1207744 | 63752 | both yes |
| Two-scale negative | 5870.2 | 3.685 | 2158048 | 576 | both no |
| Many exceptions positive | 31.207 | 20.921 | 80016 | 21920 | both yes |
| Many exceptions negative | 237.048 | 1.142 | 129552 | 560 | both no |
| Minimum-residue bound | 496.99 | 5.298 | 49664 | 512 | resource -> no |

Remaining obligations: native Windows execution, external SOTA baselines, mathematical novelty review, machine-checked formal verification, broader unstructured and adversarial holdouts. The planner is deterministic and bounded; not a learned policy, not arbitrary-dimensional decomposition, not a globally optimal planner, not an unrestricted polynomial-time subset-sum solver. The generating-function implementation is Boolean bitset multiplication, not FFT/NTT. Recursive composition is supported but no claim of an arbitrary-depth discovery capability or measured multi-pass speedup. All original 22 modes remain available. No repository changes.
