#!/usr/bin/env python3
"""Independent exact integer SMT solver, optional. Bounded solve time.
Includes context/parse overhead; not compared as same-runtime microbenchmark.
"""
import csv,time,statistics
from pathlib import Path
from smt_check import solve,z
root=Path(__file__).resolve().parents[1]
with (root/'benchmarks/frozen-inputs.csv').open() as f, (root/'evidence/z3-benchmark.csv').open('w',newline='') as out:
 w=csv.writer(out);w.writerow(['case','n','expected','answer','elapsed_ms','timeout_ms','z3_version'])
 for row in csv.reader(f):
  name,t,cap,expected,*a=row;a=list(map(int,a));t=int(t);expected=int(expected)
  body='(set-logic QF_LIA)\n'+''.join(f'(declare-const x{i} Bool)\n' for i in range(len(a)))+'(assert (= (+ 0 '+ ' '.join(f'(ite x{i} {v} 0)' for i,v in enumerate(a))+f') {t}))'
  start=time.perf_counter();res=solve(body,1000);elapsed=(time.perf_counter()-start)*1000
  if res in ('sat','unsat'):assert (res=='sat')==bool(expected),name
  w.writerow([name,len(a),expected,res,round(elapsed,4),1000,z.Z3_get_full_version().decode()]);out.flush()
