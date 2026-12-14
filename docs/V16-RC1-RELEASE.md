# ASC-X AA v16.0.0-rc1 — release readiness

Status: owner-authorized MIT release candidate; publication gated on CI.

## Scope

AA is the primary new exact set-algebra interface, with the frozen v15 APIs retained. No algorithm modifications or later experimental variants are part of this release preparation. The original source anchor is 73e8e3cd9ab8d37a6450cac7069b5b38e382293e. The verified integration baseline is 4af219caface42fbabcb69619a9f26dd3f544438.

## Evidence and gates

| Gate | State at preparation | Evidence |
|---|---|---|
| AA source integrity | PASS | tools/verify_aa.py; 26 original blobs |
| Cross-platform integration | PASS at baseline | https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/49163433973 (6/6) |
| Native execution and audit | PASS at baseline | https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/49163434037 (29/29) |
| Public package/API | Previously tested; new versioned SDK packaging checks required | ASC::aa, ASC::asc, ASC::symbolic; installed consumer tests |
| Version, release notes and citation | Prepared | VERSION, CHANGELOG.md, CITATION.cff |
| License and redistribution | OWNER AUTHORIZED (MIT; scope limited to rights held) | LICENSE, docs/LICENSE-STATUS.md |
| GitHub prerelease/tag | CI-GATED | Exact main commit, packaging and integration success required |
| Universal performance dominance | NOT ESTABLISHED | docs/AA-NATIVE-CI-AUDIT.md |
| Historical, memory, full lifecycle and independent review | OPEN | Research scope; not claimed closed |

The green native execution audit is not a performance pass. Prior exact paired repeated/mixed comparisons are documented in the native audit, including Clang losses. No scientific threshold is waived.

## Build and validate an SDK locally (authorized evaluation only)

```sh
python3 tools/verify_aa.py
python3 tools/consolidate.py --check
cmake -S . -B build-rc -DCMAKE_BUILD_TYPE=Release
cmake --build build-rc --parallel 2
ctest --test-dir build-rc --output-on-failure
cmake --install build-rc --prefix stage-rc
cmake -S tests/aa_consumer -B consumer-rc -DCMAKE_PREFIX_PATH="$PWD/stage-rc"
cmake --build consumer-rc --parallel 2
ctest --test-dir consumer-rc --output-on-failure
python3 tools/package_rc.py stage-rc ASC-X-AA-v16.0.0-rc1-sdk.zip --commit "$(git rev-parse HEAD)"
python3 tools/package_rc.py --verify ASC-X-AA-v16.0.0-rc1-sdk.zip
```

The package is a relocatable installed header SDK, not a source checkout or full historical archive. It includes a manifest of every payload file, deterministic ZIP metadata and a source revision record. Identical staged bytes and metadata produce identical ZIP bytes with the same Python/zlib implementation. CI tests packaging and records verification; a separate main-only release workflow publishes the verified SDK only after both integration and packaging CI succeed. The root SHA256SUMS is historical v15 evidence, not the current release manifest; do not overwrite it.

## Publication procedure (after CI approval)

The main-only publication workflow uses GitHub Releases to create `v16.0.0-rc1` on the exact approved green main commit, mark it as a prerelease, use the changelog and this report for notes, and upload the verified SDK and checksum. Do not use the historical SHA256SUMS as the release checksum. Do not silently relabel a release candidate as a final or SOTA release.
