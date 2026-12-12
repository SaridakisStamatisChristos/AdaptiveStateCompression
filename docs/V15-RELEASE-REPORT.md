# ASC v15.0 release report

## Baseline and scope

Frozen baseline: ASC v14.0 Consolidated RC2. Its manifest was verified and its standalone header compared to the mounted copy before any edit. Original archives and RC2 are preserved. This release adds no new subset-sum strategy. It is an engineering and mathematical qualification step, with source-compatible ordinary calls and unchanged Answer values. New overloads can require explicit function-pointer disambiguation; no binary ABI promise is made for header-only internals.

## Resource reporting and packed key expansion

The old key used 19 bits per symbolic operand ID. The v15 pair-state key uses a disjoint tagged extension. For both IDs below 2^19 the key is unchanged: `(a<<27)|(b<<8)|state`. Otherwise bit 62 is set and the fields are `(a<<35)|(b<<8)|state`, with both IDs below 2^27 and state = 2*level+carry <128. Thus each ID and state is uniquely recoverable in either encoding, the two ranges are disjoint, and the unused high bit 63 still distinguishes Minkowski from Boolean apply entries. The split negative cache uses the same injective key plus 1; zero remains an empty marker. Neither Memo's layout nor the default graph limit is enlarged. The supported encoding ceiling (including two terminals) is 134,217,728, not a tested practical capacity. The actual configured and budgeted power-of-two construction capacities may be lower. A KnowledgeStore's fixed pool capacity is an independent setting from its scratch graph's `SymbolicLimits`.

`SymbolicLimits::effective_max_nodes()` and `node_limit_clamped()` make requests above the new ceiling observable; `DecisionIndex::symbolic_limits()` returns the original request. The corresponding configuration accessors are also available on the four newly instrumented owners; OrderedDecisionIndex exposes effective_max_nodes() and node_limit_clamped() directly. The shared store rejects its own pool capacity beyond the encoding range with `node_limit`.

`KnowledgeStore`, `WitnessIndex`, `HybridIndex` and `AdaptiveSet` now provide `limit_reason()`. These are last mutating-operation diagnostics, not immutable per-query state. On successful mutation the relevant reason is cleared. Const queries do not mutate diagnostics, including concurrent readers; `DecisionIndex::split_sum` and `WitnessIndex::witness` offer overloads taking a `LimitReason*` for per-call results. A failed alias operation may preserve the destination and its prior diagnostics. For a multi-backend fallback, the reason describes the final relevant attempt; `unspecified` means not uniquely classified, invalid provenance, or a failed structural policy. The legacy bool and Answer interfaces remain. ManagedKnowledgeStore does not expose a new universal per-lease diagnostic API in this release.

## Extraction

The standalone symbolic-only header is generated from the same maintained `budget`, `symbolic` and `ordering` modules as the full header, with common types Answer and Run moved into the budget prelude. No independent copy of the computational kernel is maintained. `<asc/diagram.hpp>` needs only those modules and the standard prelude. The CMake symbolic-only installation does not find Threads or export the full engine target. An installed consumer built and executed using two translation units. Both amalgamations were compiled independently.

## Correctness evidence

- GCC Release: 29/29 CMake tests, with 5,236,536 public-mode evaluations and 21,012 direct backend checks in the ported matrix. Clang portable Release: 29/29 tests.
- Full 600-case inherited Minkowski reproduction: zero refusals; 4,727,046 independent byte-DP membership checks. Both extended holdouts run in the full matrix.
- 131,660 new family assertions (including exact counts, membership and explicit reordering). All 31 bridge sizes and 65 binary-power sizes checked. Paired m=1..12 fixed-order tests and m=1..8 interleaving tests.
- 713,306 nonterminal nodes independently constructed by a canonical trie of 20,000 fixed-seed uint64 points. The old 524,288-node setting correctly rejects it; a requested 2^22 limit restores it. 30,000 membership queries and 50 exact target splits, plus a fuel-refusal check. Symbolic Minkowski composition with {0} exactly reproduced its canonical graph. Peak destination payload for that composition was 40,601,968 bytes; source graphs excluded. The high-ID test covers actual use beyond the old packed-key range, not the entire new encoding space.
- 31 diagnostic assertions, including 8,192 distinct sampled pair-state keys spanning legacy and wide IDs, and inherited failure-injection tests.
- Final targeted ASan+UBSan runs: new family, large graph and diagnostic tests; 30 fixed and 30 mixed Minkowski trials. Targeted GCC TSan managed-store/ordering run: 157,012 checks, no report. A full whole-program sanitizer campaign was not performed.
- GCC and Clang strict warning scans of full and symbolic headers, native and portable paths, passed with `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror`. All maintained/generated header lines <=100 columns.

The initial GNU-extension-mode Clang portable build failed inside libstdc++ because the old build option undefines the compiler capability macro. The failure is preserved. The final CMake switch `ASC_NO_INT128` controls ASC alone; it passes both compiler matrices. Five inherited Clang sign-conversion warnings were repaired with explicit conversions and span subviews. The final tests are from Debian 13, not native Ubuntu or Windows.

## Performance evidence

`evidence/v15/symbolic-benchmark.csv`: 20 fixed-seed structured and unstructured cases, 64 target queries each, 64 MiB cap, seven batches with alternating RC2/v15 order. Independent MITM materializes and sorts half-sums; its requested/retained vector payload is capped, but not its allocator overhead or RSS. Independently generated bit predicates validate structured cases, a byte DP validates the large dense case where MITM is unavailable. RC2 and v15 build statuses and successful canonical node counts agree on all cases. Both BDD implementations solve 18/20. MITM solves 18/20, including both wide cases that the BDDs refuse; MITM refuses the 64-item binary and dense cases. The new implementation has no claimed speedup over RC2 on this suite (successful-build geometric mean about 0.996x).

On bridge n=32 (33 weights), the v15 diagram has 95 nonterminal nodes for 8,589,934,592 states. Compilation plus 64 queries: 44.437 us versus 42,426.350 us for the independent MITM baseline, approximately 955x on this structured case. These medians add independently measured build and query medians. On paired m=14, the BDD needs 49,185 nodes and is much slower than MITM on the same query mix. These are local comparisons against the supplied reference implementation, not a claim against all subset-sum algorithms or CUDD. CUDD was unavailable and installation of its Python binding failed; the installation log is preserved. No timings for CUDD are fabricated.

`evidence/v15/inherited-benchmark.csv`: all 44 inherited one-shot cases have identical decisions and tracked heap as RC2; geometric mean speed ratio about 0.968x, worst individual ratio about 0.646x with the inherited short-batch timing. To investigate, four hot paths were retimed using independent executables, nine alternating batches, 10,000 calls per batch. Median RC2/v15 ratios: duplicates 0.897, four-counts 0.921, two-value rejection 0.914, two-value acceptance 0.978. Thus the severe initial timing gap is reduced with longer runs, but a measurable small-workload slowdown remains. No performance-neutral claim is made. The baseline uses the unchanged RC2 header. Raw observations are preserved. No representation selection policy was changed to obtain these results.

## Mathematical scope

See `SYMBOLIC-THEOREMS.md` for human-checkable proofs. The exact final diagram-size bounds cover specific families and orders. They do not bound intermediate size or time. The separated correlated-bit family proves exponential growth for the fixed ordering as width grows; the prescribed interleaved order restores a linear graph. ASC's heuristic ordering is not guaranteed to find it. These are not whole-program formal proofs, and no scientific priority claim is made.

## Remaining gates

See RELEASE-GATES.md. v15 is a locally qualified research release candidate, not an authorized public distribution. A feature-development freeze remains in place. The next decision is the user's, not an automatically initiated v16 campaign.
