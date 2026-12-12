#include "asc-v12.0.hpp"
#include <vector>
#include <set>
#include <random>
#include <iostream>
using namespace asc;
int main(){std::mt19937_64 rng(17182026);U n=0,limited=0;for(int k=0;k<200;++k){std::vector<U> a;for(int j=0,m=rng()%10;j<m;++j)a.push_back(k%3==0?rng():rng()%100);std::set<U> r{0};for(U x:a){std::vector<U> add;for(U y:r)if(x<=~U(0)-y)add.push_back(x+y);r.insert(add.begin(),add.end());}for(U cap:{U(0),U(8192),U(1<<20)})for(Mode mode:{"bdd","compile","super"}){U t=k%2?rng()%500:*std::next(r.begin(),rng()%r.size());Stats st;auto got=evaluate(a,t,cap,mode,st);++n;if(got==Answer::resource)++limited;else if(got==Answer::invalid||(got==Answer::yes)!=r.contains(t))return 1;if(st.live||st.peak>cap)return 2;}}std::cout<<"compiler_mode_checks="<<n<<" resource="<<limited<<" mismatches=0\n";}
