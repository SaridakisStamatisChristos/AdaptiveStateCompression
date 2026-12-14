import json, hashlib, zipfile, subprocess, collections
from pathlib import Path as P
H=lambda b:hashlib.sha256(b).hexdigest()
ref='73e8e3cd9ab8d37a6450cac7069b5b38e382293e'
release='17c4253f06dbd9f5fa78003dda0d42b2e0321888'
git=lambda path,rev=ref:subprocess.check_output(['git','show',rev+':'+path])
files={}
for row in json.loads(git('tools/aa-source-manifest.json',release))['headers']:
 b=git(row['source'])
 assert git(row['path'],release)==b and hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()==row['blob']
 print(row['source'],H(b))
checks=collections.Counter()
arts=json.load(open('artifacts.json'))
assert len(set(a['id'] for a in arts))==72
for a in arts:
 path=P('raw',str(a['id'])+'.zip')
 assert 'sha256:'+H(path.read_bytes())==a['digest']
 z=zipfile.ZipFile(path)
 assert z.testzip() is None
 if 'paired.csv' not in z.namelist():
  print(a['name'],z.read(z.namelist()[0]).decode());continue
 assert z.read('environment.txt').decode().splitlines()[0]==ref
 for name in ['SHA256SUMS','SOURCE.sha256','HOLDOUT.sha256','AUDIT-SOURCE.sha256']:
  if name not in z.namelist():continue
  for line in z.read(name).decode().splitlines():
   h,p=line.split()
   if name=='SHA256SUMS':b=z.read(p.removeprefix('./'))
   elif name=='AUDIT-SOURCE.sha256':b=git(p[3:],a['workflow_run']['head_sha'])
   else:
    if p not in files:files[p]=git(p)
    b=files[p]
    if name.startswith('HOLD'):b=b.replace(b'(48601,48607,48611)',b'(69203,69209,69217)').replace(b'(48600,)',b'(69200,)')
   assert H(b)==h,(name,p,a['id'])
   checks[name]+=1
print(len(arts),checks)
