import csv, subprocess, random, resource, sys
out,exe,mode,family,phase=sys.argv[1:6]
rng=random.Random(934217)
def cap(): resource.setrlimit(resource.RLIMIT_AS,(512<<20,512<<20))
seeds=(48001,48007,48013) if phase=='full' else (48017,)
reps=3 if phase=='full' else 1
tasks=[(int(family),s,r,o) for s in seeds for r in range(reps) for o in (0,3)]
rng.shuffle(tasks);bad=0
with open(out,'x') as stream:
 w=csv.writer(stream);w.writerow(['family','seed','rep','task','policy','status','setup_us','operation_us','rss_kib','checks'])
 for f,s,r,o in tasks:
  policies=['r8','r9','adaptive','recipe','r104','q']+(['j_materialize'] if o==3 else [])+(['carry'] if mode=='cudd' else ['sylvan1','sylvan4'] if mode=='sylvan' else []);rng.shuffle(policies)
  for p in policies:
   try:
    x=subprocess.run([exe,str(f),str(s),str(o),p],capture_output=True,text=True,timeout=15,preexec_fn=cap);a=x.stdout.strip().split(',')
    if x.returncode==0 and a[0]=='exact' and len(a)==5:row=a
    elif x.returncode==0 and a==['resource']:row=a
    else:row=['failure',x.stderr[:500]];bad+=1
   except subprocess.TimeoutExpired:row=['timeout']
   w.writerow([f,s,r,o,p,*row]);stream.flush()
if bad:sys.exit(1)
