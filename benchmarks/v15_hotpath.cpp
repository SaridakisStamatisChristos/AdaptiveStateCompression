#ifndef ASC_HEADER
#define ASC_HEADER "asc.hpp"
#endif
#include ASC_HEADER
#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>
#include <cstdlib>
using U=asc::U;using V=std::vector<U>;
volatile unsigned sink=0;
int main(){
  V a(2000),b(5000),c(100);
  for(U i=0;i<a.size();++i)a[i]=i%2?1000000007ULL:1000000009ULL;
  for(U i=0;i<b.size();++i)b[i]=i%3==0?10007:i%3==1?10009:10037;
  for(U i=0;i<c.size();++i)c[i]=i%4==0?1000000007ULL:i%4==1?1000000009ULL:i%4==2?1000000033ULL:1000000087ULL;
  struct Case {const char* name;const V& a;U target;};
  Case cases[]={{"two_values_yes",a,1000000007ULL*333+1000000009ULL*217},{"two_values_no",a,550000000001ULL},{"duplicates",b,13333337},{"four_counts",c,1000000007ULL*5+1000000009ULL*9+1000000033ULL*7+1000000087ULL*13}};
  for(auto& c:cases){
    auto f=[&]{sink=unsigned(asc::decide(c.a,c.target));};for(unsigned i=0;i<100;++i)f();
    auto start=std::chrono::steady_clock::now();for(unsigned i=0;i<10000;++i)f();
    auto end=std::chrono::steady_clock::now();
    std::cout<<c.name<<','<<std::setprecision(9)<<std::chrono::duration<double,std::micro>(end-start).count()/10000<<','<<sink<<'\n';
  }
}
