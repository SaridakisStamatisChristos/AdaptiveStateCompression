# ASC-X AA — selected algebra engine (integrated on main)

AA is the selected reference implementation for new exact reachability-set algebra applications. Existing v15 solver and symbolic APIs are preserved, not redirected or removed. The public alias is exactly `ascx::r104aa::Session<true,true,true>`. No later experimental candidate is included.

```cpp
#include <asc/aa.hpp>
int main() {
  asc::aa::Session s({{2,4},{3,6}});
  auto result=s.compose(s.operand(0),s.operand(1),asc::aa::Op::unite);
  return s.query(result,9) && s.count(result).low==6 ? 0 : 1;
}
```

C++20; use `-Iinclude` or link `ASC::aa` after `find_package(ASC 16 CONFIG REQUIRED)`. The normal build enables AA; standalone symbolic-only installs keep their previous behavior unless explicitly configured with `-DASC_BUILD_AA=ON`. The legacy standalone `asc.hpp` remains the v15 implementation. Session handles belong to their issuing session. Results remain live until session destruction; bounded materialization, capacity and symbolic fallback may refuse work rather than return approximate answers. Witness, split and append require original recipe provenance. Resource exceptions from underlying representations can propagate.

Source anchor: 73e8e3cd9ab8d37a6450cac7069b5b38e382293e. The 26 implementation headers are byte-identical Git blobs from that commit; 11 forwarding headers only resolve original include paths in the installed layout. Verify with `python3 tools/verify_aa.py`. No AB–AO source is vendored.

Original native GCC evidence: [14/14 jobs](https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/49130744904), all 52 comparable mixed cells won. Fresh GCC/Clang native results and remaining performance limitations are documented in [the native CI audit](AA-NATIVE-CI-AUDIT.md). Complete historical gates, lifecycle and memory performance qualification remain open. This integration is not a universal SOTA claim or an assertion that all R10.4 gates passed. The v16.0.0-rc1 packaging decision preserves the exact AA implementation. The owner authorized MIT licensing within their rights; publication is gated by release CI. See [release readiness](V16-RC1-RELEASE.md).
