# Changelog

## 16.0.0-rc1 — release candidate prepared 2026-12-14

### Added
- Public C++20 exact reachability-set algebra interface `<asc/aa.hpp>` and CMake target `ASC::aa`, backed by frozen AA reference 73e8e3c.
- Installed consumer tests, source provenance verification, GCC/Clang/MSVC integration and sanitizer qualification.
- Native benchmark audit distinguishing comparator execution failures from ASC failures without weakening scientific gates.
- Version metadata, citation, third-party notices and reproducible installed SDK packaging checks.

### Compatibility
- Existing v15 solver and symbolic APIs and standalone headers remain unchanged.
- Numeric CMake package version is 16.0.0; `ASC_RELEASE_VERSION` identifies the prerelease. Explicit major-15 CMake package requests require migration to major 16 or the v15 reference.
- AA's session API is the selected new set-algebra interface. AB–AO experimental candidates are not included.

### Known limitations
- Clang repeated and mixed throughput does not establish dominance over CUDD or Sylvan.
- Historical performance gates, complete lifecycle/memory qualification and independent scientific review remain open.
- MIT licensing authorized by the owner for source within their licensing rights; third-party terms remain unaffected. Public prerelease is gated on CI.

## 15.0.0 — historical reference

See [v15 release report](docs/V15-RELEASE-REPORT.md) and [v15 qualification ledger](docs/RELEASE-GATES.md). Historical artifacts and reference branches remain unchanged.
