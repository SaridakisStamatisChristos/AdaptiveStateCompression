# Third-party notices and provenance review

This inventory distinguishes the installed SDK from the research and benchmark environment. The root MIT license applies to project materials within the owner's authority; it does not relicense third-party material.

| Component | Role | Distribution / provenance |
|---|---|---|
| Recovered ASC v2.0 header and historical archives | Inherited project source | The owner confirmed authorization to license inherited source within their rights; historical archive terms and independent provenance review remain separate. See docs/LICENSE-STATUS.md. |
| Frozen AA implementation | Installed SDK | 26 original Git blobs from 73e8e3c; 11 forwarding headers. Exact provenance recorded in tools/aa-source-manifest.json. This lineage does not establish legal ownership. |
| C++20 standard library and toolchain | Compile/run environment | Not bundled by the header-only SDK; toolchain-specific terms apply. |
| CUDD | Optional benchmark comparator | Fetched and built in native CI, not installed or bundled. Pinned f54f533303640afd5dbe47a05ebeabb3066f2a25. Upstream: https://github.com/cuddorg/cudd |
| Sylvan | Optional benchmark comparator | Fetched in CI, not installed or bundled. Pinned fe8f9463a5f64ea8542534d82dd74a6766de127b. Upstream: https://github.com/trolando/sylvan |
| Lace | Sylvan benchmark dependency | Fetched in CI, not installed or bundled. Pinned d6ff29179d9a5035dd91a8f6b58f635964460e34. Upstream: https://github.com/trolando/lace |
| Boost and Z3 | Optional historical verification dependencies | Not vendored, not installed by the SDK. See historical license status. |

The SDK package contains the project's installed headers, CMake configuration and documentation only. No comparator library, compiler, archived research ZIP or fetched third-party binary is included. This is a scoped inventory, not an exhaustive legal/SBOM certification. Upstream licenses must be reviewed from the pinned upstream source if any external component is subsequently distributed. The MIT grant covers authorized project source; no blanket claim is made for separately archived or third-party materials.
