#ifdef BASELINE
#include "asc-rc1-frozen.hpp"
#else
#include "asc/asc.hpp"
#endif
#include <vector>
#include <numeric>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;
int main(int argc,char**argv){
  std::mt19937_64 rng(20261212); U n=argc>1?std::strtoull(argv[1],nullptr,10):300;
  bool mixed=argc>2&&std::string_view(argv[2])=="mixed";
  U failures=0, input_fail=0, checks=0, recovered=0; constexpr U cap=64ULL<<20;
  for(U i=0;i<n;++i){
    std::vector<U> a(mixed?1+rng()%10:10),b(mixed?1+rng()%10:10);for(auto& x:a)x=1+rng()%999;for(auto& x:b)x=1+rng()%999;
    KnowledgeStore s(cap);auto x=s.compile(a),y=s.compile(b);
    if(!s.contains(x)||!s.contains(y)){++input_fail;continue;}
    auto z=s.compose(x,y,SetOp::minkowski);
    if(!s.contains(z)){++failures;continue;}
#ifndef BASELINE
    recovered+=s.metrics().scratch_retries;
#endif
    U t=std::accumulate(a.begin(),a.end(),U(0))+std::accumulate(b.begin(),b.end(),U(0));
    std::vector<unsigned char> d(t+1);d[0]=1;
    for(auto* v:{&a,&b})for(U w:*v)for(U q=t+1;q-->w;)d[q]|=d[q-w];
    for(U q=0;q<=t;++q){if(s.query(z,q)!=(d[q]?Answer::yes:Answer::no))return 2;++checks;}
    if(s.query(z,t+1)!=Answer::no||s.peak_heap()>cap||s.query(x,0)!=Answer::yes||s.query(y,0)!=Answer::yes)return 3;
    if(s.equivalent(z,s.compose(x,y,SetOp::minkowski,0))!=Answer::yes)return 4;
  }
  std::cout<<"nodes=16384 distribution="<<(mixed?"mixed_1_to_10":"fixed_10")<<" trials="<<n<<" input_failures="<<input_fail<<" failures="<<failures<<" scratch_retries="<<recovered<<" oracle_checks="<<checks<<'\n';
#ifndef BASELINE
  return failures||input_fail?1:0;
#endif
}
