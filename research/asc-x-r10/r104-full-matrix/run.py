import csv, subprocess, random, resource, sys, itertools, os
out,exe,r7exe,mode,family=sys.argv[1:6]
family=int(family)
seeds=(49301,49307,49309); reps=3
rng=random.Random(493127+family)
def cap(): resource.setrlimit(resource.RLIMIT_AS,(512<<20,512<<20))
base=['ai','ah','ag','ad','aa','p','n','l','k','r','s','r102','r101','r10','i','j','f','d','g','r8','r7','radix','view','plan','cache','graph','adaptive']
fields=['family','seed','rep','op','policy','status','kind','setup_us','first_us','repeat_us','changed_us','count_us','membership_us','mixed_us','rss_kib','count_hi','count_lo','single_count_us']
tasks=list(itertools.product([family],seeds,range(reps),range(4)));rng.shuffle(tasks)
failures=0
with open(out+'.partial','x') as stream:
 w=csv.writer(stream); w.writerow(fields)
 for f,s,r,o in tasks:
  ps=base.copy() if mode=='historical' else ['ai','ah','ad','aa','p']+(['carry','carry_cache','carry_direct','carry_packed']+(['fused','unfused'] if o==3 else []) if mode=='cudd' else ['sylvan1','sylvan4','sylvan_cache','sylvan_direct','sylvan_packed']);rng.shuffle(ps)
  for p in ps:
   try:
    x=subprocess.run([r7exe if p=='r7' else exe,str(f),str(s),str(o),p],capture_output=True,text=True,timeout=15,preexec_fn=cap)
    raw=x.stdout.strip().split(',')
    if x.returncode==0 and raw[0]=='exact' and len(raw)==13:row=raw
    elif x.returncode==0 and x.stdout.strip()=='resource':row=['resource']
    elif x.returncode==1 and x.stderr.strip() in ('cardinality mismatch','positive mismatch','probe mismatch','batch mismatch'):row=['semantic_failure',x.stderr.strip()];failures+=1
    else:row=['execution_failure',str(x.returncode)+': '+x.stderr.strip()[:500]];failures+=1
   except subprocess.TimeoutExpired:row=['timeout']
   except OSError as e:row=['infrastructure_failure',str(e)];failures+=1
   w.writerow([f,s,r,o,p,*row]);stream.flush()
os.rename(out+'.partial',out)
if failures:sys.exit(1)
