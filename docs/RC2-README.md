# ASC 14.0 — Consolidated RC2

Adaptive State Compression: exact subset-sum decisions for nonnegative unsigned 64-bit inputs, compiled reachability, algebraic set operations, witness recovery and reusable mathematical knowledge. C++20, header-only, CPU/local-first, no third-party runtime dependencies. RC2 repairs the 11-point engineering review of RC1. Feature development remains frozen; this is a locally qualified research candidate, not an authorized public release.

## Quick start

```cpp
#include "asc.hpp"
#include <array>
int main() {
    std::array<asc::U, 4> weights{3, 5, 11, 2};
    return asc::decide(weights, 18) == asc::Answer::yes ? 0 : 1;
}
```

Use the generated standalone header or `<asc/asc.hpp>`; the installed opt-in `<asc/core.hpp>`, `<asc/reductions.hpp>`, `<asc/symbolic.hpp>` and `<asc/stores.hpp>` expose narrower interfaces. The core/symbolic headers do not explicitly include concurrency headers. See [API contract](docs/API.md) for new resource and symbolic limits and source-compatibility notes.

```sh
sha256sum -c SHA256SUMS
python3 tools/consolidate.py --check
cmake --preset linux-gcc
cmake --build --preset linux-gcc --parallel 2
ctest --preset linux-gcc --parallel 2
```

CMake consumers may use `add_subdirectory` and `target_link_libraries(app PRIVATE ASC::asc)`, or install and use `find_package(ASC CONFIG REQUIRED)`. Link the threads library when using standalone concurrency APIs (`-pthread` on Linux).

## RC2 evidence

- 600 independent default-pool Minkowski compositions: 380 RC1 failures, 0 RC2 failures; 4,727,046 exact membership checks against byte DP.
- Witness contradiction defense, explicit resource reasons, configurable work and symbolic limits, nonthrowing batch validation, smaller sorting scratch, and documented mode semantics.
- GCC and Clang portable CTest each passed 26/26, including all 19 inherited historical-suite ports. Targeted ASan/UBSan passed. Independent 376,572-node graph and 64 KiB Linux stack tests passed.
- All 44 inherited benchmark decisions and tracked heap measurements agree with RC1, geometric mean speed ratio 1.012227. Small-register benchmark regression is recorded.
- 100-column reflow, zero GCC library warnings under requested flags plus `-Werror`; compiler token stream identical before/after formatting. clang-format was unavailable, so the reflow was applied with a separate local tool and `.clang-format` config provided.

See [repair report](docs/RC2-REPAIR-REPORT.md), [release gates](docs/RELEASE-GATES.md), `evidence/rc2/`, and `patches/` (separate source and formatting commits). Original RC1 documentation, evidence, and all 14 original research checkpoints remain preserved; RC1 logs are not RC2 reruns. `asc-rc1-frozen.hpp` is the actual baseline used by new regression comparisons.

## Reproduction

Run `tools/reproduce.sh` in a working copy. `--full` additionally performs targeted sanitizer, baseline comparison, warning, stack and benchmark checks. The historical RC1 reproduction script is retained only as a reference; use it in the frozen RC1 distribution, not RC2. No verification run establishes universal correctness or performance. Native Windows/MSVC and Ubuntu, complete formal verification, independent review and license authorization remain open. No repository was modified or public tag created.
