#include "asc-v14.0.hpp"
#include <vector>
#include <fstream>
#include <iostream>
#include <string_view>
using namespace asc;
int main(int argc,char** argv){if(argc!=3)return 1;ManagedKnowledgeStore s(4ULL<<20);using H=ManagedKnowledgeStore::Handle;std::array<H,3> roots;
 std::vector<U> a{1,2,4,8},b{3,5,11};
 if(std::string_view(argv[1])=="write"){
  roots[0]=s.compile(a);roots[1]=s.compile(b);roots[2]=s.compose(roots[0],roots[1],SetOp::minkowski);
  std::vector<std::byte> bytes(s.checkpoint_size(roots));if(!s.write_checkpoint(roots,bytes))return 2;
  std::ofstream out(argv[2],std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());return out?0:3;
 }
 if(std::string_view(argv[1])!="read")return 1;
 std::ifstream in(argv[2],std::ios::binary|std::ios::ate);auto length=in.tellg();if(length<0||length>24+12*262142+4*256+32)return 4;std::vector<std::byte> bytes(static_cast<std::size_t>(length));in.seekg(0);in.read(reinterpret_cast<char*>(bytes.data()),length);if(!in||!s.restore_checkpoint_trusted(bytes,roots))return 5;
 // Independently enumerate the original three small reachability functions.
 for(unsigned k=0;k<3;++k){auto weights=k==0?a:b;if(k==2)weights.insert(weights.end(),a.begin(),a.end());
  for(U t=0;t<40;++t){bool yes=false;for(U m=0;m<(U(1)<<weights.size());++m){U total=0;for(U j=0;j<weights.size();++j)if((m>>j)&1)total+=weights[j];yes|=total==t;}if(s.query(roots[k],t)!=(yes?Answer::yes:Answer::no))return 6;}}
 std::cout<<"cross_process_membership_checks=120 mismatches=0\n";
}
