# Initial native comparison, completed

Run: https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression/actions/runs/48986636663
Commit: 32fded2c8b4593595fbd50a8092e66c407fdd6b5
CUDD revision: f54f533303640afd5dbe47a05ebeabb3066f2a25
Artifact: cudd-qualification-evidence (16621693827; SHA-256 38a38e884125bf3e7df80824408933c590f6fc492ca45c2b85447179deb6400e).

The previous run 48986513158 failed during the upstream build because generated CUDD build files required aclocal-1.14. Regenerating build files via autoreconf -fi fixed it; no comparator or workloads were changed. The successful run reported 1,000 cases, 171,984 membership probes, 384,384 algebra probes and 126/126 exact benchmark trials. This directory preserves machine-readable results extracted from the successful job log. The original artifact retains full environment evidence.

Cold fixed-order construction geometric mean CUDD adapter time / ASC time: 21.143x (14 cases, ratios of 3-trial medians). Fixed-order query ratio 2.577x. Whole-process peak RSS ratio 1.568x. Cold build includes manager initialization; these ratios do not isolate kernel costs. RSS includes oracle and verification allocations. Internal-byte fields represent different accounting models; they are not directly comparable. CUDD sifting wins on correlated-bit diagram size (12 pairs: 76 versus ASC 6,184 under its bounded search). Native CUDD complements reduce bridge_32 by one node. No general CUDD superiority/inferiority or novelty claim follows.
