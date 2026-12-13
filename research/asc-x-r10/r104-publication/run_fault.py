import csv, subprocess, random, sys, itertools
out,exe=sys.argv[1:3];rng=random.Random(490001);tasks=list(itertools.product((49001,49007,49013,49019),range(7),range(4)));rng.shuffle(tasks)
with open(out,'x') as stream:
 w=csv.writer(stream);w.writerow(['seed','rep','op','policy','changed_us','minor','major','voluntary','involuntary'])
 for s,r,o in tasks:
  ps=['ad','af','view'];rng.shuffle(ps)
  for p in ps:
   x=subprocess.run([exe,'6',str(s),str(o),p],capture_output=True,text=True,timeout=15,check=True)
   row=x.stdout.strip().split(',');fault=x.stderr.strip().split(',');assert len(row)==13 and row[0]=='exact' and len(fault)==5 and fault[0]=='changed_faults',(row,fault)
   w.writerow([s,r,o,p,row[5],*fault[1:]])
