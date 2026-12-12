#include "asc-v11.0.hpp"
#include <vector>
#include <set>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
void req(bool b,const char* s){if(!b){std::cerr<<"FAIL "<<s<<'\n';std::exit(1);}}
void extend(std::set<U>& r,U x){V next;for(U y:r)if(x<=~U(0)-y)next.push_back(x+y);r.insert(next.begin(),next.end());}
int main(int argc,char**){bool quick=argc>1;std::mt19937_64 rng(101010);U checks=0,appends=0,failures=0,gcs=0,bundles=0,counts=0,restores=0;
for(int k=0;k<(quick?120:1200);++k){V a;std::set<U> r{0};DecisionIndex d(1<<20);req(d.build(a),"empty build");
 for(int step=0;step<5;++step){V more;auto rr=r;for(int j=0;j<2+(k%2);++j){U x;switch(k%5){case 0:x=rng()%50;break;case 1:x=rng();break;case 2:x=U(1)<<(rng()%64);break;case 3:x=~U(0)-rng()%200;break;default:x=(rng()%13)*1000000007ULL;break;}more.push_back(x);extend(rr,x);}
  std::vector<std::byte> before(d.snapshot_size());req(d.write(before),"before");bool ok=d.append(more,(step==2&&k%3==0)?0:2000000);req(d.ready()&&d.peak_heap()<=1<<20,"append budget/ready");if(ok){++appends;r.swap(rr);a.insert(a.end(),more.begin(),more.end());}else{++failures;std::vector<std::byte> after(d.snapshot_size());req(d.write(after)&&after==before,"rollback snapshot");}
  for(int j=0;j<12;++j){U t=j%3==0?*std::next(r.begin(),rng()%r.size()):j%3==1?rng()%300:rng();req(d.query(t)==(r.contains(t)?Answer::yes:Answer::no),"append oracle");++checks;}
  U c;bool full;req(d.cardinality(c,full)&&!full&&c==r.size(),"cardinality");++counts;
 }
 DecisionIndex fresh(1<<20);if(fresh.build(a)){req(d.equivalent(fresh)==Answer::yes,"incremental equivalence");++checks;}
 if(k%4==0){std::vector<std::byte> wire(d.snapshot_size());req(d.write(wire),"snapshot write");DecisionIndex restored(1<<20);req(restored.restore_trusted_snapshot(wire)&&restored.equivalent(d)==Answer::yes,"restore equivalence");++restores;
  U c;bool full;req(restored.cardinality(c,full)&&!full&&c==r.size(),"restored count");++counts;
  req(!restored.restore_trusted_snapshot(std::span<const std::byte>(wire).first(7))&&!restored.ready(),"short restore");wire[0]^=std::byte{1};req(!restored.restore_trusted_snapshot(wire)&&!restored.ready()&&restored.live_heap()==0,"bad magic");wire[0]^=std::byte{1};
  if(wire.size()>24){auto bad=wire;bad[24]=std::byte{64};req(!restored.restore_trusted_snapshot(bad)&&restored.live_heap()==0,"invalid level");bad=wire;bad[32]=std::byte{2};req(!restored.restore_trusted_snapshot(bad)&&restored.live_heap()==0,"forward edge");}
  // Correct function, but not proof about arbitrary input weights.
  req(restored.verify_snapshot(V{0},wire)==(r.size()==1),"verify different weights");
 }

 gcs+=d.collections();bundles+=d.transitions();
}
// multiplicity compression against an independent DP oracle, including overflow.
for(int k=0;k<(quick?80:800);++k){V a;std::set<U> r{0};int n=64+rng()%80;for(int j=0;j<n;++j){U x=k%3==0?rng()%7:k%3==1?((rng()%3)+1)*(U(1)<<61):~U(0)-rng()%2;a.push_back(x);extend(r,x);}DecisionIndex d(1<<20);req(d.build(a),"bundled build");U c;bool full;req(d.cardinality(c,full)&&!full&&c==r.size(),"bundled count");++counts;for(int j=0;j<40;++j){U t=j%2?*std::next(r.begin(),rng()%r.size()):rng()%1024;req(d.query(t)==(r.contains(t)?Answer::yes:Answer::no),"bundled oracle");++checks;}req(d.transitions()<a.size(),"compression active");gcs+=d.collections();bundles+=d.transitions();}
// Full domain, nonterminal near-full domain, GC and tight-budget rollback.
{V a;for(int i=0;i<64;++i)a.push_back(U(1)<<i);DecisionIndex d(1<<20);req(d.build(a),"full build");U c;bool full;req(d.cardinality(c,full)&&full&&c==0,"2^64 count");req(d.append(V{~U(0)},0)&&d.query(~U(0))==Answer::yes,"full no-op");++counts;a.erase(a.begin());req(d.build(a)&&d.cardinality(c,full)&&!full&&c==(U(1)<<63),"2^63 count");++counts;}
{DecisionIndex d(8192);req(d.build(V{1,2,4}),"tight build");auto n=d.nodes();req(!d.append(V{12345,67890},0)&&d.nodes()==n&&d.query(7)==Answer::yes&&d.query(8)==Answer::no,"tight rollback");req(d.peak_heap()<=8192,"tight cap");++checks;}
{V a;for(int i=0;i<30;++i)a.push_back(U(1)<<(2*i));a.push_back((U(1)<<59)+1);DecisionIndex d(65536);req(d.build(a),"GC bridge");U c;bool full;req(d.cardinality(c,full)&&!full&&c==(U(1)<<31),"bridge count");req(d.collections()>0,"actual GC");++counts;gcs+=d.collections();}
{DecisionIndex d(1<<20),e(1<<20);V a;for(int i=0;i<63;++i)a.push_back(U(1)<<i);a.push_back((U(1)<<63)-1);U c;bool full;req(d.build(a)&&d.cardinality(c,full)&&!full&&c==~U(0),"2^64-1 cardinality");++counts;std::vector<std::byte> w(d.snapshot_size());req(d.write(w)&&e.restore_trusted_snapshot(w)&&e.equivalent(d)==Answer::yes,"large restore");++restores;req(!e.verify_snapshot(V{1},w)&&!e.ready(),"semantic forgery rejected by verifier");}
// Fuzz the trusted loader's structural validation. An accepted mutation
// may encode a different valid function; it is not authenticated.
{DecisionIndex d(1<<20),e(1<<20);req(d.build(V{3,5,7,9,11}),"fuzz source");std::vector<std::byte> w(d.snapshot_size());req(d.write(w),"fuzz write");for(int k=0;k<(quick?300:3000);++k){auto b=w;if(k%3==0)b.resize(rng()%b.size());else {auto p=rng()%b.size();b[p]^=std::byte(1u<<(rng()%8));}bool ok=e.restore_trusted_snapshot(b);req(e.peak_heap()<=1<<20,"restore budget");if(ok){std::vector<std::byte> out(e.snapshot_size());req(e.write(out)&&out==b&&e.query(0)==Answer::yes,"accepted canonical wire");}else req(!e.ready()&&e.live_heap()==0,"restore failure cleanup");++checks;}
 req(e.restore_trusted_snapshot(w)&&e.append(V{2})&&e.query(2)==Answer::yes,"restore then append");DecisionIndex tiny(0);req(!tiny.restore_trusted_snapshot(w)&&tiny.live_heap()==0,"zero budget restore");++checks;}
std::cout<<"membership_equivalence_checks="<<checks<<" cardinality_checks="<<counts<<" committed_appends="<<appends<<" rolled_back_appends="<<failures<<" collections="<<gcs<<" restored_snapshots="<<restores<<" transitions="<<bundles<<" mismatches=0\n";
}
