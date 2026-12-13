import csv, subprocess, random, resource, sys
out,exe,r7exe,mode,family,phase=sys.argv[1:7]
families=range(7) if family=='all' else [int(family)]
rng=random.Random(923117)
def cap(): resource.setrlimit(resource.RLIMIT_AS,(512<<20,512<<20))
base=['r7','r8','plan','view','cache','r10','r101','r102','radix','adaptive','d','f','g','i','j','k','l','n','p']
seeds=(47003,47017,47023); reps=3
if phase=='smoke': seeds=(47001,); reps=1
failures=0
with open(out,'x') as stream:
 w=csv.writer(stream); w.writerow(['family','seed','rep','op','policy','status','kind','setup_us','first_us','repeat_us','changed_us','count_us','membership_us','mixed_us','rss_kib','count_hi','count_lo'])
 tasks=[(f,s,r,o) for f in families for s in seeds for r in range(reps) for o in range(4)];rng.shuffle(tasks)
 for f,s,r,o in tasks:
  policies=base+(['carry','carry_direct','carry_packed']+(['fused'] if o==3 else []) if mode=='cudd' else ['sylvan1','sylvan4','sylvan_direct','sylvan_packed'] if mode=='sylvan' else []);rng.shuffle(policies)
  for p in policies:
   try:
    x=subprocess.run([r7exe if p=='r7' else exe,str(f),str(s),str(o),p],capture_output=True,text=True,timeout=15,preexec_fn=cap)
    raw=x.stdout.strip().split(',')
    if x.returncode==0 and raw[0]=='exact' and len(raw)==12:row=raw
    elif x.returncode==0 and x.stdout.strip()=='resource':row=['resource']
    elif x.returncode==1 and x.stderr.strip() in ('cardinality mismatch','positive mismatch','probe mismatch','batch mismatch'):row=['semantic_failure',x.stderr.strip()];failures+=1
    else:row=['execution_failure',str(x.returncode)+': '+x.stderr.strip()[:500]];failures+=1
   except subprocess.TimeoutExpired:row=['timeout']
   except OSError as e:row=['infrastructure_failure',str(e)];failures+=1
   w.writerow([f,s,r,o,p,*row]);stream.flush()
if failures:sys.exit(1)
