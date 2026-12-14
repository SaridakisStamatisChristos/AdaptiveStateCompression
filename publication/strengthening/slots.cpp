#include <set>
#include "stride_session.hpp"
#include <iostream>
using namespace ascx;
using S=r104aa::Session<true,true,true>;
void check(bool v){if(!v)throw std::runtime_error("slot or count mismatch");}
int main(){
 for(size_t n=1;n<=6;n++){
  std::vector<std::vector<U>> w(n,{1});
  size_t k=(5*n*n-n)/2;
  S s(w,n+2*k);
  for(unsigned epoch=0;epoch<2;epoch++){
   std::set<size_t> seen;
   for(unsigned rep=0;rep<2;rep++)for(unsigned i=0;i<n;i++)for(unsigned j=0;j<n;j++)
   for(unsigned o=0;o<4;o++){
    auto z=s.compose(s.operand(i),s.operand(j),Op(o));
    check(s.count(z).low==(o==3?3:o==2?0:2));
    if(i==j&&o<2)check(z.id==i);
    else{check(z.id>=n+epoch*k&&z.id<n+(epoch+1)*k);seen.insert(z.id);}
   }
   check(seen.size()==k);s.clear_cache();
  }
  try{s.compose(s.operand(0),s.operand(0),Op::difference);check(false);}catch(const AlgebraResource&){}
  std::cout<<n<<" originals, "<<k<<" slots per epoch, refusal after two epochs\n";
 }
 S s({{1},{1}});
 for(size_t i=2;i<1024;i++){
  auto z=s.compose(s.operand(0),s.operand(1),Op::unite);check(z.id==i);s.clear_cache();
 }
 try{s.compose(s.operand(0),s.operand(1),Op::unite);check(false);}catch(const AlgebraResource&){}
 std::cout<<"1022 publications followed by refusal on one key\n";
}
