#include "asc-v13.0.hpp"
#define asc asc12
#include "asc-v12.0.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <set>
#include <iomanip>
#include <numeric>
#include <memory>
#include <cstdlib>
using U=asc::U;using V=std::vector<U>;using M=asc::ManagedKnowledgeStore;using H=M::Handle;using S=std::set<U>;
volatile U sink=0;
void req(bool x,const char* why){if(!x){std::cerr<<why<<'\n';std::exit(1);}}
S oracle(const V&a){S r{0};for(U x:a){S add;for(U y:r)if(x<=~U(0)-y)add.insert(x+y);r.insert(add.begin(),add.end());}return r;}
template<class F> double measure(F&& f){auto start=std::chrono::steady_clock::now();sink=f();auto stop=std::chrono::steady_clock::now();return std::chrono::duration<double,std::micro>(stop-start).count();}
template<class F,class G> std::pair<double,double> paired(F&&f,G&&g){sink=f();sink=g();std::array<double,7>a,b;for(unsigned i=0;i<7;++i){if(i%2){b[i]=measure(g);a[i]=measure(f);}else{a[i]=measure(f);b[i]=measure(g);}}std::sort(a.begin(),a.end());std::sort(b.begin(),b.end());return {a[3],b[3]};}
int main(){std::cout<<std::setprecision(10);constexpr U cap=4ULL<<20;std::mt19937_64 rng(1302026);
 std::cout<<"case,baseline_us,v13_us,speedup,baseline_bytes,v13_bytes,baseline_nodes,v13_nodes,baseline_complete,v13_complete,baseline_resets,v13_collections\n";
 // A stream of unrelated small jobs with one pinned root. Equivalent
 // manual baseline reinstantiates the v12 pool on failure, recompiles
 // the pinned root, and retries the failed request exactly once.
 for(U len:{U(500),U(2000)}){std::vector<V> jobs;std::vector<S> answers;for(U i=0;i<len;++i){V a{101+rng()%1000,301+rng()%1000,701+rng()%1000};answers.push_back(oracle(a));jobs.push_back(a);}
  V pinned{1,2,4,8,16};U old_done=0,new_done=0,resets=0,gcs=0,old_peak=0,new_peak=0;U old_nodes=0,new_nodes=0;
  auto old=[&](bool reset){auto cfg=asc12::KnowledgeStore::compact_config();cfg.keys=0;cfg.entries=1;auto s=std::make_unique<asc12::KnowledgeStore>(cap,cfg);auto pin=s->compile(pinned);req(s->contains(pin),"base pin");U done=0,ck=0,r=0,peak=s->peak_heap(),nodes=0;
   for(U i=0;i<len;++i){auto h=s->compile(jobs[i]);if(!s->contains(h)&&reset){peak=std::max(peak,s->peak_heap());nodes=std::max(nodes,s->nodes());s.reset();s=std::make_unique<asc12::KnowledgeStore>(cap,cfg);pin=s->compile(pinned);h=s->compile(jobs[i]);++r;}if(s->contains(h)){++done;for(U t:answers[i]){req(s->query(h,t)==asc12::Answer::yes,"base positive");++ck;}req(s->query(h,1)==asc12::Answer::no,"base negative");}req(s->query(pin,31)==asc12::Answer::yes,"base preserved");}old_done=done;resets=r;old_peak=std::max(peak,s->peak_heap());old_nodes=std::max(nodes,s->nodes());return ck;};
  auto now=[&]{auto cfg=asc::KnowledgeStore::compact_config();cfg.keys=0;cfg.entries=1;M s(cap,cfg);auto pin=s.compile(pinned);req(s.contains(pin),"managed pin");U done=0,ck=0,nodes=0;
   for(U i=0;i<len;++i){auto h=s.compile(jobs[i]);if(s.contains(h)){++done;for(U t:answers[i]){req(s.query(h,t)==asc::Answer::yes,"managed positive");++ck;}req(s.query(h,1)==asc::Answer::no,"managed negative");s.release(h);}req(s.query(pin,31)==asc::Answer::yes,"managed preserved");nodes=std::max(nodes,s.nodes());}new_done=done;gcs=s.metrics().collections;new_peak=s.peak_heap();new_nodes=nodes;return ck;};
  auto [x,y]=paired([&]{return old(true);},now);req(old_done==len&&new_done==len,"stream completeness");std::cout<<"stream_manual_reset_"<<len<<','<<x<<','<<y<<','<<x/y<<','<<old_peak<<','<<new_peak<<','<<old_nodes<<','<<new_nodes<<','<<old_done<<','<<new_done<<','<<resets<<','<<gcs<<'\n';
  x=measure([&]{return old(false);});std::cout<<"stream_no_eviction_"<<len<<','<<x<<','<<y<<",NA,"<<old_peak<<','<<new_peak<<','<<old_nodes<<','<<new_nodes<<','<<old_done<<','<<new_done<<','<<resets<<','<<gcs<<'\n';
 }
 // Checkpoint representation with repeated related roots. Timed writes
 // include allocation of caller output; timed reads include store creation.
 {constexpr unsigned count=64;std::vector<V> jobs;std::vector<S> answers;V base;for(int j=0;j<20;++j)base.push_back(1+rng()%25);for(unsigned i=0;i<count;++i){auto a=base;a.push_back(i+1);jobs.push_back(a);answers.push_back(oracle(a));}
  asc12::KnowledgeStore old(cap);M now(cap);std::array<asc12::KnowledgeStore::Handle,count> a;std::array<H,count>b;for(unsigned i=0;i<count;++i){a[i]=old.compile(jobs[i]);b[i]=now.compile(jobs[i]);req(old.contains(a[i])&&now.contains(b[i]),"checkpoint inputs");}
  std::vector<std::vector<std::byte>> separate;std::vector<std::byte> packed;U old_bytes=0,old_nodes=0,new_nodes=0;
  auto w0=[&]{separate.clear();old_bytes=old_nodes=0;for(auto h:a){asc12::DecisionIndex d(cap);req(old.export_graph(h,d),"export old");separate.emplace_back(d.snapshot_size());req(d.write(separate.back()),"write old");old_bytes+=d.snapshot_size();old_nodes+=d.nodes();}return old_bytes;};
  auto w1=[&]{packed.resize(now.checkpoint_size(b));req(now.write_checkpoint(b,packed),"write packed");new_nodes=0;for(unsigned j=0;j<8;++j)new_nodes|=U(std::to_integer<unsigned>(packed[8+j]))<<(8*j);new_nodes-=2;return packed.size();};
  auto [x,y]=paired(w0,w1);std::cout<<"checkpoint_write_64,"<<x<<','<<y<<','<<x/y<<','<<old_bytes<<','<<packed.size()<<','<<old_nodes<<','<<new_nodes<<",64,64,0,0\n";
  auto r0=[&]{asc12::KnowledgeStore s(cap);U ck=0;for(unsigned i=0;i<count;++i){auto h=s.restore_trusted(separate[i]);req(s.contains(h),"restore old");for(U t:{U(0),U(100),U(200),U(400),U(1000)}){req(s.query(h,t)==(answers[i].contains(t)?asc12::Answer::yes:asc12::Answer::no),"old snapshot oracle");++ck;}}return ck;};
  auto r1=[&]{M s(cap);std::array<H,count> h;req(s.restore_checkpoint_trusted(packed,h),"restore packed");U ck=0;for(unsigned i=0;i<count;++i)for(U t:{U(0),U(100),U(200),U(400),U(1000)}){req(s.query(h[i],t)==(answers[i].contains(t)?asc::Answer::yes:asc::Answer::no),"packed snapshot oracle");++ck;}return ck;};
  std::tie(x,y)=paired(r0,r1);std::cout<<"checkpoint_restore_64,"<<x<<','<<y<<','<<x/y<<','<<old_bytes<<','<<packed.size()<<','<<old_nodes<<','<<new_nodes<<",64,64,0,0\n";
 }
 // Profile is independent of the held-out timed queries. Compilation and
 // optimization are also reported, not hidden in query-only speed claims.
 for(unsigned k:{8u,10u}){V a;for(unsigned i=0;i<k;++i)a.push_back((U(1)<<i)|(U(1)<<(k+i)));V profile,targets;for(int i=0;i<256;++i)profile.push_back(rng()&((U(1)<<(2*k))-1));for(int i=0;i<100000;++i){U t=rng()&((U(1)<<(2*k))-1);if(i%10==0)t=(t&((U(1)<<k)-1))|((t&((U(1)<<k)-1))<<k);targets.push_back(t);}U mask=(U(1)<<k)-1;
  asc12::DecisionIndex old(cap);asc::DecisionIndex src(cap);asc::OrderedDecisionIndex opt(cap);req(old.build(a)&&src.build(a)&&opt.build(src,profile,512),"reorder build");
  auto q0=[&]{U yes=0;for(U t:targets)yes+=old.query(t)==asc12::Answer::yes;return yes;};auto q1=[&]{U yes=0;for(U t:targets)yes+=opt.query(t)==asc::Answer::yes;return yes;};for(U t:targets){bool e=(t&mask)==(t>>k);req((old.query(t)==asc12::Answer::yes)==e&&(opt.query(t)==asc::Answer::yes)==e,"query oracle");}
  auto [x,y]=paired(q0,q1);std::cout<<"order_query_"<<k<<','<<x<<','<<y<<','<<x/y<<','<<old.live_heap()<<','<<opt.live_heap()<<','<<old.nodes()<<','<<opt.nodes()<<",100000,100000,0,0\n";
  auto c0=[&]{asc12::DecisionIndex d(cap);req(d.build(a),"old build");return d.nodes();};auto c1=[&]{asc::DecisionIndex d(cap);asc::OrderedDecisionIndex o(cap);req(d.build(a)&&o.build(d,profile,512),"new build");return o.nodes();};
  std::tie(x,y)=paired(c0,c1);std::cout<<"order_build_"<<k<<','<<x<<','<<y<<','<<x/y<<','<<old.live_heap()<<','<<opt.live_heap()<<','<<old.nodes()<<','<<opt.nodes()<<",1,1,0,0\n";
 }
}
