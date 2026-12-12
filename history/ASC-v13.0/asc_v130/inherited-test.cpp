#include "asc-v13.0.hpp"
#include <iostream>
#include <vector>
#include <random>
#include <set>
#include <cstdlib>
using namespace asc;
using V=std::vector<U>;
const std::array<Mode,24> modes={"auto","trained","noshift","threshold","dense","runs","sparse","local","direct","static","basic","nooffset","noband","full","credit","free","nomargin","predict","mitm","blocks","grow","quarter","ntt","dag"};
// Independent oracle: clipped additions avoid overflow on extreme cases.
bool oracle(const V& a,U t){
 if(t<=4096){std::vector<unsigned char> d(t+1);d[0]=1;for(U x:a)if(x && x<=t)for(U j=t+1;j-->x;)d[j]|=d[j-x];return d[t];}
 std::set<U> d{0};for(U x:a)if(x && x<=t){V next;for(U y:d)if(x<=t-y)next.push_back(x+y);d.insert(next.begin(),next.end());if(d.contains(t))return true;}return false;
}
U total=0,resource=0,yes=0,no=0;
void check(const V& a,U t,U cap,bool expected){for(auto m:modes){Stats s;auto r=evaluate(a,t,cap,m,s);++total;if(r==Answer::resource)++resource;else if(r==Answer::yes)++yes;else if(r==Answer::no)++no;if(s.live || s.peak>cap || r==Answer::invalid || (r!=Answer::resource && (r==Answer::yes)!=expected)){std::cerr<<"FAIL mode="<<m<<" target="<<t<<" cap="<<cap<<" expected="<<expected<<" actual="<<int(r)<<" live="<<s.live<<" peak="<<s.peak<<" input=";for(auto x:a)std::cerr<<x<<",";std::cerr<<"\n";std::exit(1);}}}
int main(int argc,char**){bool quick=argc>1;std::mt19937_64 rng(20261212); V a; auto exhaust=[&](auto&&self,int left,U min)->void{if(!left){for(U t=0;t<=30;t++){bool e=oracle(a,t);check(a,t,1<<20,e);if(!quick)check(a,t,(t*37)%513,e);}return;}for(U x=min;x<=7;x++){a.push_back(x);self(self,left-1,x);a.pop_back();}};for(int n=0;n<=(quick?4:6);n++)exhaust(exhaust,n,0);
 for(int i=0;i<(quick?2000:16000);++i){a.clear();int n=rng()%19;U t=0;switch(i%5){case 0: for(int j=0;j<n;j++)a.push_back(rng()%300);t=rng()%2200;break;case 1:for(int j=0;j<n;j++)a.push_back(1000000000+rng()%300);t=(rng()%20)*1000000000+rng()%3000;break;case 2:for(int j=0;j<n;j++)a.push_back(rng());t=rng();break;case 3:for(int j=0;j<n;j++)a.push_back((rng()%100)*64);t=rng()%9000;break;default:for(int j=0;j<n;j++)a.push_back(rng()%25);t=rng()%200;}
 if(i%4==0){t=0;for(U x:a)if(rng()%2 && x<=~U(0)-t)t+=x;}
 bool e=oracle(a,t);check(a,t,1<<20,e);check(a,t,rng()%4097,e);}
 // Direct backend tests bypass reduction, ensuring actual new backend coverage.
 U raw=0;for(int i=0;i<(quick?1000:5000);i++){a.clear();for(int j=0;j<20;j++)a.push_back(rng()%300);U t=rng()%2000;bool e=oracle(a,t);for(Mode m:{"grow","blocks","mitm","dense"}){Stats z;Budget b{1<<20,z};bool r=solve(a,t,m,b);if(r!=e || z.live || z.peak>b.cap)return 2;++raw;}}
 // Wide sparse states and unsigned-limit arithmetic on the raw engines.
 for(int i=0;i<(quick?100:500);++i){a.clear();for(int j=0;j<12;j++)a.push_back(i%2?rng():10000000000ULL+rng()%10000);U t=rng();if(i%3==0){t=0;for(U x:a)if(x<=~U(0)-t && rng()%2)t+=x;}bool e=oracle(a,t);for(Mode m:{"blocks","mitm"}){Stats z;Budget b{1<<20,z};bool r=solve(a,t,m,b);if(r!=e || z.live || z.peak>b.cap)return 3;++raw;}}
 // Probe success, exhaustion, and bounded abandonment are independently checked.
 for(auto v: {V{10001,10002,10003,10004,1,7,9},V{17001,17003,17005,2,9,13},V{6001,6002,6003,6004,6005,6006}}){U t=20003;bool e=oracle(v,t);for(U limit:{U(0),U(1),U(2048),~U(0)}){Stats z;Budget b{1<<20,z};int r=probe(v,t,b,limit);if((r>=0 && bool(r)!=e)||z.live||z.peak>b.cap)return 4;++raw;}check(v,t,1<<20,e);}
 std::cout<<"evaluations="<<total<<" yes="<<yes<<" no="<<no<<" resource="<<resource<<" direct_backend="<<raw<<" mismatches=0\n";
}
