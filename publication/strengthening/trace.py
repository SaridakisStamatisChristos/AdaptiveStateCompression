from pathlib import Path
import sys
p=Path(sys.argv[1])
s=(p/'study.cpp').read_text().split('int main(int argc')[0]
s=s.replace('static int study_switch','static int hits[7];static int study_switch')
for i,a in enumerate(['if(study_switch==1){','if(study_switch!=2&&large%small','if(study_switch!=3&&span<1024){','if(study_switch!=3&&n<=16){','try{auto& x=recipes_','if(view_)results_.emplace_back','if(study_switch!=5&&x.size()+y.size()<=64){']):
 assert s.count(a)==1
 if i==0:s=s.replace(a,'hits[0]++;'+a)
 elif i==5:s=s.replace(a,'if(view_)hits[5]++,results_.emplace_back')
 else:
  j=s.index('{',s.index(a))+1
  s=s[:j]+'hits['+str(i)+']++;'+s[j:]
s+=r"""
int main(){
using namespace r9b;
for(int f=0;f<5;f++)for(int seed=827401;seed<=827406;seed++)
for(int o=0;o<4;o++){
 auto op=Op(o);auto c=create(f,seed,op);
 std::fill_n(hits,7,0);
 probe::Session<true,true,true> x({c.w.begin(),c.w.end()},16384);
 std::cout<<f<<","<<seed<<","<<o;
 for(auto& recipe:c.w){std::cout<<",";for(auto u:recipe)std::cout<<u<<" ";}
 for(int j:{1,2}){auto z=x.compose(x.operand(0),x.operand(j),op);std::cout<<","<<x.count(z).low;}
 for(auto h:hits)std::cout<<","<<h;
 std::cout<<"\n";
}}
"""
(p/'trace.cpp').write_text(s)
