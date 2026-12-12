#include "asc-v11.0.hpp"
#include <vector>
#include <set>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;
using V=std::vector<U>;
bool oracle(const V&a,U t){std::set<U>s{0};for(U x:a)if(x&&x<=t){V next;for(U y:s)if(y<=t-x)next.push_back(y+x);s.insert(next.begin(),next.end());}return s.contains(t);}
int main(int argc,char**){bool quick=argc>1;std::mt19937_64 r(8402026);U qchecks=0,jchecks=0,cert=0,limited=0,pops=0;
for(int i=0;i<(quick?400:3500);++i){V a;U t=0;int n=r()%18;for(int j=0;j<n;++j)a.push_back(i%3==0?r():i%3==1?1+r()%200:1+r()%1000000000);t=i%3==0?r():i%3==1?r()%1600:r()%8000000000ULL;if(i%2==0){t=0;for(U x:a)if(r()%2&&x<=~U(0)-t)t+=x;}bool e=oracle(a,t);for(U cap:{U(0),U(1024),U(1<<20)})for(U limit:{U(0),U(4000000)}){Stats z;Budget b{cap,z};try{bool got=quarter_mitm(a,t,b,limit);if(got!=e){std::cerr<<"quarter mismatch\n";return 1;}}catch(const Limit&){++limited;}if(z.live||z.peak>cap)return 2;++qchecks;pops+=z.quarter_pops;}}
for(int i=0;i<(quick?400:5000);++i){V a;U g=i%4==0?16+r()%200:i%4==1?1000000007ULL:i%4==2?63:1ULL<<48;for(int j=0;j<8+int(r()%4);++j)a.push_back(g*(1+r()%15));for(int j=0;j<1+int(r()%5);++j)a.push_back(g*(1+r()%12)+1+r()%(g-1));std::shuffle(a.begin(),a.end(),r);U t=g*(1+r()%55)+r()%g;if(i%2==0){t=0;for(U x:a)if(r()%2)t+=x;}bool e=oracle(a,t);for(U cap:{U(0),U(8),U(1<<20)}){Stats z;Budget b{cap,z};int got=residue_join(a,t,b,g);if((got>=0&&bool(got)!=e)||z.live||z.peak>cap){std::cerr<<"join mismatch\n";return 3;}cert+=got>=0;++jchecks;}}
// Explicit tight-budget test; independent materialized MITM oracle.
V a;for(U i=0;i<32;++i)a.push_back(1000000000000ULL+2*(r()%100000000000ULL));a[0]+=1;U t=16000000000000ULL+3; // no oracle assumption: direct half-sum reference
std::vector<U> l{0},rr{0};for(U i=0;i<a.size();++i){auto& v=i<16?l:rr;auto sz=v.size();for(U j=0;j<sz;++j)if(a[i]<=t-v[j])v.push_back(v[j]+a[i]);}std::sort(rr.begin(),rr.end());bool expected=false;for(U x:l)if(std::binary_search(rr.begin(),rr.end(),t-x)){expected=true;break;}Stats z;auto got=evaluate(a,t,128<<10,"quarter",z);if(got==Answer::resource||bool(got==Answer::yes)!=expected||z.live||z.peak>128<<10)return 4;
std::cout<<"quarter_checks="<<qchecks<<" limited="<<limited<<" quarter_pops="<<pops<<" residue_join_checks="<<jchecks<<" join_decisions="<<cert<<" wide_reference=1 mismatches=0\n";
}
