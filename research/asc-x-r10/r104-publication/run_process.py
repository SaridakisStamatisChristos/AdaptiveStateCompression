import csv, subprocess, random, resource, sys, itertools
out,exe,diag=sys.argv[1:4]
def cap(): resource.setrlimit(resource.RLIMIT_AS,(512<<20,512<<20))
rng=random.Random(490001)
tasks=list(itertools.product((0,2,6),(49001,49007,49013,49019),range(7),range(4)));rng.shuffle(tasks)
fields=['family','seed','rep','op','policy','status','kind','setup_us','first_us','repeat_us','changed_us','count_us','membership_us','mixed_us','rss_kib','count_hi','count_lo','single_count_us']
with open(out,'x') as stream:
 w=csv.writer(stream);w.writerow(fields)
 for f,s,r,o in tasks:
  ps=['ad','af','view'];rng.shuffle(ps)
  for p in ps:
   try:
    x=subprocess.run([exe,str(f),str(s),str(o),p],capture_output=True,text=True,timeout=15,preexec_fn=cap)
    raw=x.stdout.strip().split(',')
    if x.returncode==0 and raw[0]=='exact' and len(raw)==13:row=raw
    elif x.returncode==0 and x.stdout.strip()=='resource':row=['resource']
    else: raise RuntimeError((f,s,r,o,p,x.stderr,x.stdout))
   except subprocess.TimeoutExpired:row=['timeout']
   w.writerow([f,s,r,o,p,*row])
with open(out+'.diag','x') as stream:
 w=csv.writer(stream)
 for s,r,o in itertools.product((49001,49007,49013,49019),range(7),range(4)):
  ps=['ad','af'];rng.shuffle(ps)
  for p in ps:
   x=subprocess.check_output([diag,str(s),str(o),'1',p],text=True).strip().split(',');x[1]=r;w.writerow(x)
