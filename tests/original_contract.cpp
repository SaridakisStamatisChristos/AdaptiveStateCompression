#include "history/asc-v2.0(1).hpp"
#include <vector>
#include <array>
#include <iostream>
#include <cstdlib>
using namespace asc;
int main(){std::vector<U> a;std::array<Mode,18> modes={"auto","trained","noshift","threshold","dense","runs","sparse","local","direct","static","basic","nooffset","noband","full","credit","free","nomargin","predict"};U checks=0,resource=0;
auto visit=[&](auto&&self,int n,U lo)->void{if(n){for(U x=lo;x<=7;++x){a.push_back(x);self(self,n-1,x);a.pop_back();}return;}U ref=1;for(U x:a)ref|=ref<<x;for(U t=0;t<=31;++t)for(U cap:{U(0),U(64),U(4096)})for(auto mode:modes){Stats s;auto q=evaluate(a,t,cap,mode,s);++checks;resource+=q==Answer::resource;if(q==Answer::invalid||s.live||s.peak>cap||(q!=Answer::resource&&(q==Answer::yes)!=bool((ref>>t)&1))){std::cerr<<"FAIL original "<<t<<' '<<cap<<' '<<mode<<'\n';std::exit(1);}}};for(int n=0;n<=5;++n)visit(visit,n,0);std::cout<<"original_checks="<<checks<<" resource="<<resource<<" mismatches=0\n";}
