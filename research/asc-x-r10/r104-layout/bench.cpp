#ifdef R103_R7
#include "portfolio.hpp"
#else
#include "../r104-repair/repair_session.hpp"
#include "../r104-word/stride_session.hpp"
#include "../r104-bank/descriptor_session.hpp"
#include "session.hpp"
#include "../r104-inline-cache/session.hpp"
#include "../r104-uniform/session.hpp"
#include "../r104-publication/session.hpp"
#include "../r104-inline/session.hpp"
#include "../r104-direct-publication/session.hpp"
#include "cert_combined.hpp"
#include "g_combined.hpp"
#include "i_combined.hpp"
#include "../r103/j_combined.hpp"
#include "unified_session.hpp"
#include "../r104/session.hpp"
#include "hot_session.hpp"
#include "asc.hpp"
#endif
#include <chrono>
#include <iostream>
#include <random>
#include <sys/resource.h>
#ifdef R9_CUDD
#define main phase2_closure_main
#include "../../../benchmarks/cudd/phase2_closure/closure.cpp"
#undef main
#endif
#ifdef R9_SYLVAN
#include <sylvan.h>
#include <atomic>
#include <unistd.h>
#endif
namespace r9b {
using namespace ascx;
using V=std::vector<U>;
#ifdef R103_R7
using P=Portfolio;using W=od::W;
#else
using P=r8::Portfolio;using W=od8::W;
#endif
using Clock=std::chrono::steady_clock;
double us(Clock::time_point t){return std::chrono::duration<double,std::micro>(Clock::now()-t).count();}
long rss(){rusage r{};getrusage(RUSAGE_SELF,&r);return r.ru_maxrss;}
V enumerate(const V& w){V r;for(U mask=0;mask<(U(1)<<w.size());++mask){U sum=0;bool valid=true;for(size_t i=0;i<w.size();++i)if(mask>>i&1){if(w[i]>MAX-sum){valid=false;break;}sum+=w[i];}if(valid)r.push_back(sum);}std::sort(r.begin(),r.end());r.erase(std::unique(r.begin(),r.end()),r.end());return r;}
V oracle(const V&a,const V&b,Op op){V r;if(op==Op::minkowski){for(U x:a)for(U y:b)if(x<=MAX-y)r.push_back(x+y);std::sort(r.begin(),r.end());r.erase(std::unique(r.begin(),r.end()),r.end());}else if(op==Op::unite)std::set_union(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(r));else if(op==Op::intersect)std::set_intersection(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(r));else std::set_difference(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(r));return r;}
struct Truth {V exact,probe;bool symbolic=false;unsigned right=3,digits=20;Op op=Op::unite;
 bool has(U t)const{if(!symbolic)return std::binary_search(exact.begin(),exact.end(),t);if(digits<22&&t>>(3*digits))return false;bool a=true,b=true,s=true;for(unsigned i=0;i<digits;++i){U d=(t>>(3*i))&7;a&=(d==0||d==1);b&=(d==0||d==right);s&=(d==0||d==1||d==right||d==right+1);}switch(op){case Op::unite:return a||b;case Op::intersect:return a&&b;case Op::difference:return a&&!b;case Op::minkowski:return s;}return false;}
 W count()const{if(!symbolic)return W(exact.size());switch(op){case Op::unite:return W((U(1)<<(digits+1))-1);case Op::intersect:return W(1);case Op::difference:return W((U(1)<<digits)-1);case Op::minkowski:return W(U(1)<<(2*digits));}throw std::logic_error("op");}
};
struct Case{std::array<V,3> w;Truth first,changed;};
Case create(unsigned family,unsigned seed,Op op){std::mt19937_64 g(0x523900ULL+1009ULL*seed+family);Case c;unsigned digits=19+(seed%3),r1=2+(seed%2),r2=5-r1;for(unsigned side=0;side<3;++side){auto& w=c.w[side];if(family==6){for(unsigned i=0;i<digits;++i)w.push_back(U(side==0?1:side==1?r1:r2)<<(3*i));}else for(unsigned i=0;i<9;++i){U v=0;switch(family){case 0:v=1+g()%128;break;case 1:v=g()&((U(1)<<60)-1);break;case 2:v=g();break;case 3:v=(U(1)<<i)+(U(1)<<(18-i));if(side&&i>=5)v+=side;break;case 4:v=(i%3==2?3ULL:1ULL)<<((i/3)*3+side);break;case 5:v=i%3==0?MAX-g()%128:1+g()%64;break;default:throw std::invalid_argument("family");}w.push_back(v);}std::shuffle(w.begin(),w.end(),g);}
 auto fill=[&](Truth& t,unsigned side){t.op=op;t.symbolic=family==6;t.right=side==1?r1:r2;t.digits=digits;if(!t.symbolic)t.exact=oracle(enumerate(c.w[0]),enumerate(c.w[side]),op);for(unsigned i=0;i<256;++i){U v=g();if(!t.symbolic&&!t.exact.empty()&&i%2){v=t.exact[g()%t.exact.size()];if(i%4==1&&v<MAX)++v;}if(t.symbolic){v=0;for(unsigned k=0;k<digits;++k){U d=g()%8;if(i%4==0)d=op==Op::minkowski?std::array<U,4>{0,1,t.right,t.right+1}[g()%4]:(i%8? t.right:1)*(g()%2);v|=d<<(3*k);}}t.probe.push_back(v);} };fill(c.first,1);fill(c.changed,2);return c;}
W wide(Count c){return c.full?W(1)<<64:W(c.low);}
template<class Query>void verify(Query q,W count,const Truth& t){if(count!=t.count())throw std::runtime_error("cardinality mismatch");for(U x:t.exact)if(!q(x))throw std::runtime_error("positive mismatch");for(U x:t.probe)if(q(x)!=t.has(x))throw std::runtime_error("probe mismatch");}
// All three operands and the first result remain live across repeat/changed measurements.
template<class F,class Q,class C>void timed(const Case& c,double setup,F f,Q q,C count,const char*kind){
 auto t=Clock::now();auto z=f(0,1);double first=us(t);
 t=Clock::now();auto zz=f(0,1);asm volatile("" : : "g"(&zz) : "memory");for(unsigned k=1;k<32;++k){zz=f(0,1);asm volatile("" : : "g"(&zz) : "memory");}double repeat=us(t)/32;
 t=Clock::now();auto y=f(0,2);double changed=us(t);
 t=Clock::now();auto card=count(z);double single_count=us(t);t=Clock::now();for(unsigned k=0;k<4096;++k){asm volatile("" : "+m"(z) : : "memory");auto v=count(z);asm volatile("" : : "g"(&v) : "memory");}double cardinality=us(t)/4096;
 t=Clock::now();size_t hits=0;for(U v:c.first.probe)hits+=q(z,v);asm volatile("" : : "g"(&hits) : "memory");double membership=us(t);
 auto mz=f(0,1),my=f(0,2);t=Clock::now();unsigned state=0x7351;
 for(unsigned k=0;k<32;++k){state=state*1664525u+1013904223u;if(state>>31){my=f(0,2);asm volatile("" : : "g"(&my) : "memory");}else{mz=f(0,1);asm volatile("" : : "g"(&mz) : "memory");}}
 double mixed=us(t)/32;size_t expected=0;for(U v:c.first.probe)expected+=c.first.has(v);if(hits!=expected)throw std::runtime_error("batch mismatch");
 verify([&](U v){return q(z,v);},card,c.first);verify([&](U v){return q(zz,v);},count(zz),c.first);verify([&](U v){return q(y,v);},count(y),c.changed);verify([&](U v){return q(mz,v);},count(mz),c.first);verify([&](U v){return q(my,v);},count(my),c.changed);
 std::cout<<"exact,"<<kind<<","<<setup<<","<<first<<","<<repeat<<","<<changed<<","<<cardinality<<","<<membership<<","<<mixed<<","<<rss()<<","<<card.hi<<","<<card.lo<<","<<single_count<<"\n";
}
#ifdef R103_R7
void local(const Case& c,Op op,const std::string& p){if(p!="r7")throw std::invalid_argument("r7 policy");auto t=Clock::now();std::vector<P>x;for(auto& w:c.w)x.push_back(P::build(w));double setup=us(t);timed(c,setup,[&](int a,int b){return P::compose(x[a],x[b],op);},[](auto& z,U v){return z.query(v);},[](auto& z){return wide(z.count());},"r7");}
#else
void local(const Case& c,Op op,const std::string& p){auto t=Clock::now();if(p=="aj"||p=="ak"||p=="al"){auto go=[&]<class S>(){S x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},p.c_str());};if(p=="aj")go.template operator()<r104layout::Session<false,false>>();else if(p=="ak")go.template operator()<r104layout::Session<true,false>>();else go.template operator()<r104layout::Session<true,true>>();return;}if(p=="radix"){std::vector<rs::Index> x;for(auto& w:c.w){V s{0};for(U v:w)if(v)s=r8::shift_merge(s,v,262144);x.emplace_back(std::move(s));}double setup=us(t);timed(c,setup,[&](int a,int b){return rs::Index(ascx::algebra(x[a].values(),x[b].values(),op));},[](auto& z,U v){return z.query(v);},[](auto& z){return W(z.values().size());},"raw_radix");}
else if(p=="adaptive"){using A=asc::AdaptiveSet;A::Policy policy;policy.fuel=100000000;auto make=[](){return std::make_unique<A>(256ULL<<20,asc::SymbolicLimits{4096,1ULL<<22});};std::vector<std::unique_ptr<A>> x;for(auto& w:c.w){auto a=make();if(!a->build(w,policy))throw AlgebraResource{};x.push_back(std::move(a));}double setup=us(t);timed(c,setup,[&](int a,int b){auto z=make();if(!z->compose(*x[a],*x[b],static_cast<asc::SetOp>(op),policy))throw AlgebraResource{};return z;},[](auto& z,U v){auto q=z->query(v);if(q==asc::Answer::resource)throw AlgebraResource{};return q==asc::Answer::yes;},[](auto& z){U n;bool full;if(!z->cardinality(n,full))throw AlgebraResource{};return full?W(1)<<64:W(n);},"adaptive");}
else if(p=="ad"||p=="ac"||p=="af"||p=="ag"||p=="ah"||p=="ai"){auto run=[&]<class S>(){S x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},p.c_str());};if(p=="ai")run.template operator()<r104ai::Session>();else if(p=="ah")run.template operator()<r104ah::Session>();else if(p=="ag")run.template operator()<r104ag::Session>();else if(p=="af")run.template operator()<r104af::Session>();else if(p=="ad")run.template operator()<r104ad::Session>();else run.template operator()<r104ac::Session>();}
else if(p=="aa"){ascx::r104aa::Session<true,true,true> x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"aa");}else if(p=="r"||p=="s"){auto run=[&]<bool fast>(){ascx::r104repair::Session<fast> x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},p.c_str());};if(p=="s")run.template operator()<true>();else run.template operator()<false>();}else if(p=="g"){r103g::Session x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"g");}else if(p=="k"){r104::KSession x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"k");}else if(p=="l"){r104::LSession x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"l");}else if(p=="n"){r104::NSession x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"n");}else if(p=="p"){r104p::Session x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"p");}else if(p=="j"){r103j::Session x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"j");}else if(p=="i"){r103i::Session x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"i");}else if(p=="f"){r103f::Session x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"f");}else if(p=="d"){r103d::Session x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"d");}else if(p=="r102"){r102::Session x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"r102");}else if(p=="r101"){r101::Session x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"r101");}else if(p=="r10"){r10::Session x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},"r10");}else if(p=="r8"){std::vector<P>x;for(auto& w:c.w)x.push_back(P::build(w));double setup=us(t);timed(c,setup,[&](int a,int b){return P::compose(x[a],x[b],op);},[](auto& z,U v){return z.query(v);},[](auto& z){return wide(z.count());},"r8");}else if(p=="view"){r9::ViewPlan x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(a,b,op);},[](auto& z,U v){return z.query(v);},[](auto& z){return wide(z.count());},x.symbolic()?"view":"numeric_view");}else if(p=="plan"){r9::ProductPlan x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(a,b,op);},[](auto& z,U v){return z.query(v);},[](auto& z){return wide(z.count());},x.symbolic()?"product_plan":"numeric_plan");}else if(p=="cache"){r9::Session x;std::vector<r9::Session::Handle> a;for(auto& w:c.w)a.push_back(x.compile(w));double setup=us(t);timed(c,setup,[&](int l,int r){return x.compose(a[l],a[r],op);},[](auto& z,U v){return z.get().query(v);},[](auto& z){return wide(z.get().count());},"whole_result_cache");}else if(p=="graph"){od8::Arena x;std::vector<od8::Ref> a;for(auto& w:c.w){x.budget(100000000);a.push_back(x.build(w));}double setup=us(t);timed(c,setup,[&](int l,int r){x.budget(100000000);return x.compose(a[l],a[r],unsigned(op));},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return x.count(z);},"shared_graph");}else throw std::invalid_argument("policy");}
#endif
#ifdef R9_CUDD
void cudd(const Case& c,Op op,const std::string& p){auto t=Clock::now();if(p=="carry_direct"||p=="carry_packed"){CuddSet x;std::vector<std::unique_ptr<Ref>> a,results;for(auto& w:c.w)a.push_back(std::make_unique<Ref>(x.build(w)));auto measure=[&](auto& cache){double setup=us(t);timed(c,setup,[&](int l,int r){return cache.get(l,r,op,[&]{auto z=std::make_unique<Ref>(x.compose(a.at(l)->p,a.at(r)->p,static_cast<asc::SetOp>(op)));size_t k=results.size();results.push_back(std::move(z));return k;});},[&](auto& z,U v){return x.query(results.at(z)->p,v);},[&](auto& z){auto n=x.count(results.at(z)->p);return W(U(n>>64),U(n));},p.c_str());};if(p=="carry_packed"){r101::PackedCache cache;measure(cache);}else{r10::DirectCache<size_t> cache;measure(cache);}}else if(p=="carry"||p=="carry_cache"){CuddSet x;std::vector<std::shared_ptr<Ref>> a;for(auto& w:c.w)a.push_back(std::make_shared<Ref>(x.build(w)));std::map<std::pair<int,int>,std::shared_ptr<Ref>> cache;double setup=us(t);auto fn=[&](int l,int r){auto k=std::pair{l,r};if(p=="carry_cache")if(auto it=cache.find(k);it!=cache.end())return it->second;auto z=std::make_shared<Ref>(x.compose(a[l]->p,a[r]->p,static_cast<asc::SetOp>(op)));if(p=="carry_cache")cache.emplace(k,z);return z;};timed(c,setup,fn,[&](auto& z,U v){return x.query(z->p,v);},[&](auto& z){auto n=x.count(z->p);return W(U(n>>64),U(n));},p.c_str());}else if(p=="fused"||p=="unfused"){if(op!=Op::minkowski)throw std::invalid_argument("relation op");Native x(192);std::vector<int> order;for(int i=0;i<64;++i){order.push_back(64+i);order.push_back(128+i);order.push_back(i);}x.shuffle(order);auto [rel,cube]=x.relation_plan();auto a=x.build(c.w[0],64),b=x.build(c.w[1],128),d=x.build(c.w[2],128);double setup=us(t);timed(c,setup,[&](int,int r){return x.apply_relation(a.p,r==1?b.p:d.p,rel.p,cube.p,p=="fused");},[&](auto& z,U v){return x.query(z.p,v);},[&](auto& z){auto n=x.count(z.p);return W(U(n>>64),U(n));},p.c_str());}else throw std::invalid_argument("cudd policy");}
#endif
#ifdef R9_SYLVAN
namespace sy {
using namespace sylvan;
struct Ref{BDD p=sylvan_false;explicit Ref(BDD x):p(sylvan_ref(x)){}Ref(const Ref&)=delete;Ref&operator=(const Ref&)=delete;Ref(Ref&& r)noexcept:p(std::exchange(r.p,sylvan_false)){}Ref&operator=(Ref&& r)noexcept{if(this!=&r){sylvan_deref(p);p=std::exchange(r.p,sylvan_false);}return *this;}~Ref(){sylvan_deref(p);}};
static std::atomic_flag refused=ATOMIC_FLAG_INIT;
[[noreturn]] void full(const char*,size_t,size_t){if(!refused.test_and_set()){static constexpr char m[]="resource\n";(void)::write(STDOUT_FILENO,m,sizeof(m)-1);std::_Exit(0);}for(;;){}}
struct Manager{Manager(){sylvan_set_limits(256ULL<<20,1,5);sylvan_init_package();sylvan_init_bdd();sylvan_set_table_full_handler(full);}~Manager(){sylvan_quit();}
Ref And(BDD a,BDD b){return Ref(sylvan_and(a,b));}Ref Or(BDD a,BDD b){return Ref(sylvan_or(a,b));}Ref Xor(BDD a,BDD b){return Ref(sylvan_xor(a,b));}
Ref var(unsigned i){return Ref(sylvan_ithvar(i));}
Ref shift(BDD root,U w,unsigned offset,unsigned stride){Ref map(sylvan_map_empty()),borrow(sylvan_false);for(unsigned i=0;i<64;++i){auto z=var(stride*i+offset);auto t=Xor(z.p,borrow.p);if(w>>i&1)t=Ref(sylvan_not(t.p));map=Ref(sylvan_map_add(map.p,stride*i+offset,t.p));borrow=(w>>i&1)?Or(sylvan_not(z.p),borrow.p):And(sylvan_not(z.p),borrow.p);}Ref p(sylvan_compose(root,map.p));return And(p.p,sylvan_not(borrow.p));}
Ref build(V w,unsigned offset=0,unsigned stride=1){Ref root(sylvan_true);for(unsigned i=64;i--;){auto v=var(stride*i+offset);root=And(root.p,sylvan_not(v.p));}std::sort(w.begin(),w.end());for(size_t i=0;i<w.size();){size_t j=i+1;while(j<w.size()&&w[j]==w[i])++j;size_t left=j-i,k=1;while(left){size_t take=std::min(k,left);if(w[i]&&take<=MAX/w[i]){auto p=shift(root.p,w[i]*take,offset,stride);root=Or(root.p,p.p);}left-=take;if(left)k=std::min(k*2,left);}i=j;}return root;}
std::pair<Ref,Ref> plan(){Ref rel(sylvan_true),carry(sylvan_false),cube(sylvan_true);for(unsigned i=0;i<64;++i){auto x=var(3*i),y=var(3*i+1),z=var(3*i+2);auto xy=Xor(x.p,y.p),s=Xor(xy.p,carry.p),eq=Xor(s.p,z.p);rel=And(rel.p,sylvan_not(eq.p));auto g=And(x.p,y.p),p=And(xy.p,carry.p);carry=Or(g.p,p.p);cube=And(cube.p,x.p);cube=And(cube.p,y.p);}rel=And(rel.p,sylvan_not(carry.p));return {std::move(rel),std::move(cube)};}
Ref compose(BDD a,BDD b,Op op,BDD rel,BDD cube){if(op==Op::unite)return Or(a,b);if(op==Op::intersect)return And(a,b);if(op==Op::difference)return And(a,sylvan_not(b));auto ab=And(a,b);return Ref(sylvan_and_exists(ab.p,rel,cube));}
unsigned bit(BDD p,bool sum){unsigned n=sylvan_var(p);if(sum){if(n%3!=2)throw std::runtime_error("unquantified support");n/=3;}if(n>=64)throw std::runtime_error("variable range");return n;}
bool query(BDD p,U v,bool sum){while(!sylvan_isconst(p))p=(v>>bit(p,sum)&1)?sylvan_high(p):sylvan_low(p);return p==sylvan_true;}
W count(BDD p,bool sum){std::unordered_map<BDD,W> memo;auto go=[&](auto&& self,BDD x,unsigned lev)->W{if(x==sylvan_false)return W(0);if(x==sylvan_true)return W(1)<<(64-lev);unsigned n=bit(x,sum);if(n<lev)throw std::runtime_error("variable order");if(auto it=memo.find(x);it!=memo.end())return it->second<<(n-lev);W c=self(self,sylvan_low(x),n+1)+self(self,sylvan_high(x),n+1);memo.emplace(x,c);return c<<(n-lev);};return go(go,p,0);}
};
struct Work{const Case* c;Op op;std::string policy;Clock::time_point t;std::exception_ptr error;};
VOID_TASK_1(execute,void*,arg){auto& w=*static_cast<Work*>(arg);try{Manager x;bool sum=w.op==Op::minkowski;Ref rel(sylvan_false),cube(sylvan_false);if(sum){auto p=x.plan();rel=std::move(p.first);cube=std::move(p.second);}std::vector<std::shared_ptr<Ref>> a;for(unsigned i=0;i<3;++i)a.push_back(std::make_shared<Ref>(x.build(w.c->w[i],sum&&i?1:0,sum?3:1)));std::map<std::pair<int,int>,std::shared_ptr<Ref>> cache;double setup=us(w.t);if(w.policy=="sylvan_direct"||w.policy=="sylvan_packed"){std::vector<std::unique_ptr<Ref>> results;auto measure=[&](auto& direct){setup=us(w.t);timed(*w.c,setup,[&](int l,int r){return direct.get(l,r,w.op,[&]{auto z=std::make_unique<Ref>(x.compose(a.at(l)->p,a.at(r)->p,w.op,rel.p,cube.p));size_t k=results.size();results.push_back(std::move(z));return k;});},[&](auto& z,U v){return x.query(results.at(z)->p,v,sum);},[&](auto& z){return x.count(results.at(z)->p,sum);},w.policy.c_str());};if(w.policy=="sylvan_packed"){r101::PackedCache cache;measure(cache);}else{r10::DirectCache<size_t> cache;measure(cache);}}else timed(*w.c,setup,[&](int l,int r){auto k=std::pair{l,r};if(w.policy=="sylvan_cache")if(auto it=cache.find(k);it!=cache.end())return it->second;auto z=std::make_shared<Ref>(x.compose(a[l]->p,a[r]->p,w.op,rel.p,cube.p));if(w.policy=="sylvan_cache")cache.emplace(k,z);return z;},[&](auto& z,U v){return x.query(z->p,v,sum);},[&](auto& z){return x.count(z->p,sum);},w.policy.c_str());}catch(...){w.error=std::current_exception();}}
void run(const Case& c,Op op,const std::string& p){Work w{&c,op,p,Clock::now(),{}};lace_start(p=="sylvan4"?4:1,100000);RUN(execute,&w);lace_stop();if(w.error)std::rethrow_exception(w.error);}
}
#endif
}
int main(int argc,char** argv){if(argc!=5)return 2;try{unsigned f=std::stoul(argv[1]),s=std::stoul(argv[2]),o=std::stoul(argv[3]);if(o>3)return 2;auto op=static_cast<ascx::Op>(o);std::string p=argv[4];auto c=r9b::create(f,s,op);
#ifdef R9_CUDD
if(p=="carry"||p=="carry_cache"||p=="carry_direct"||p=="carry_packed"||p=="fused"||p=="unfused")r9b::cudd(c,op,p);else
#endif
#ifdef R9_SYLVAN
if(p=="sylvan1"||p=="sylvan4"||p=="sylvan_cache"||p=="sylvan_direct"||p=="sylvan_packed")r9b::sy::run(c,op,p);else
#endif
r9b::local(c,op,p);
#ifdef R9_CUDD
}catch(const Exhausted&){std::cout<<"resource\n";
#endif
#ifdef R103_R7
}catch(const od::Resource&){std::cout<<"resource\n";}
#else
}catch(const od8::Resource&){std::cout<<"resource\n";}catch(const ascx::r8::ProductResource&){std::cout<<"resource\n";}
#endif
catch(const ascx::AlgebraResource&){std::cout<<"resource\n";}catch(const std::bad_alloc&){std::cout<<"resource\n";}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
