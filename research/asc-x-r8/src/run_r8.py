import csv, subprocess, random, resource, sys, pathlib
out=pathlib.Path(sys.argv[1]); exe=sys.argv[2]; native=len(sys.argv)>3 and sys.argv[3]=='native'; families=range(7) if len(sys.argv)<5 else [int(sys.argv[4])];rng=random.Random(31006)
def cap(): resource.setrlimit(resource.RLIMIT_AS,(512<<20,512<<20))
policies=['portfolio','r8','r8_batch','adaptive','radix']+(['carry','native','auto_sift','auto_window','post'] if native else [])
failures=0
with out.open('x') as stream:
 w=csv.writer(stream); w.writerow(['family','seed','rep','policy','status','kind','setup_us','build_us','post_us','count_us','first_query_us','warm_query_us','rss_kib','count']);
 tasks=[(f,s,r) for f in families for s in (401,503,607) for r in range(10)];rng.shuffle(tasks)
 for f,s,r in tasks:
  rng.shuffle(policies)
  for p in policies:
   try:
    x=subprocess.run([exe,str(f),str(s),p],capture_output=True,text=True,timeout=15,preexec_fn=cap)
    raw=x.stdout.strip().split(',')
    if x.returncode==0 and raw[0]=='exact' and len(raw)==10: row=raw
    elif x.returncode==0 and x.stdout.strip()=='resource':row=['resource']
    elif x.returncode==1 and x.stderr.strip() in ('cardinality','query','timed hits','positive','count','unexpected full'):row=['semantic_failure',x.stderr.strip()];failures+=1
    else:row=['execution_failure',str(x.returncode)+': '+x.stderr.strip()[:500]];failures+=1
   except subprocess.TimeoutExpired:row=['timeout']
   except OSError as e:row=['infrastructure_failure',str(e)];failures+=1
   w.writerow([f,s,r,p,*row]);stream.flush()
if failures:sys.exit(1)
