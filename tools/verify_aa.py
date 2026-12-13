"""Verify the frozen AA source closure; optionally overlay it onto the pinned benchmark tree."""
import argparse, hashlib, json, pathlib, shutil, subprocess
p=argparse.ArgumentParser()
p.add_argument("--reference", type=pathlib.Path)
args=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1]
m=json.loads((root/"tools/aa-source-manifest.json").read_text())
def blob(data):
    return hashlib.sha1(b"blob "+str(len(data)).encode()+b"\0"+data).hexdigest()
if args.reference:
    sha=subprocess.check_output(["git","-C",str(args.reference),"rev-parse","HEAD"],text=True).strip()
    if sha!=m["reference"]: raise SystemExit("wrong benchmark reference")
for h in m["headers"]:
    src=root/h["path"]
    if blob(src.read_bytes())!=h["blob"]: raise SystemExit("AA source mismatch: "+h["path"])
    if args.reference:
        dst=args.reference/h["source"]
        if blob(dst.read_bytes())!=h["blob"]: raise SystemExit("reference source mismatch: "+h["source"])
        shutil.copyfile(src,dst)
for name,target in m["forwarders"].items():
    f=root/"include/asc/detail/aa"/name
    if f.read_text()!=f'#pragma once\n#include "{target}"\n': raise SystemExit("forwarder mismatch: "+name)
print(f'AA source verified: {len(m["headers"])} exact frozen headers; {len(m["forwarders"])} include forwarders')
