# ASC-X AA — v16.0.0-rc1 release candidate

**ASC-X AA is the selected engine for new set-algebra workloads, integrated on main.** Use [`<asc/aa.hpp>` / `ASC::aa`](docs/ASC-X-AA.md). The existing v15 solver and symbolic interfaces remain supported; the original description follows.

## Quick start: AA

```cpp
#include <asc/aa.hpp>
int main() {
    asc::aa::Session s({{2,4},{3,6}});
    auto r=s.compose(s.operand(0),s.operand(1),asc::aa::Op::unite);
    return s.query(r,9) && s.count(r).low==6 ? 0 : 1;
}
```

Install with CMake and link `ASC::aa` (C++20). Use `find_package(ASC 16 CONFIG REQUIRED)` for this release. CMake's numeric package version is `16.0.0`; `ASC_RELEASE_VERSION` is `16.0.0-rc1`. The legacy v15 source interfaces are retained; consumers explicitly requesting major 15 must update the CMake version constraint or stay on the v15 reference branch.

[Release status and evidence](docs/V16-RC1-RELEASE.md) · [Changelog](CHANGELOG.md) · [MIT license](LICENSE) · [License scope](docs/LICENSE-STATUS.md) · [Third-party notices](THIRD_PARTY_NOTICES.md)

## Historical ASC v15.0 — consolidated exact reachability engine

ASC is a C++20, header-only exact subset-sum and reachability-set algebra system for nonnegative uint64 weights. This is the next locally qualified research release after independently reviewed ASC v14.0 Consolidated RC2. The feature-development freeze is retained: v15 extracts the symbolic library, repairs diagnostics and configuration, and documents exact structured-family bounds. No general polynomial-time or SOTA claim is made.

## Which file is the algorithm?

**`asc.hpp` is the complete standalone v15.0 implementation.** It contains the solver, transformations, symbolic compiler, witness reconstruction, adaptive set algebra, knowledge stores and concurrency support. It is generated from `include/asc/detail/`; it does not depend on other project files. `asc-v15.0.hpp` and `asc-v14.0.hpp` are compatibility *include wrappers*, not standalone files. For an existing caller, replace its old standalone `asc.hpp` with the new one.

**`asc-symbolic.hpp` is optional and contains only the symbolic reachability engine**, including exact membership, append, set operations, target splitting, cardinality, snapshot handling and query-oriented variable reordering. It excludes the full solver, witness tree, stores and threading layer. Use the modular `<asc/diagram.hpp>` for an equivalent interface. Do not mix multiple amalgamated headers (or an amalgamation and its corresponding modular headers) in one translation unit; use modular includes when combining subsystems.

```cpp
#include "asc.hpp"
#include <array>
int main() {
    std::array<asc::U,3> weights{3,5,11};
    return asc::decide(weights,16)==asc::Answer::yes?0:1;
}
```

## Building and installation

```sh
python3 tools/consolidate.py --check
cmake --preset linux-gcc
cmake --build --preset linux-gcc --parallel 2
ctest --preset linux-gcc --parallel 2
```

For an independent symbolic-only installation (no Threads package required):

```sh
cmake -S . -B build-symbolic -DASC_BUILD_FULL=OFF -DASC_BUILD_TESTS=ON
cmake --build build-symbolic --parallel 2
ctest --test-dir build-symbolic --output-on-failure
cmake --install build-symbolic --prefix /your/install/prefix
```

For the v16 package a consumer can use `find_package(ASC 16 CONFIG REQUIRED)` and link the interface target `ASC::symbolic`. The normal full installation provides `ASC::asc` as before. Standalone symbolic header builds need only C++20. The full header uses C++20 standard threading support. Set `ASC_PORTABLE_ARITHMETIC=ON` in CMake or compile with `-DASC_NO_INT128=1` to exercise portable modular arithmetic without changing compiler capability macros.

## v15 changes and evidence

- Symbolic pair-state memo encoding supports 27-bit node IDs, retaining the original key mapping for small IDs. Default capacity unchanged. Requested/effective capacity and clamping are inspectable.
- Added resource reasons to KnowledgeStore, WitnessIndex, HybridIndex and AdaptiveSet; const witness and split queries have optional reason output overloads. Reasons describe the final relevant attempt, not a proof of the unique minimum resource bound. Unclassified failures remain `unspecified`.
- Extracted independent symbolic-only public header, amalgamation and CMake installation target, with no full-engine or Threads target in a symbolic-only installation.
- Mathematical proofs of exact canonical graph size for binary powers, bridge weights and separated/interleaved correlated bits; finite tests check their formulas.
- Fresh GCC and Clang portable CMake matrices: 29/29 each. Targeted ASan+UBSan and TSan pass. No observed wrong answers. One 713,306-nonterminal-node graph crossed the old ceiling and was restored, queried, split and composed exactly.

See `docs/V15-RELEASE-REPORT.md`, `docs/SYMBOLIC-THEOREMS.md`, `docs/RELEASE-GATES.md`, and `evidence/v15/`. The prior RC2 archive is included unchanged under `archives/`, and its exact standalone header under `asc-rc2-frozen.hpp`. Historical evidence is preserved, not represented as a new run.

## Trust, limits and release status

A budget measures tracked heap payload and specified child objects, not total process RSS, allocator metadata or caller buffers. Resource results are not negative certificates. A trusted snapshot has structurally validated graph bytes, not authenticated weight provenance. KnowledgeStore's fallback requires scratch headroom in addition to the reserved store pool and the final result; a 4 MiB cap may legitimately refuse a composition. The theoretical key encoding ceiling is not a guarantee of buildability under any given fuel or memory budget.

The historical v15 ledger is preserved. AA's cross-platform integration and native execution CI are green; full performance dominance and independent scientific review remain open. The project is MIT-licensed to the extent authorized by the rights holder; third-party terms and historical provenance remain separate. The prerelease is subject to release CI. See [the AA native CI audit](docs/AA-NATIVE-CI-AUDIT.md) and [release readiness](docs/V16-RC1-RELEASE.md).
