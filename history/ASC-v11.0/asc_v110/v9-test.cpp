#include "asc-v11.0.hpp"
#include <vector>
#include <set>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
void req(bool b,const char* s){if(!b){std::cerr<<"FAIL "<<s<<'\n';std::exit(1);}}
std::set<U> oracle(const V&a){std::set<U> r{0};for(U x:a){V add;for(U y:r)if(x<=~U(0)-y)add.push_back(x+y);r.insert(add.begin(),add.end());}return r;}
int main(int argc,char**){bool quick=argc>1;std::mt19937_64 rng(9122026);U checks=0,builds=0,resources=0,snapshots=0,selected=0,peak=0;
for(int k=0;k<(quick?180:1800);++k){V a;int n=rng()%14;for(int j=0;j<n;++j){U x;switch(k%6){case 0:x=rng()%80;break;case 1:x=rng();break;case 2:x=(rng()%9)*1000000000000ULL+(rng()%3);break;case 3:x=U(1)<<(rng()%64);break;case 4:x=~U(0)-rng()%1000;break;default:x=(rng()%7)*63;break;}a.push_back(x);}auto r=oracle(a);
for(U cap:{U(0),U(8192),U(1)<<20}){DecisionIndex d(cap);bool ok=d.build(a,quick?1000000:2000000);req(d.peak_heap()<=cap&&d.live_heap()<=cap,"budget");peak=std::max(peak,d.peak_heap());if(!ok){req(d.query(0)==Answer::resource&&d.live_heap()==0,"failed build");++resources;continue;}++builds;
 for(int j=0;j<20;++j){U t=j%2?*std::next(r.begin(),rng()%r.size()):rng();if(j%4==0)t=rng()%300;req(d.query(t)==(r.contains(t)?Answer::yes:Answer::no),"oracle");++checks;}
 if(cap==(U(1)<<20)&&k%8==0){std::vector<std::byte> bytes(d.snapshot_size());req(d.write(bytes),"write");V rev=a;std::reverse(rev.begin(),rev.end());req(d.verify_snapshot(rev,bytes),"canonical permutation");++snapshots;req(d.verify_snapshot(a,bytes),"snapshot verify");bytes.back()^=std::byte{1};req(!d.verify_snapshot(a,bytes)&&!d.ready()&&d.live_heap()==0,"tamper");req(!d.verify_snapshot(a,std::span<const std::byte>(bytes).first(7)),"truncation");}
 }
 SuperIndex s(1<<20);bool ok=s.build(a);req(s.peak_heap()<=1<<20&&s.live_heap()<=1<<20,"super budget");if(ok){selected+=s.strategy()==3;for(int j=0;j<10;j++){U t=j%2?*std::next(r.begin(),rng()%r.size()):rng();auto q=s.query(t);req(q==Answer::resource||q==(r.contains(t)?Answer::yes:Answer::no),"super oracle");++checks;}}
 if(k%8==0){U t=*std::next(r.begin(),rng()%r.size());if(k%16==0&&t!=~U(0))++t;for(auto mode:{"bdd","super"}){Stats z;auto q=evaluate(a,t,1<<20,mode,z);req(z.live==0&&z.peak<=1<<20&&(q==Answer::resource||q==(r.contains(t)?Answer::yes:Answer::no)),"mode oracle");++checks;}}
}
// Independent bit-mask oracle: enumerate only the single bridge choice.
for(int n:{16,20,24,28,30}){V a;U mask=0;for(int i=0;i<n;++i){U x=U(1)<<(2*i);a.push_back(x);mask|=x;}U bridge=(U(1)<<(2*n-1))+1;a.push_back(bridge);DecisionIndex d(1<<20);req(d.build(a),"bridge build");SuperIndex s(1<<20);req(s.build(a)&&s.strategy()==3,"graph selects diagram");++selected;
 for(int j=0;j<1000;++j){U t=j%3==0?(rng()&mask)+(j%2?bridge:0):j%3==1?rng()&((U(1)<<(2*n))-1):rng();bool truth=(t&~mask)==0||(t>=bridge&&((t-bridge)&~mask)==0);auto e=truth?Answer::yes:Answer::no;req(d.query(t)==e&&s.query(t)==e,"bridge oracle");checks+=2;}
 V targets{0,1,2,bridge,bridge+1,mask,mask+bridge,~U(0)};std::vector<Answer> out(targets.size());auto stats=decide_batch(a,targets,out,1<<20);req(stats.strategy==3&&stats.compiled_queries==targets.size()&&stats.peak_heap<=1<<20,"batch");for(U i=0;i<targets.size();++i){U t=targets[i];bool truth=(t&~mask)==0||(t>=bridge&&((t-bridge)&~mask)==0);req(out[i]==(truth?Answer::yes:Answer::no),"batch oracle");++checks;}
 req(!d.build(a,0)&&!d.ready()&&d.live_heap()==0,"fuel invalidation");}
// Exhaustive membership on bounded domains and overflow-sensitive sums.
for(V a:{V{},V{0},V{~U(0),1},V{~U(0),~U(0),2},V{3,5,7,9},V{U(1)<<63,U(1)<<63,1}}){DecisionIndex d(1<<20);req(d.build(a),"edge build");auto r=oracle(a);for(U t:r){req(d.query(t)==Answer::yes,"edge positive");++checks;}for(U t=0;t<256;++t){req(d.query(t)==(r.contains(t)?Answer::yes:Answer::no),"edge exhaustive");++checks;}}
V binary;for(int i=0;i<64;++i)binary.push_back(U(1)<<i);DecisionIndex d(1<<20);req(d.build(binary)&&d.nodes()==0,"full domain");for(int j=0;j<1000;++j){req(d.query(rng())==Answer::yes,"full domain oracle");++checks;}
// Different multisets with identical reachable-sum functions.
{DecisionIndex a(1<<20),b(1<<20);req(a.equivalent(b)==Answer::resource,"equivalence unavailable");req(a.build(V{1,1,2})&&b.build(V{1,1,1,1})&&a.equivalent(b)==Answer::yes,"equivalent functions");req(b.build(V{1,3})&&a.equivalent(b)==Answer::no,"inequivalent functions");checks+=3;}
// Several overlapping bridge weights, checked by enumerating only bridge choices.
for(int k=0;k<(quick?40:400);++k){V a,bridge;U mask=0;int n=16+rng()%10;for(int i=0;i<n;++i){U x=U(1)<<(2*i);a.push_back(x);mask|=x;}for(int j=0;j<3;++j){U x=(U(1)<<(2*(rng()%n)+1))+(U(1)<<(2*(rng()%n)));a.push_back(x);bridge.push_back(x);}DecisionIndex d(1<<20);if(!d.build(a))continue;for(int j=0;j<100;++j){U t=rng()&((U(1)<<(2*n+2))-1);if(j%2){t=rng()&mask;for(U x:bridge)if(rng()%2)t+=x;}bool e=false;for(unsigned c=0;c<8;++c){U s=0;for(int i=0;i<3;++i)if(c&(1u<<i))s+=bridge[i];e|=t>=s&&((t-s)&~mask)==0;}req(d.query(t)==(e?Answer::yes:Answer::no),"multiple bridges");++checks;}}
std::cout<<"checks="<<checks<<" builds="<<builds<<" resource_builds="<<resources<<" snapshots="<<snapshots<<" diagram_selections="<<selected<<" max_peak="<<peak<<" mismatches=0\n";
}
