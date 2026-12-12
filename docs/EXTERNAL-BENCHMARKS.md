# External symbolic benchmark infrastructure

The existing structured-family proofs and `benchmarks/v15_symbolic.cpp` remain the research
baseline. The optional `benchmarks/cudd_compare.py` adapter additionally supports an installed
`dd.cudd` binding (see https://github.com/tulip-control/dd). It fixes the LSB-first bit order,
uses exact clipped unsigned arithmetic, generates deterministic structured and unstructured
workloads, and validates every exact output against an independent MITM oracle.

```sh
cmake -S . -B build-bench -DASC_BUILD_FULL=OFF -DASC_BUILD_TESTS=OFF -DASC_BUILD_BENCHMARKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-bench --config Release
python benchmarks/cudd_compare.py --self-test
python benchmarks/cudd_compare.py --asc build-bench/asc_symbolic_driver --reps 3
# In an isolated environment with a compatible dd.cudd already installed:
python benchmarks/cudd_compare.py --asc build-bench/asc_symbolic_driver --cudd --reps 3
```

On MSVC, use `build-bench/Release/asc_symbolic_driver.exe` instead. Output is JSON Lines, including
seed, environment, timings, status and expected/actual membership strings. Timing includes
Python wrapper overhead on the external side, so it is not a native-kernel apples-to-apples
speed comparison. CUDD can use complemented edges and its reported DAG count includes its own
terminal convention; compare representations with those differences disclosed. CUDD's memory
setting is not equivalent to ASC's tracked heap cap. Subprocess timeouts are explicit. No failure
or timeout is interpreted as `no`. A complete native-CUDD comparison with controlled RSS, memory,
compiler versions and variable ordering is still a publication gate.

The adapter's carry logic has a dependency-free truth-table self-test. A real CUDD benchmark
has not run in the current environment because the binding is unavailable. Do not treat the
adapter's self-test or ASC-side runs as CUDD evidence.
