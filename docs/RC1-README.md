# ASC 14.0 — Consolidated RC1

Adaptive State Compression: exact subset-sum decisions for nonnegative unsigned 64-bit inputs, plus compiled reachability, set algebra, witness recovery and reusable mathematical knowledge. C++20, header-only, CPU/local-first, no runtime third-party dependencies. This is a research release candidate, not an authorized public release. The v14 feature freeze remains in force.

## Quick start

Use `#include "asc.hpp"` with the generated standalone header, or `#include <asc/asc.hpp>` with the modular include tree.

```cpp
#include "asc.hpp"
#include <array>
int main() {
    std::array<asc::U, 4> weights{3, 5, 11, 2};
    return asc::decide(weights, 18) == asc::Answer::yes ? 0 : 1;
}
```

```sh
sha256sum -c SHA256SUMS
python3 tools/consolidate.py --check
cmake --preset linux-gcc
cmake --build --preset linux-gcc --parallel 2
ctest --preset linux-gcc --parallel 2
```

CMake consumers may use `add_subdirectory` and `target_link_libraries(app PRIVATE ASC::asc)`, or install and use `find_package(ASC CONFIG REQUIRED)`. Link the threads library when using the standalone concurrency APIs (e.g. `-pthread` on Linux). See [API contract](docs/API.md), [mathematical foundations](docs/MATHEMATICS.md), [prior art](docs/PRIOR-ART.md), [release gates](docs/RELEASE-GATES.md) and [license status](docs/LICENSE-STATUS.md).

## Reproduction

Run `tools/reproduce.sh` in a working copy; `--full` also reruns the historical matrix, benchmarks, selected sanitizers and SMT checks. Reexecution changes evidence and invalidates the original seal. The frozen archive remains the reference. Dependencies for optional verification: Python 3, Ninja, GCC/Clang, Boost headers, a Z3 shared library and GNU time. Native Windows and Ubuntu remain unexecuted; MSVC preset is supplied, not certified.

## Evidence map

- `archives/`, `history/`: all 14 original checkpoints (13 archives plus v2.0 header); historical sources are unchanged.
- `include/asc/detail/`: 18 ordered implementation modules; `tools/consolidate.py` generates `asc.hpp`. Use `--check` to compare, not `--extract`, which is only for initial frozen-baseline extraction.
- `tests/ported/`: 19 latest historical suite ports; additional contract, original-contract and allocation-failure tests.
- `evidence/history-all-full.csv`: 99 archived C++ test programs, all passed. `evidence/current-full.csv`: 19 full final-header suite ports. GCC and Clang portable CTest each passed 22/22.
- `evidence/frozen-summary.csv`: 17 frozen instances, eight comparable configured implementations, nine rotated batches. Resource is not a negative decision; timing ratios only for equivalent exact results. `evidence/process-rss.csv` separately records isolated process RSS.
- `evidence/inherited-44.csv`: 44 historical cases, identical decisions and tracked heap versus v14; geometric mean speed ratio 0.9899. `evidence/symbolic-summary.csv`: 10 cold/warm symbolic workloads.
- `docs/lemmas/` and `evidence/smt-results.txt`: six checked local mathematical lemmas, not a proof of all C++ behavior.

No known wrong decision was observed in the executed suites. Resource-limited results remain allowed; no universal speedup, polynomial-time general solver, production safety or novelty claim is made. The largest frozen comparable improvement versus v2.0 was 115.98x; the geometric mean across 15 comparable cases was 1.928x. Release approval is blocked on unresolved license/provenance approval, native platform qualification and independent review. No repository was modified or public tag created.
