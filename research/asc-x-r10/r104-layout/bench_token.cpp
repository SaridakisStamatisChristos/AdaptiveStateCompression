#include "session.hpp"
#include "direct_session.hpp"
#include "token_session.hpp"
#include "../r104-inline-cache/session.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <sys/resource.h>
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
template<class S> void session(const Case& c,Op op,const std::string& p){auto t=Clock::now();S x({c.w.begin(),c.w.end()});double setup=us(t);timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},p.c_str());}
void local(const Case& c,Op op,const std::string& p){if(p=="ai")session<r104ai::Session>(c,op,p);else if(p=="al")session<r104layout::Session<true,true>>(c,op,p);else if(p=="am")session<r104am::Session<true,true>>(c,op,p);else if(p=="ao")session<r104ao::Session<true,true>>(c,op,p);else throw std::invalid_argument("policy");}
}
int main(int argc,char**argv){using namespace r9b;if(argc!=5)return 2;try{unsigned f=std::stoul(argv[1]),s=std::stoul(argv[2]);Op op=Op(std::stoul(argv[3]));local(create(f,s,op),op,argv[4]);return 0;}catch(const AlgebraResource&){std::cout<<"resource\n";return 0;}catch(const od8::Resource&){std::cout<<"resource\n";return 0;}catch(const std::bad_alloc&){std::cout<<"resource\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
