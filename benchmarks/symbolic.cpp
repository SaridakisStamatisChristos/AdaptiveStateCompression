#include "asc.hpp"
#define asc oldasc
#include "history/ASC-v14.0/asc_v140/asc-v14.0.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <iomanip>
#include <cstdlib>
using U=asc::U;using V=std::vector<U>;constexpr U cap=64ULL<<20;
volatile U sink=0;
void req(bool b,const char* s){if(!b){std::cerr<<"FAIL "<<s<<'\n';std::exit(1);}}
template<class A,class B> void same(A& a,B& b){req(a.snapshot_size()==b.snapshot_size(),"snapshot size");std::vector<std::byte>x(a.snapshot_size()),y(b.snapshot_size());req(a.write(x)&&b.write(y)&&x==y,"canonical snapshot mismatch");req(a.live_heap()==b.live_heap()&&a.peak_heap()==b.peak_heap(),"payload mismatch");}
template<class F> double time(F&& f,int reps){auto start=std::chrono::steady_clock::now();for(int i=0;i<reps;++i)sink=f();return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/reps;}
template<class F,class G> void paired(const char*name,F f,G g,int reps,U old_mem,U new_mem){sink=f();sink=g();for(int i=0;i<9;++i){double x,y;if(i%2){y=time(g,reps);x=time(f,reps);}else{x=time(f,reps);y=time(g,reps);}std::cout<<name<<','<<i<<','<<x<<','<<y<<','<<old_mem<<','<<new_mem<<'\n';}}
int main(int argc,char**argv){std::mt19937_64 rng(0x66deaf21);U compared=0;
 // Check canonical snapshot equality and resource/fuel behavior independently
 // of the historic oracles, including operations on arbitrary exact sets.
 for(int k=0;k<200;++k){V a,b;for(unsigned i=0,n=rng()%10;i<n;++i)a.push_back(k%3?rng()%100:rng());for(unsigned i=0,n=rng()%10;i<n;++i)b.push_back(k%3?rng()%100:rng());
  oldasc::DecisionIndex x(cap),y(cap),z(cap);asc::DecisionIndex u(cap),v(cap),w(cap);bool o=x.build(a),n=u.build(a);req(o==n,"build status");if(!o)continue;same(x,u);++compared;o=y.build(b);n=v.build(b);req(o==n,"second build status");if(!o)continue;same(y,v);++compared;
  for(int op=0;op<4;++op)for(U fuel:{U(0),U(500),U(12000000)}){o=z.compose(x,y,static_cast<oldasc::SetOp>(op),fuel);n=w.compose(u,v,static_cast<asc::SetOp>(op),fuel);req(o==n,"compose status/fuel");if(o){same(z,w);++compared;}}}
 std::cerr<<"canonical_equivalence_checks="<<compared<<" mismatches=0\n";if(argc>1)return 0;
 std::cout<<std::setprecision(10)<<"workload,batch,v14_us,rc1_us,v14_owned_payload,rc1_owned_payload\n";
 for(int k=0;k<4;++k){V a,b;const char*names[]={"dense_cold","repeated_cold","bridge_cold","sparse_cold"};if(k==0){for(int i=0;i<96;++i)a.push_back(1+rng()%150);}else if(k==1)a.assign(2000,37);else if(k==2){for(unsigned i=0;i<20;++i)a.push_back(U(1)<<(i*2));a.push_back(3);}else{for(int i=0;i<9;++i)a.push_back(1000000000+rng()%1000000);}
  oldasc::DecisionIndex old(cap);asc::DecisionIndex now(cap);req(old.build(a)&&now.build(a),"benchmark build");same(old,now);
  paired(names[k],[&]{oldasc::DecisionIndex d(cap);req(d.build(a),"old cold");return d.nodes();},[&]{asc::DecisionIndex d(cap);req(d.build(a),"new cold");return d.nodes();},10,old.live_heap(),now.live_heap());
  V t(256);for(U& x:t)x=k==2?rng()%(U(1)<<42):rng()%20000;auto oldq=[&]{U n=0;for(U x:t)n+=old.query(x)==oldasc::Answer::yes;return n;};auto newq=[&]{U n=0;for(U x:t)n+=now.query(x)==asc::Answer::yes;return n;};req(oldq()==newq(),"query equivalence");std::string q=std::string(names[k])+"_warm";paired(q.c_str(),oldq,newq,200,old.live_heap(),now.live_heap());}
 {V a(1000,6),b(1000,12);oldasc::DecisionIndex x(cap),y(cap),z(cap);asc::DecisionIndex u(cap),v(cap),w(cap);req(x.build(a)&&y.build(b)&&u.build(a)&&v.build(b),"source graphs");req(z.compose(x,y,oldasc::SetOp::minkowski)&&w.compose(u,v,asc::SetOp::minkowski),"sum");same(z,w);
 paired("symbolic_sum_reuse",[&]{req(z.compose(x,y,oldasc::SetOp::minkowski),"old sum");return z.nodes();},[&]{req(w.compose(u,v,asc::SetOp::minkowski),"new sum");return w.nodes();},50,x.live_heap()+y.live_heap()+z.live_heap(),u.live_heap()+v.live_heap()+w.live_heap());}
 {V a(40,6),b(40,12);oldasc::KnowledgeStore x(cap);asc::KnowledgeStore y(cap);auto ax=x.compile(a),bx=x.compile(b);auto ay=y.compile(a),by=y.compile(b);req(x.contains(ax)&&x.contains(bx)&&y.contains(ay)&&y.contains(by),"knowledge source");auto ox=x.compose(ax,bx,oldasc::SetOp::minkowski);auto oy=y.compose(ay,by,asc::SetOp::minkowski);req(x.contains(ox)&&y.contains(oy),"knowledge compose");
 paired("knowledge_cached_sum",[&]{auto h=x.compose(ax,bx,oldasc::SetOp::minkowski);return U(x.query(h,120));},[&]{auto h=y.compose(ay,by,asc::SetOp::minkowski);return U(y.query(h,120));},2000,x.live_heap(),y.live_heap());}
 std::cerr<<"fixed_object_bytes DecisionIndex="<<sizeof(asc::DecisionIndex)<<" AdaptiveSet="<<sizeof(asc::AdaptiveSet)<<" KnowledgeStore="<<sizeof(asc::KnowledgeStore)<<" ManagedKnowledgeStore="<<sizeof(asc::ManagedKnowledgeStore)<<'\n';
}
