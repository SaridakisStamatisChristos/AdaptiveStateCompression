from pathlib import Path as P
import sys
r=P(sys.argv[1])/'research/asc-x-r10/r104-word'
s=(r/'bench_broad.cpp').read_text()
def sub(t,a,b):
 assert t.count(a)==1,a
 return t.replace(a,b)
def cut(t,a,b,v):
 i=t.index(a);j=t.index(b,i)
 return t[:i]+v+'\n'+t[j:]
def alt(n):
 t=(r/(n+'.hpp')).read_text()
 return t[t.index('namespace ascx::'):].replace('namespace ascx::r104aa','namespace ascx::probe')
e=alt('stride_engine')
z=(r/'word_engine.hpp').read_text()
start=z.index('if(op!=Op::unite){const Words*')
end=z.index('\n            }',start)
e=sub(e,'// For arbitrary steps','if(study_switch==1){'+z.splitlines()[62]+z[start:end].replace('WordEngine','StrideEngine')+'}else{\n                // For arbitrary steps')
e=sub(e,'\n            }\n            auto avalues','\n                }\n            }\n            auto avalues')
e=sub(e,'if(large%small==0','if(study_switch!=2&&large%small==0')
e=sub(e,'if(span<1024)','if(study_switch!=3&&span<1024)')
e=sub(e,'if(n<=16)','if(study_switch!=3&&n<=16)')
w=alt('stride_session')
for a,b in [('if(recipes&&op==','if(study_switch!=4&&recipes&&op=='),('if(x.size()+y.size()<=64)','if(study_switch!=5&&x.size()+y.size()<=64)'),('if(plan(recipes_))','if(study_switch!=6&&plan(recipes_))'),('if(auto p=cache_.probe_valid','if(study_switch!=7)if(auto p=cache_.probe_valid'),('auto i=cache_.get(a.id,b.id,op,[&]{','auto compute=[&](){'),('return k;});return {owner_,i};','return k;};auto i=study_switch==7?compute():cache_.get(a.id,b.id,op,compute);return {owner_,i};')]:w=sub(w,a,b)
s=sub(s,'namespace r9b {','static int study_switch=0;\n'+e+w+'\nnamespace r9b {')
s=cut(s,'V enumerate','V oracle','')
s=cut(s,'struct Truth','template<class Query>','W wide(Count c){return c.full?W(1)<<64:W(c.low);}\n'+P('cases.hpp').read_text())
s=cut(s,'#ifdef R103_R7\nvoid local','#ifdef R9_CUDD\nvoid cudd',P('controls.hpp').read_text())
s=s.replace('k<32;','k<4096;').replace('us(t)/32','us(t)/4096')
assert s.count('us(t)/4096')==3
s=sub(s,'std::cout<<"exact,"','std::cout.precision(15);std::cout<<"exact,"')
P(sys.argv[2]).write_text(s)
