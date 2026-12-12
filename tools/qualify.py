#!/usr/bin/env python3
"""Compile and execute immutable archived suites or their current-header ports.
Use --full-history for all archived test sources, --quick for their original quick mode.
Each job independently logs command, stdout/stderr, exit code and timeout.
"""
import argparse, concurrent.futures, csv, hashlib, os, re, subprocess, tempfile, time
from pathlib import Path
R=Path(__file__).resolve().parents[1]
H=R/'history'; E=R/'evidence'
P=argparse.ArgumentParser();P.add_argument('--scope',choices=['history','current'],required=True);P.add_argument('--full-history',action='store_true');P.add_argument('--quick',action='store_true');P.add_argument('--workers',type=int,default=2);P.add_argument('--timeout',type=int,default=90);P.add_argument('--compiler',default=os.getenv('CXX','g++'));P.add_argument('--select',default='');a=P.parse_args()
# Select one latest port for every named suite; identical older copies are preserved.
versions=sorted((p for p in H.iterdir() if p.is_dir()),key=lambda p:tuple(map(int,p.name.split('v')[1].split('.'))))
latest={}; hist=[]
for v in versions:
 files=sorted(p for p in v.rglob('*.cpp') if 'test' in p.stem or 'holdout' in p.stem)
 for p in files:
  name=p.stem.removeprefix('inherited-')
  latest[name]=p
 if a.full_history:hist+=files
 else:
  # Native new suite for the checkpoint; early versions include base solver.
  version=v.name.split('v')[1];major=version.split('.')[0]; choices={'2':'test','3':'new-structural-test' if version=='3.1' else 'structural-test','4':'decomposition-test','5':'planner-test'}
  stem=choices.get(major,'v'+major+'-test')
  hist+=[p for p in files if p.stem==stem]
  if not any(p.stem==stem for p in files):hist+=files[:1]
if a.scope=='current':jobs=list(latest.values())
else:jobs=hist
if a.select:jobs=[p for p in jobs if re.search(a.select,str(p.relative_to(H)))]
label=a.scope+('-all' if a.full_history else '')+('-quick' if a.quick else '-full')
logdir=E/label;logdir.mkdir(exist_ok=True)
def run(p):
 name=str(p.relative_to(H)).replace('/','__').removesuffix('.cpp');log=logdir/(name+'.log');start=time.monotonic();state='ERROR';ret=-1
 with tempfile.TemporaryDirectory() as tmp:
  t=Path(tmp);src=p
  if a.scope=='current':
   src=t/p.name;src.write_text(re.sub(r'#include "asc-v[^"\n]+\.hpp"','#include "asc.hpp"',p.read_text(),count=1))
  exe=t/'test';cmd=[a.compiler,'-std=c++20','-O2','-pthread','-I',str(R),'-I',str(p.parent),str(src),'-o',str(exe)]
  with log.open('w') as f:
   f.write('CURRENT_HEADER_SHA256 '+hashlib.sha256((R/'asc.hpp').read_bytes()).hexdigest()+'\n' if a.scope=='current' else '')
   f.write('SOURCE '+str(p.relative_to(R))+'\nSHA256 '+hashlib.sha256(p.read_bytes()).hexdigest()+'\nCOMMAND '+repr(cmd)+'\n');f.flush()
   try:
    r=subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,timeout=a.timeout);ret=r.returncode
    if ret:state='COMPILE_FAIL'
    else:
     cmd=[str(exe)]+(['quick'] if a.quick else []);f.write('RUN '+repr(cmd)+'\n');f.flush();r=subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,timeout=a.timeout);ret=r.returncode;state='PASS' if ret==0 else 'FAIL'
   except subprocess.TimeoutExpired:state='TIMEOUT'
   f.write(f'RESULT {state} {ret}\n')
 elapsed=round(time.monotonic()-start,3);print(name,state,elapsed,flush=True);return (str(p.relative_to(R)),state,ret,elapsed,str(log.relative_to(R)))
with concurrent.futures.ThreadPoolExecutor(max_workers=a.workers) as pool, (E/(label+'.csv')).open('w',newline='') as out:
 w=csv.writer(out);w.writerow(['source','status','exit','seconds','log']);out.flush()
 for result in pool.map(run,jobs):w.writerow(result);out.flush()
