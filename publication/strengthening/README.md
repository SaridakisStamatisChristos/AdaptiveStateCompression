# S1 replication and independent calculations

The measurement design and harness are preserved at d895f939932b5e5e69108428c855c55a6a461ef4 on research/ascx-aa-strengthening. Local protocol and harness commits preceded recording. Remote checkpointing is not an external preregistration. The original implementation, adapters and full reference tree were used unchanged as inputs. The reference worktree also contained the separate publication/stride replay, outside the compilation inputs. The first compilation omitted the iterator and count conversion. Both were restored before data collection. The slot test initially used an incorrect temporary source path and was corrected. Neither issue discarded any measurements.

## Verify the preserved run

Use Python 3.12 without -O from this directory. Run python analyze_s1.py then python review.py. cells_s1.csv uses a ratio of paired times with numerator named by policy, denominator AA for direct comparisons and sham for removals. clang/gcc compares AA alone. Incomplete cells have blank estimates. Times are microseconds, membership covers a batch of 256, RSS is process high water in KiB. Single means the first count and count is mean warmed time. Cold adds setup and first on each row. Omit columns drop one seed with the original eligible cells held fixed. The independent calculation uses decimal arithmetic and ranks. It also checks the trace counts by masks for A–D and digit sets for E. Family and operation codes are zero based in protocol order, operations union, intersection, left difference and clipped addition.

## New run in a disposable clone

Use a fresh Linux x86-64 checkout of the publication branch with a writable parent for siblings ref, cudd, sylvan and lace. Provide GNU build tools, Python with pip, GCC and libstdc++ 14, Git, make, CPU 2 and empty temporary output locations. Work in a new copy to preserve raw data. The runner resumes from an existing prefix, so move the archived raw.csv aside before a new measurement.

~~~sh
bash deps.sh
bash build.sh
bash trace.sh
bash slots.sh
mv raw.csv preserved.csv
python run.py
python analyze_s1.py
python review.py
~~~

host.txt includes the Clang driver default and the explicit GNU target used. Both binaries link via g++. C libraries use one shared build. Timings and binaries depend on the machine, build paths and environment. Exact hashes apply to this recording only. The driver shuffles family, seed, repetition and operation blocks, randomizes policy order within blocks and alternates compiler order by parity. The schedule balances order approximately. It cannot remove shared-host interference. Auxiliary verification used other logical CPUs during part of the recording. No CPU frequency control, physical isolation, allocator instrumentation or hardware counters were available. Linux process high water may include startup, pre-exec state and truth generation. It is unsuitable for attributing bytes to individual representations.

The timing loop keeps the first result live, repeats it, changes the right input, measures the first result count once and repeatedly, probes membership and finally mixes two cached keys. Warm loops use 4096 calls and compiler barriers. The sorted and bitmap controls specialize for one operation, fixed left and two right indices. They retain counts and support adding the right recipe by shift and union. Their lookup avoids generic handles. The BDD wrappers use packed caches and their own count routines. Native setup includes manager startup and Sylvan sum planning. Fresh process creation and truth preparation are outside setup. See cases.hpp, controls.hpp and generate.py for exact definitions.

The separate trace uses the sham logic with counters on path entry and two new compositions, without timing. Each input record reports recipes, both counts and route visits including attempts. No trace branch is in the recorded binaries. Slot tests use the original session. Probes compare one edited route with switch zero in a separate namespace and a 16384-slot limit. Removing cache reuse retains each new publication, including priming calls, so also changes allocation. The two-key sequence issues 8196 compositions. The three original handles are additional. Peak space and time must be interpreted together. The sham itself differs from AA in capacity and compiled layout. Probe effects include downstream fallback and code generation. Resource covers caught exceptions including allocation failure. Exit failures and timeouts are separate. No missing timing is imputed.
