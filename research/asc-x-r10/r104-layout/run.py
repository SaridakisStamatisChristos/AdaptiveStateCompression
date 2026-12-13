import csv, subprocess, random, resource, sys, itertools, os
out,exe=sys.argv[1:3]
rng=random.Random(494001)
def cap(): resource.setrlimit(resource.RLIMIT_AS,(512<<20,512<<20))
fields=['family','seed','rep','op','policy','status','kind','setup_us','first_us','repeat_us','changed_us','count_us','membership_us','mixed_us','rss_kib','count_hi','count_lo','single_count_us']
tasks=list(itertools.product(range(7),(49403,49409),range(3),range(4)));rng.shuffle(tasks)
failures=0
with open(out+'.partial','x') as stream:
 w=csv.writer(stream); w.writerow(fields)
 for f,s,r,o in tasks:
  ps=['ai','aj','ak','al','r102','radix','r8','view'];rng.shuffle(ps)
  for p in ps:
   try:
    x=subprocess.run([exe,str(f),str(s),str(o),p],capture_output=True,text=True,timeout=15,preexec_fn=cap)
    raw=x.stdout.strip().split(',')
    if x.returncode==0 and raw[0]=='exact' and len(raw)==13:row=raw
    elif x.returncode==0 and x.stdout.strip()=='resource':row=['resource']
    else:row=['unexpected_failure',str(x.returncode)+': '+x.stderr.strip()[:500]];failures+=1
   except subprocess.TimeoutExpired:row=['timeout']
   w.writerow([f,s,r,o,p,*row]);stream.flush()
os.rename(out+'.partial',out)
if failures:sys.exit(1)
