#define main phase2_old_main
#include "../phase2/phase2.cpp"
#undef main
#include <map>
void cache_test(unsigned id,unsigned opid,const std::string& p){
 auto [a,b]=operands(id);auto op=static_cast<asc::SetOp>(opid);
 auto exp=expected_algebra(sums(a),sums(b),op);
 auto ar=a;std::reverse(ar.begin(),ar.end());
 double setup=0,first=0,repeat=0,reclaim=0;U hits=0,mem=0,nodes=0;
 auto t=Clock::now();
 if(p=="carry"){
  CuddSet x;auto l=x.build(a),r=x.build(b),dup=x.build(ar);require(l.p==dup.p,"dedup");
  setup=us(t);t=Clock::now();auto z=x.compose(l.p,r.p,op);first=us(t);
  using K=std::tuple<Node,Node,unsigned>;std::map<K,Node> cache;cache.emplace(K{l.p,r.p,opid},z.p);
  t=Clock::now();
  for(unsigned j=0;j<1000;++j){auto it=cache.find(K{l.p,r.p,opid});require(it!=cache.end()&&it->second==z.p,"cached root");hits++;}
  repeat=us(t);require(x.count(z.p)==exp.size(),"cache cardinality");for(U v:exp)require(x.query(z.p,v),"cache membership");
  nodes=x.nodes(z.p);mem=x.memory();
  t=Clock::now();cache.clear();z=Ref{};dup=Ref{};l=Ref{};r=Ref{};reclaim=us(t);
 }else{
  auto run=[&]<class S>(S& x){
   auto l=x.compile(a,fuel),r=x.compile(b,fuel),dup=x.compile(ar,fuel);
   if(!x.contains(l)||!x.contains(r)||!x.contains(dup))throw Exhausted{};
   require(x.equivalent(l,dup)==asc::Answer::yes,"dedup");
   setup=us(t);t=Clock::now();auto z=x.compose(l,r,op,fuel);first=us(t);if(!x.contains(z))throw Exhausted{};
   t=Clock::now();
   for(unsigned j=0;j<1000;++j){auto y=x.compose(l,r,op,fuel);if(!x.contains(y))throw Exhausted{};require(x.equivalent(z,y)==asc::Answer::yes,"cached root");hits++;if constexpr(std::is_same_v<S,asc::ManagedKnowledgeStore>)require(x.release(y),"release");}
   repeat=us(t);
   asc::DecisionIndex out(cap);require(x.export_graph(z,out),"export");U n=0;bool full=false;require(out.cardinality(n,full)&&!full&&n==exp.size(),"cache cardinality");
   for(U v:exp)require(x.query(z,v)==asc::Answer::yes,"cache membership");
   nodes=x.nodes();mem=x.live_heap();
   if constexpr(std::is_same_v<S,asc::ManagedKnowledgeStore>){t=Clock::now();require(x.release(z)&&x.release(l)&&x.release(r)&&x.release(dup),"release roots");x.collect();reclaim=us(t);}
  };
  if(p=="knowledge"){asc::KnowledgeStore x(cap);run(x);}else if(p=="managed"){asc::ManagedKnowledgeStore x(cap);run(x);}else throw std::runtime_error("policy");
 }
 std::cout<<"CACHE,"<<setup<<","<<first<<","<<repeat<<","<<reclaim<<","<<hits<<","<<nodes<<","<<mem<<","<<rss()<<"\n";
}
void mixed(const std::string& p){
 std::mt19937_64 rng(0x415343334d4958ULL);std::vector<std::pair<std::vector<U>,std::vector<U>>> tasks;
 for(unsigned i=0;i<32;++i){std::vector<U>a{1,2,4,8},b{1,3,7};a.push_back(rng()%64+1);b.push_back(rng()%64+1);tasks.emplace_back(a,b);}
 std::vector<std::vector<U>> ex;for(unsigned i=0;i<tasks.size();++i)ex.push_back(expected_algebra(sums(tasks[i].first),sums(tasks[i].second),static_cast<asc::SetOp>(i%4)));
 double total=0,reclaim=0;U nodes=0,mem=0,checks=0;
 if(p=="carry"){CuddSet x;auto t=Clock::now();for(unsigned i=0;i<tasks.size();++i){auto l=x.build(tasks[i].first),r=x.build(tasks[i].second);auto z=x.compose(l.p,r.p,static_cast<asc::SetOp>(i%4));require(x.count(z.p)==ex[i].size(),"mixed count");for(U v:ex[i]){require(x.query(z.p,v),"mixed membership");checks++;}}total=us(t);mem=x.memory();}
 else if(p=="managed"){asc::ManagedKnowledgeStore x(cap);auto t=Clock::now();for(unsigned i=0;i<tasks.size();++i){auto l=x.compile(tasks[i].first,fuel),r=x.compile(tasks[i].second,fuel);if(!x.contains(l)||!x.contains(r))throw Exhausted{};auto z=x.compose(l,r,static_cast<asc::SetOp>(i%4),fuel);if(!x.contains(z))throw Exhausted{};asc::DecisionIndex out(cap);require(x.export_graph(z,out),"export");U n=0;bool full=false;require(out.cardinality(n,full)&&!full&&n==ex[i].size(),"mixed count");for(U v:ex[i]){require(x.query(z,v)==asc::Answer::yes,"mixed membership");checks++;}require(x.release(z)&&x.release(l)&&x.release(r),"release");}total=us(t);nodes=x.nodes();mem=x.live_heap();t=Clock::now();x.collect();reclaim=us(t);}
 else throw std::runtime_error("mixed policy");
 std::cout<<"MIXED,"<<total<<","<<reclaim<<","<<checks<<","<<nodes<<","<<mem<<","<<rss()<<"\n";
}
void system_test(unsigned id,const std::string& p){
 auto c=phase_case(id,0);auto q=probes(c);std::vector<asc::Answer> ans(q.size());double elapsed=0;auto t=Clock::now();
 if(p=="carry"){CuddSet x;auto z=x.build(c.w);for(size_t i=0;i<q.size();++i)ans[i]=x.query(z.p,q[i])?asc::Answer::yes:asc::Answer::no;elapsed=us(t);}
 else if(p=="batch"){auto st=asc::decide_batch(c.w,q,ans,cap);elapsed=us(t);if(st.status!=asc::Answer::yes)throw Exhausted{};}
 else if(p=="adaptive"){asc::AdaptiveSet x(cap,{4096,1ULL<<22});asc::AdaptiveSet::Policy pol;pol.fuel=fuel;if(!x.build(c.w,pol))throw Exhausted{};for(size_t i=0;i<q.size();++i)ans[i]=x.query(q[i]);elapsed=us(t);}
 else if(p=="direct"){
  if(c.kind==1||c.kind==4){for(size_t i=0;i<q.size();++i){bool yes=c.kind==1?q[i]<(U(1)<<c.n):q[i]<=7*U(c.n)&&q[i]%7==0;ans[i]=yes?asc::Answer::yes:asc::Answer::no;}}
  else if(c.kind==0){auto v=sums(c.w);for(size_t i=0;i<q.size();++i)ans[i]=std::binary_search(v.begin(),v.end(),q[i])?asc::Answer::yes:asc::Answer::no;}
  else throw std::runtime_error("ineligible direct baseline");
  elapsed=us(t);
 }else throw std::runtime_error("system policy");
 U hits=0;for(size_t i=0;i<q.size();++i){if(ans[i]==asc::Answer::resource)throw Exhausted{};require(ans[i]==(c.query(q[i])?asc::Answer::yes:asc::Answer::no),"system membership");hits+=ans[i]==asc::Answer::yes;}
 std::cout<<"SYSTEM,"<<elapsed<<","<<q.size()<<","<<hits<<","<<rss()<<"\n";
}
int main(int argc,char** argv){try{if(argc!=5)return 2;std::string mode=argv[1],p=argv[4];unsigned id=std::stoul(argv[2]),arg=std::stoul(argv[3]);if(mode=="cache")cache_test(id,arg,p);else if(mode=="mixed")mixed(p);else if(mode=="system")system_test(id,p);else return 2;return 0;}catch(const Exhausted&){return 3;}catch(const std::bad_alloc&){return 3;}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
