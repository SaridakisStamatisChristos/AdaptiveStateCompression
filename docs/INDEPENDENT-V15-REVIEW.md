# Independent v15 review supplied by the repository owner

The owner reported a separate review of the standalone v15 header. This is a report of
external results; the reviewer's exact source and execution logs were not supplied.

- Two million random memo-key round-trips; disjoint legacy/extended encodings.
- Diagrams of about 3.9 million and 7.2 million nodes, with about 1.2 million oracle
  queries and zero reported incorrect answers. Exact counts 131,072 and 262,144.
- 7.2-million-node Minkowski/split-sum tests, 200,000 probes, exact results.
- All class limit-reason interfaces checked, including reason clearing; clamp visible.
- 995 differential cases times 29 modes, zero reported wrong answers; auto never resource.
- ASan/UBSan and TSan clean; no set-algebra failures or KnowledgeStore refusals.
- No allocator-cap overruns in 10,800 runs; strict GCC/Clang warnings clean.
- Random 60-bit weights used about 27–30 nodes per distinct sum; a structured instance
  had 121 nodes for approximately 4×10^17 sums. This is empirical structure sensitivity,
  not a universal bound or independently reproduced measurement in this repository.

The review rated maintainability lower than correctness and requested modular source,
strongly typed modes, clearer identifiers, grouped diagnostics, named policy thresholds,
and committed tests with CI. The maintenance campaign addresses those points without
introducing new algorithms. The owner-supplied report does not replace reproducible
qualification logs or establish global novelty, arbitrary-input performance, or production
readiness.
