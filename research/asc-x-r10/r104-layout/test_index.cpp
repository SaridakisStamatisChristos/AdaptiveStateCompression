#include "sparse_index.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace ascx;
int main(){std::mt19937_64 g(0x494999);size_t probes=0;for(unsigned t=0;t<1000;++t){std::vector<U> v;size_t n=t%13==0?0:t%257;for(size_t i=0;i<n;++i)v.push_back(t%4==0?g():t%4==1?MAX-g()%4096:t%4==2?g()%4096:((g()%8)<<58)+(g()%64));std::sort(v.begin(),v.end());v.erase(std::unique(v.begin(),v.end()),v.end());for(auto m:{r104an::Sparse::Mode::radix,r104an::Sparse::Mode::hash,r104an::Sparse::Mode::automatic}){r104an::Sparse z(v,m,256);assert(z.count()==(Count{v.size(),false}));for(U x:v){assert(z.query(x));++probes;}for(unsigned k=0;k<256;++k){U x=k%3==0?g():k%3==1?g()%4096:MAX-g()%4096;assert(z.query(x)==std::binary_search(v.begin(),v.end(),x));++probes;}}}std::vector<U> v;for(U i=0;i<262144;++i)v.push_back(i*65537);r104an::Sparse z(v,r104an::Sparse::Mode::radix);for(U x:v){assert(z.query(x)&&!z.query(x+1));probes+=2;}std::cout<<probes<<" exact sparse index probes PASS\n";}
