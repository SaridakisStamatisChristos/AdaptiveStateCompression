import os,random,subprocess,csv,time,resource,sys,math,itertools
from pathlib import Path
out=Path(os.environ.get('OUT','/tmp/s1'))
os.sched_setaffinity(0,{2})
assert os.sched_getaffinity(0)=={2}
rng=random.Random(381415)
def plan(f,o):
 p=['aa','bits','vector','carry_packed','sylvan_packed','sham']
 if f<4:
  p+=['inline']
  if o==3:p+=['concat','stack']
  else:
   p+=['cache']
   if f<2:p+=['stride' if not f else 'word']
 else:p+=['view']
 return p
def schedule():
 tasks=list(itertools.product(range(5),range(827401,827407),range(3),range(4)))
 rng.shuffle(tasks)
 for f,s,r,o in tasks:
  p=plan(f,o);rng.shuffle(p)
  for j,v in enumerate(p):
   for cc in (['gcc','clang'] if (s+r+o+j)%2 else ['clang','gcc']):
    yield f,s,r,o,v,cc
def cap():resource.setrlimit(resource.RLIMIT_AS,(1<<30,1<<30))
cols='family seed rep op policy compiler status kind setup first repeat changed count membership mixed rss hi lo single note'.split()
path=Path('raw.csv')
prev=list(csv.DictReader(path.open())) if path.exists() else []
with path.open('a') as h:
 w=csv.writer(h)
 if not prev:w.writerow(cols)
 for i,k in enumerate(schedule()):
  if i<len(prev):
   assert list(map(str,k))==[prev[i][j] for j in cols[:6]]
   continue
  f,s,r,o,v,cc=k
  try:
   a=subprocess.run([out/cc,str(f),str(s),str(o),v],timeout=12,preexec_fn=cap,text=True,capture_output=True)
   row=a.stdout.strip().split(',')
   if a.returncode or (row!=['resource'] and (len(row)!=13 or row[0]!='exact' or row[1]!=v or not all(math.isfinite(float(z)) and float(z)>0 for z in row[2:10]+row[12:]))):
    row=['failure']+['']*12+[str(a.returncode)+' '+a.stderr[:180]+' '+a.stdout[:180]]
  except subprocess.TimeoutExpired:row=['timeout']
  w.writerow(list(k)+row+['']*(14-len(row)));h.flush()
