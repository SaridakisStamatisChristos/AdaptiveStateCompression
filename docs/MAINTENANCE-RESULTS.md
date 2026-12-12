# ASC v15 maintenance qualification

- Frozen distribution: `095412bae2980254b8e64e4cb2b14ed868510d73` (all 769 files, exact archive tree).
- Tested maintenance source: `796b42644cbaf2b1f9244cba498b259ab0521312`.
- Draft review: https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/pull/1
- Qualification: https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/48981972840
- Push qualification: https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/48981958093

Both workflows completed successfully; all seven jobs passed in each: GCC, portable Clang,
MSVC, Linux and Windows symbolic-only installation, targeted ASan/UBSan, and targeted TSan.
The Windows full suite log reports 31/31 passing tests.

## Local evidence

GCC 14.2 and Clang 17 portable builds each passed 31/31 CTest tests; symbolic-only build
passed 3/3 tests. A downstream CMake consumer linked only ASC::symbolic and recovered an
original-item witness. No ASC::asc or Threads::Threads target was present in that installation.
GCC and Clang strict warning checks passed for the full modular and symbolic-only interfaces.
The additional deterministic tests reported 26,100 typed/string/frozen-baseline parity checks
(2,849 resource outcomes, zero mismatches; original counters and tracked heap compared),
2,000,000 memo-key round-trips, 120 witness builds and 3,840 witness checks (zero mismatches).

The 44-case inherited paired benchmark uses the frozen v15 header and nine alternating
measurement rounds, with a maximum of 100 repetitions per round. All 44 answers and tracked
peak-memory figures agree. Geometric mean old/new elapsed-time ratio = 1.02119;
median = 1.01241; range = 0.971204 to 1.11913. This single local run does not establish a
statistically significant speedup. Reproduction:

```sh
g++ -std=c++20 -O3 -march=native -I. benchmarks/maintenance_inherited.cpp -o /tmp/asc-maint-inherited
/tmp/asc-maint-inherited > inherited-benchmark.csv
```

The optional external-benchmark adapter passed 7,680 dependency-free truth-table checks.
ASC completed five of the six sampled workloads exactly; one random wide-weight case
returned resource. The external CUDD binding was not available, so no direct CUDD results
are claimed. Native controlled comparisons and whole-program formal assurance remain open.
The owner's independent review is recorded separately; its original test source was not supplied.

## Reproducibility and scope

This evidence-only checkpoint descends from the tested maintenance commit. It adds final
local logs, the paired benchmark reproducer and this report, and refreshes the integrity
manifest; it does not modify the tested library headers, tests or CI configuration. The
qualified feature branch stays at the exact successful workflow commit. No public release,
license selection, merge or new algorithm was authorized or performed.
