import csv, subprocess, sys, resource, random
from pathlib import Path
binary,out=sys.argv[1:]
def limits():resource.setrlimit(resource.RLIMIT_AS,(2<<30,2<<30))
rng=random.Random(3840312)
with (Path(out)/"large.csv").open("w") as f:
 w=csv.writer(f);w.writerow(["case","seed","policy","status","exit","stdout","stderr"])
 for i in (26,27):
  for seed in range(3):
   policies=["asc","carry","fixed","auto_sift"];rng.shuffle(policies)
   for p in policies:
    try:
     x=subprocess.run([binary,"build",str(i),str(seed),p],capture_output=True,text=True,timeout=90,preexec_fn=limits)
     row=[i,seed,p,"exact" if x.returncode==0 and "DATA," in x.stdout else "resource" if x.returncode==3 else "failure",x.returncode,x.stdout,x.stderr]
    except subprocess.TimeoutExpired as e:row=[i,seed,p,"timeout","",str(e.stdout),str(e.stderr)]
    w.writerow(row);f.flush();print("LARGE",row,flush=True)
