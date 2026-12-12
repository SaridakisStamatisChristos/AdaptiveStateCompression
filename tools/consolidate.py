#!/usr/bin/env python3
"""Deterministic standalone header generation from the maintained modules."""
from pathlib import Path
import argparse, hashlib
R=Path(__file__).resolve().parents[1]
D=R/'include/asc/detail'
NAMES=['budget','state_storage','exponential','execution','reductions','digit_planning','coordinates','factor_compilers','symbolic_kernel','decision_index','hybrid','solver','witness','witness_index','knowledge','ordering','digest','managed','batch','adaptive']
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--extract',action='store_true');p.add_argument('--check',action='store_true');args=p.parse_args()
 if args.extract:
  p.error('Maintained modules are the source of truth; historical extraction is in the RC1 archive')
 chunks=[]
 for name in NAMES:
  s=(D/(name+'.hpp')).read_text();assert s.startswith('#pragma once\nnamespace asc {\n') and s.endswith('}\n');chunks.append(s[len('#pragma once\nnamespace asc {\n'):-2])
 out=(D/'prelude.hpp').read_text()+(D/'prelude_threads.hpp').read_text().removeprefix('#pragma once\n')+'namespace asc {\n'+''.join(chunks)+'}\n'
 f=R/'asc.hpp'
 if args.check:
  assert f.read_text()==out,'standalone out of sync'
 else:f.write_text(out)
 print('Standalone SHA256',hashlib.sha256(out.encode()).hexdigest())
 mini=(D/'prelude.hpp').read_text()+'namespace asc {\n'+''.join(chunks[NAMES.index(n)] for n in ('budget','symbolic_kernel','decision_index','witness_index','ordering'))+'}\n'
 f=R/'asc-symbolic.hpp'
 if args.check:
  assert f.read_text()==mini,'symbolic standalone out of sync'
 else:f.write_text(mini)
 print('Symbolic SHA256',hashlib.sha256(mini.encode()).hexdigest())
