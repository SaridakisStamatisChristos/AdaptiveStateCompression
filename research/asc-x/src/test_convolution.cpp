#include "convolution.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <set>
using namespace ascx;
int main(){std::mt19937_64 g(0xacc54);std::size_t tested=0;for(int rep=0;rep<2000;++rep){std::set<U>a,b;U scale=1+(g()%16),base=rep%3==0?MAX-1000:rep%3==1?g()%10000:0;for(int i=0;i<40;i++){U x=scale*(g()%50);if(x<=MAX-base)a.insert(base+x);b.insert(scale*(g()%50));}std::vector<U>av(a.begin(),a.end()),bv(b.begin(),b.end());std::set<U>e;for(U x:a)for(U y:b)if(x<=MAX-y)e.insert(x+y);auto r=convolution(av,bv,{2048,2048});assert(r==std::vector<U>(e.begin(),e.end()));++tested;}
std::vector<U>a,b;for(U i=0;i<5000;i++){if(i%3)a.push_back(i);if(i%5)b.push_back(i);}auto r=sumset_dispatch(a,b,{20000,100},16384);assert(r==convolution(a,b,{16384,20000}));assert(r.front()==2&&r.back()==9998);bool rejected=false;try{(void)convolution(a,b,{32,20000});}catch(const AlgebraResource&){rejected=true;}assert(rejected);std::cout<<tested<<" independent exact convolution cases, forced dispatch and resource cap PASS\n";}
