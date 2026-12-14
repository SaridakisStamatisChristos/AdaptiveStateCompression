# ASC-X AA publication package

Read paper.pdf or edit paper.tex. The Markdown manuscript uses Pandoc citations with references.bib. The source-only upload candidate is ASC-X-AA-arXiv.zip. READINESS.md records remaining scientific work. The research branch contains no changes outside publication/.

## Reproduce from Git

Use a full clone of https://github.com/SaridakisStamatisChristos/AdaptiveStateCompression with reference/ascx-aa and the v16.0.0-rc1 tag available. Check out research/ascx-aa-publication. Run from publication/. For a downloaded package, use its publication directory inside a full clone at the release. Git history is required by verify.py. Standard Python suffices for reconstruction and hashing. Additional local versions were Python 3.12, pandas 2.2.3, NumPy 2.3.5, Matplotlib 3.10.8, GCC 14.2 on Linux and pdfLaTeX with BibTeX. Use a disposable checkout for regeneration. Run with Python assertions enabled and no NDEBUG for the local correctness tests.

~~~sh
sha256sum -c SHA256SUMS
python ../tools/verify_aa.py
python verify.py
python check.py
bash test.sh
python analyze.py
python audit.py
python figures.py
bash build.sh
python markdown.py
~~~

analyze.py writes observations.csv, policies.csv and ratios.csv alongside the smaller summaries. A compressed copy of those three tables is processed.zip. No extraction is needed before analysis. Compare computed tables numerically across Python versions. PDF dates, host names, timings and font serialization need not be byte-identical across machines. The checksums apply to the distributed bytes. Figure generation uses only the supplied tables and the dispatch diagram specification in figures.py.

## Source and live experiments

For the immutable benchmark code inspect commit 73e8e3cd9ab8d37a6450cac7069b5b38e382293e in a separate worktree. The released installation layout is under include/asc/detail/aa. artifacts.json maps each archive to the measurement workflow commit, digest and ID. jobs-*.json contain selected job fields. log-*.txt are line extracts. Original runs are at the repository URL followed by /actions/runs/ and the numeric ID. To recreate native measurements, inspect the workflow at the specified run head, install the pinned libraries as there, and run the matching smoke and paired commands in a new empty output directory. Apply the E/R seed substitutions only after hashing. Do not mix new timings into the preserved evidence. The offline analysis requires no CUDD or Sylvan installation.

The secondary GCC replay is on research/ascx-aa-stride-replay at 7bc9c20cda96dd891ddf430ff837b171fbc362c9. From the publication directory run the following in a fresh clone. The commands create a disposable worktree and overwrite only its pilot outputs.

~~~sh
inc="$PWD/../include"
git worktree add --detach ../../stride-reproduction 7bc9c20cda96dd891ddf430ff837b171fbc362c9
cd ../../stride-reproduction
bash publication/stride/replay.sh
AA_INCLUDE="-I$inc" python publication/stride/paths.py
cd publication/stride
python compare.py
~~~

To analyze the preserved pilot without rerunning it, just run python compare.py inside stride/. Its raw table uses ns, whereas native tables use microseconds. The two family codes 5 mean different things. No submission, merge or publication workflow is required for reproduction.

The revised Table 3 and paired Clang times are reproduced with python reconcile.py after python analyze.py. See METHODS.md and paired_gaps.csv.

The S1 revision adds a matched build study, new families, direct controls, route removals, a cache publication bound and internal adversarial checks. Start with strengthening/README.md. Run python tables.py from there after analysis. The source archive includes matched.pdf.
