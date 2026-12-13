import csv, subprocess, random, resource, sys, os
out,exe,mode,family=sys.argv[1:5]
rng=random.Random(493177+int(family))
def cap(): resource.setrlimit(resource.RLIMIT_AS,(512<<20,512<<20))
tasks=[(int(family),s,r,o) for s in (49331,49337,49339) for r in range(3) for o in range(4)]
rng.shuffle(tasks);bad=0
with open(out+'.partial','x') as stream:
 w=csv.writer(stream);w.writerow(['family','seed','rep','task','policy','status','setup_us','operation_us','rss_kib','checks'])
 for f,s,r,o in tasks:
  policies=['ai','p_session','r8','r9','adaptive','recipe','r104']+(['j_materialize'] if o==3 else [])+(['carry'] if mode=='cudd' else ['sylvan1','sylvan4'] if mode=='sylvan' else []);rng.shuffle(policies)
  for p in policies:
   try:
    x=subprocess.run([exe,str(f),str(s),str(o),p],capture_output=True,text=True,timeout=15,preexec_fn=cap);a=x.stdout.strip().split(',')
    if x.returncode==0 and a[0]=='exact' and len(a)==5:row=a
    elif x.returncode==0 and a==['resource']:row=a
    else:row=['failure',x.stderr[:500]];bad+=1
   except subprocess.TimeoutExpired:row=['timeout']
   w.writerow([f,s,r,o,p,*row]);stream.flush()
os.rename(out+'.partial',out)
if bad:sys.exit(1)
