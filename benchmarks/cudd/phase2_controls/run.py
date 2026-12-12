import csv, subprocess, sys, resource, random
from pathlib import Path
binary,out=sys.argv[1:]
def limits():resource.setrlimit(resource.RLIMIT_AS,(768<<20,768<<20))
rng=random.Random(3840312)
tasks=[]
for i in [0,4]:
 for op in range(4):
  for p in ["knowledge","managed"]:tasks.append(("cache",i,op,p))
tasks.append(("mixed",0,0,"managed"))
for i in [0,2,4,5,7,8,12,13,16,20,23,24,25]:
 for p in ["batch","adaptive"]+(["direct"] if i not in (2,4,5) else []):tasks.append(("system",i,0,p))
with (Path(out)/"controls.csv").open("w") as f:
 w=csv.writer(f);w.writerow(["pair","rep","mode","case","arg","challenger","policy","status","exit","stdout","stderr"]);pair=0;failures=0
 for rep in range(30):
  order=tasks[:];rng.shuffle(order)
  for mode,i,arg,p in order:
   pair+=1;es=["carry",p];rng.shuffle(es)
   for e in es:
    try:
     x=subprocess.run([binary,mode,str(i),str(arg),e],capture_output=True,text=True,timeout=45,preexec_fn=limits)
     status="exact" if x.returncode==0 else "resource" if x.returncode==3 else "failure"
     row=[pair,rep,mode,i,arg,p,e,status,x.returncode,x.stdout,x.stderr]
    except subprocess.TimeoutExpired as ex:row=[pair,rep,mode,i,arg,p,e,"timeout","",str(ex.stdout),str(ex.stderr)]
    failures+=row[7]=="failure";w.writerow(row);f.flush();print("CONTROL",row,flush=True)
   if failures:sys.exit(1)
