#!/usr/bin/env python3
"""Generate diagnostic copy; patch only pinned CUDD checkout, never production."""
import hashlib,sys
from pathlib import Path
src,dst,cudd=sys.argv[1:]
p=Path(src);data=p.read_bytes()
assert hashlib.sha256(data).hexdigest()=="b0618fdad119d17a4971e1261313f51206ab92ebce53ceb78db7de457d6218af"
s=data.decode()
def replace_once(t,a,b):
    assert t.count(a)==1,(a,t.count(a))
    return t.replace(a,b)
i=s.index("class DecisionIndex {");j=s.index("class ",s.index("\n};",i)+3)
t=s[i:j]
t=replace_once(t,"    Stats st_{};","    Stats st_{};\n    U probe_peak_=0;")
t=replace_once(t,"        Id id=used_++;","        Id id=used_++;\n        probe_peak_=std::max(probe_peak_,U(used_-2));")
t=replace_once(t,"        collections_=bundles_=0;","        collections_=bundles_=0;\n        probe_peak_=0;")
t=replace_once(t,"    U nodes()const{","    U probe_peak_slots()const{return probe_peak_;}\n    U nodes()const{")
s=s[:i]+t+s[j:]
i=s.index("class OrderedDecisionIndex {");j=s.index("\n};",i)+3
t=s[i:j]
t=replace_once(t,"    Stats st_{};","    Stats st_{};\n    U probe_peak_=0;")
t=replace_once(t,"        trials_=accepted_=0;","        trials_=accepted_=0;\n        probe_peak_=0;")
t=replace_once(t,"            used_=src.used_;","            used_=src.used_;\n            probe_peak_=std::max(probe_peak_,U(used_-2));")
t=replace_once(t,"                Id i=next++;","                Id i=next++;\n                probe_peak_=std::max(probe_peak_,U(used_-2)+U(next-2));")
t=replace_once(t,"    U nodes()const{",'''    U probe_peak_slots()const{return probe_peak_;}
    __uint128_t probe_cardinality()const{
        if(root_==0)return 0;
        if(root_==1)return __uint128_t(1)<<64;
        std::vector<__uint128_t> cnt(used_);
        auto branch=[&](Id id,unsigned start)->__uint128_t{
            if(!id)return 0;
            if(id==1)return __uint128_t(1)<<(64-start);
            return cnt[id]<<(nodes_.p[id].level-start);
        };
        for(Id i=2;i<used_;++i){
            auto n=nodes_.p[i];cnt[i]=branch(n.lo,n.level+1)+branch(n.hi,n.level+1);
        }
        return cnt[root_]<<nodes_.p[root_].level;
    }
    U nodes()const{''')
s=s[:i]+t+s[j:]
Path(dst).write_text("#include <vector>\n"+s)
p=Path(cudd)/"cudd/cuddTable.c";s=p.read_text()
needle="unique->keys++;"
assert s.count(needle)==2
s=s.replace(needle,needle+"\n    if (unique->keys > asc_probe_peak_keys) asc_probe_peak_keys = unique->keys;")
# Definition before the first function, after includes is unnecessary for unsigned long.
p.write_text("unsigned long asc_probe_peak_keys = 0;\n"+s)
print("instrumented ASC header SHA256",hashlib.sha256(Path(dst).read_bytes()).hexdigest())
print("instrumented CUDD table SHA256",hashlib.sha256(p.read_bytes()).hexdigest())
