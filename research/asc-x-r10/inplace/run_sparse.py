import csv, subprocess, random, resource, sys
out,exe=sys.argv[1:3]; rng=random.Random(31010)
def cap(): resource.setrlimit(resource.RLIMIT_AS,(512<<20,512<<20))
pols=['r8','radix','adaptive','fast_auto','ip_radix','ip_hash','ip_auto','ip_cold']; tasks=[(f,s,r) for f in range(7) for s in (2801,2903,3001) for r in range(10)];rng.shuffle(tasks);bad=0
with open(out,'x') as stream:
 w=csv.writer(stream); w.writerow(['family','seed','rep','policy','status','kind','setup_us','build_us','post_us','count_us','first_query_us','warm_query_us','rss_kib','count'])
 for f,s,r in tasks:
  rng.shuffle(pols)
  for p in pols:
   try:
    x=subprocess.run([exe,str(f),str(s),p],capture_output=True,text=True,timeout=15,preexec_fn=cap);a=x.stdout.strip().split(',')
    if x.returncode==0 and a[0]=='exact' and len(a)==10:row=a
    elif x.returncode==0 and a==['resource']:row=a
    else:row=['failure',x.stderr[:500]];bad+=1
   except subprocess.TimeoutExpired:row=['timeout']
   w.writerow([f,s,r,p,*row]);stream.flush()
if bad:sys.exit(1)
