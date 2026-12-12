import csv, subprocess, random, resource, sys
out,exe,mode,family,phase=sys.argv[1:6]; families=range(7) if family=='all' else [int(family)]; rng=random.Random(31010)
def cap(): resource.setrlimit(resource.RLIMIT_AS,(512<<20,512<<20))
policies=['r8','r9','adaptive']+(['carry'] if mode=='cudd' else ['sylvan1','sylvan4'] if mode=='sylvan' else []); seeds=(1801,1901,2003); reps=10
if phase=='smoke':seeds=(1801,);reps=1
failures=0
with open(out,'x') as stream:
 w=csv.writer(stream); w.writerow(['family','seed','rep','task','policy','status','setup_us','op_us','rss_kib','checks'])
 tasks=[(f,s,r,o) for f in families for s in seeds for r in range(reps) for o in [0,2]];rng.shuffle(tasks)
 for f,s,r,o in tasks:
  rng.shuffle(policies)
  for p in policies:
   try:
    x=subprocess.run([exe,str(f),str(s),str(o),p],capture_output=True,text=True,timeout=15,preexec_fn=cap);raw=x.stdout.strip().split(',')
    if x.returncode==0 and raw[0]=='exact' and len(raw)==5:row=raw
    elif x.returncode==0 and x.stdout.strip()=='resource':row=['resource']
    elif x.returncode==1 and x.stderr.strip() in ('split answer','split witness','witness indices','witness value','prefix witness','missing witness','conversion mismatch','conversion count','append count','append positive','append probe'):row=['semantic_failure',x.stderr.strip()];failures+=1
    else:row=['execution_failure',str(x.returncode)+': '+x.stderr.strip()[:500]];failures+=1
   except subprocess.TimeoutExpired:row=['timeout']
   except OSError as e:row=['infrastructure_failure',str(e)];failures+=1
   w.writerow([f,s,r,o,p,*row]);stream.flush()
if failures:sys.exit(1)
