#include "asc/asc.hpp"
#include <vector>
#include <set>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;using V=std::vector<U>;
static U checks=0;
void req(bool p,const char* m){++checks;if(!p){std::cerr<<"FAIL "<<m<<" after "<<checks<<'\n';std::exit(1);}}
int main(){
 Stats st;Budget budget{32,st};req(!budget.fits(1,0),"zero stride guard");
 req(decide({},0)==Answer::yes,"empty zero");req(decide({},1)==Answer::no,"empty positive");req(decide({},0,0,"unknown")==Answer::invalid,"invalid mode before zero target");
 std::mt19937_64 rng(0x7d2c54ef9342ULL);constexpr U M=~U(0);constexpr U cap=4ULL<<20;
 for(int it=0;it<300;++it){V w;for(unsigned i=0,n=rng()%13;i<n;++i)w.push_back(it%2?rng()%100:rng());std::set<U> ref{0};for(U x:w){V v;for(U y:ref)if(x<=M-y)v.push_back(x+y);ref.insert(v.begin(),v.end());}
  DecisionIndex d(cap);AdaptiveSet a(cap);WitnessIndex wit(cap);bool db=d.build(w),ab=a.build(w),wb=wit.build(w);std::vector<std::uint8_t> mask(w.size(),77);
  for(int k=0;k<16;++k){U t=k%2?rng():*std::next(ref.begin(),rng()%ref.size());bool e=ref.contains(t);for(U b:{U(0),U(64),U(4096),cap}){Stats z;auto q=evaluate(w,t,b,"auto",z);req(q==Answer::resource||(q==Answer::yes)==e,"exact-or-resource");req(z.live==0&&z.peak<=b,"budget");}
   if(db)req(d.query(t)==(e?Answer::yes:Answer::no),"diagram");if(ab)req(a.query(t)==(e?Answer::yes:Answer::no),"adaptive");
   if(wb){auto q=wit.witness(t,mask);req(q==Answer::resource||(q==Answer::yes)==e,"witness result");U sum=0;for(U i=0;i<mask.size();++i){req(mask[i]<=1,"binary mask");if(mask[i]){req(w[i]<=M-sum,"witness overflow");sum+=w[i];}}req(q==Answer::yes?sum==t:sum==0,"witness identity");}
  }
  if(db){auto old=d.snapshot_size();std::vector<std::byte> bytes(old);req(d.write(bytes),"snapshot");DecisionIndex x(cap);req(x.verify_snapshot(w,bytes),"verified snapshot");V wrong=w;wrong.push_back(1);if(!ref.contains(1))req(!x.verify_snapshot(wrong,bytes),"forged provenance");}
 }
 // Public failed/aliased operations distinguish invalidation from preservation.
 AdaptiveSet a(cap),b(cap),d(cap);V x{1,4,8},y{2,3};req(a.build(x)&&b.build(y)&&d.build(x),"setup");req(!a.compose(a,b,SetOp::unite)&&a.query(13)==Answer::yes,"alias retains source");
 req(!d.compose(a,b,static_cast<SetOp>(99))&&!d.ready(),"bad operation invalidates dest");
 std::array<AdaptiveSet::ComposeJob,2> jobs{{{&a,&b,&d,SetOp::unite},{&b,&a,&d,SetOp::intersect}}};std::array<std::uint8_t,2> status{77,77};req(!AdaptiveSet::compose_batch(jobs,status,cap*2,4)&&status[0]==77&&status[1]==77,"preflight no write");
 std::cout<<"contract_checks="<<checks<<" mismatches=0\n";
}
