#include "inplace.hpp"
#include "asc.hpp"
#include <iostream>
#include <chrono>
#include <random>
#include <sys/resource.h>
namespace qual {
using U=ascx::U;using V=std::vector<U>;using C=std::chrono::steady_clock;
constexpr U MAX=ascx::MAX;
struct Input{V w,truth,queries;};
Input create(unsigned f,unsigned seed){
    std::mt19937_64 g(0x484f4c444f5554ULL+1009ULL*seed+f);Input a;
    unsigned n=f==4?15:14;
    for(unsigned i=0;i<n;++i){U x=0;switch(f){
        case 0:x=g()&((U(1)<<60)-1);break;
        case 1:x=g();break;
        case 2:x=2+g()%8192;break;
        case 3:x=(U(1)<<i)|(U(1)<<(27-i));break;
        case 4:x=(i%3==2?3ULL:1ULL)<<((i/3)*3);break;
        case 5:x=i%3==0?MAX-g()%128:32+g()%256;break;
        case 6:x=(U(1)<<(2*i))+(g()&((U(1)<<(2*i))-1));break;
        default:throw std::invalid_argument("family");}a.w.push_back(x);}
    std::shuffle(a.w.begin(),a.w.end(),g);
    // Independent mask enumeration; not the candidate's shift-merge algorithm.
    for(U mask=0;mask<(U(1)<<n);++mask){U sum=0;bool valid=true;for(unsigned i=0;i<n;++i)if(mask>>i&1){if(a.w[i]>MAX-sum){valid=false;break;}sum+=a.w[i];}if(valid)a.truth.push_back(sum);}
    std::sort(a.truth.begin(),a.truth.end());a.truth.erase(std::unique(a.truth.begin(),a.truth.end()),a.truth.end());
    for(unsigned i=0;i<8192;++i){U x=g();if(i%3){x=a.truth[g()%a.truth.size()];if(i%3==1&&x<MAX)++x;}a.queries.push_back(x);}return a;
}
double us(C::time_point t){return std::chrono::duration<double,std::micro>(C::now()-t).count();}
long rss(){rusage r{};getrusage(RUSAGE_SELF,&r);return r.ru_maxrss;}
template<class Query,class Count>void result(const Input&a,Query query,Count count,double setup,double build,double post,const char*kind){
    auto t=C::now();auto c=count();double card=us(t);if(c!=a.truth.size())throw std::runtime_error("cardinality");
    t=C::now();U hits=0;for(U x:a.queries)hits+=query(x);double first=us(t);
    t=C::now();U repeat=0;for(U x:a.queries)repeat+=query(x);double warm=us(t);
    U expected=0;for(U x:a.queries){bool v=std::binary_search(a.truth.begin(),a.truth.end(),x);expected+=v;if(query(x)!=v)throw std::runtime_error("query");}if(hits!=expected||repeat!=expected)throw std::runtime_error("timed hits");for(U x:a.truth)if(!query(x))throw std::runtime_error("positive");
    std::cout<<"exact,"<<kind<<","<<setup<<","<<build<<","<<post<<","<<card<<","<<first<<","<<warm<<","<<rss()<<","<<a.truth.size()<<"\n";
}

void run(unsigned f,unsigned seed,const std::string& p){auto a=create(f,seed);auto t=C::now();
 if(p=="r8"){auto x=ascx::r8::Portfolio::build(a.w);double build=us(t);result(a,[&](U v){return x.query(v);},[&](){auto c=x.count();if(c.full)throw std::runtime_error("unexpected full");return c.low;},0,build,0,x.kind());}
 else if(p=="radix"){V s{0};for(U v:a.w)if(v)s=ascx::r8::shift_merge(s,v,262144);rs::Index x(std::move(s));double build=us(t);result(a,[&](U v){return x.query(v);},[&](){return x.values().size();},0,build,0,"radix");}
 else if(p=="r10"||p=="hash"){auto x=ascx::r10::Engine::build(a.w,p=="hash");double build=us(t);result(a,[&](U v){return x.query(v);},[&](){auto c=x.count();if(c.full)throw std::runtime_error("unexpected full");return c.low;},0,build,0,x.kind());}
 else if(p=="ip_radix"||p=="ip_hash"||p=="ip_auto"||p=="ip_cold"){using M=ascx::r102::Sparse::Mode;auto mode=p=="ip_radix"?M::radix:p=="ip_hash"?M::hash:M::automatic;auto x=ascx::r102::Engine::build(a.w,mode,p=="ip_cold"?0:8192);double build=us(t);result(a,[&](U v){return x.query(v);},[&](){auto c=x.count();if(c.full)throw std::runtime_error("unexpected full");return c.low;},0,build,0,x.kind());}
 else if(p=="fast_radix"||p=="fast_hash"||p=="fast_auto"){using M=ascx::r101::Sparse::Mode;auto mode=p=="fast_radix"?M::radix:p=="fast_hash"?M::hash:M::automatic;auto x=ascx::r101::Engine::build(a.w,mode,8192);double build=us(t);result(a,[&](U v){return x.query(v);},[&](){auto c=x.count();if(c.full)throw std::runtime_error("unexpected full");return c.low;},0,build,0,x.kind());}
 else if(p=="adaptive"){asc::AdaptiveSet x(256ULL<<20,{4096,1ULL<<22});asc::AdaptiveSet::Policy policy;policy.fuel=100000000;double setup=us(t);t=C::now();if(!x.build(a.w,policy))throw ascx::AlgebraResource{};double build=us(t);result(a,[&](U v){return x.query(v)==asc::Answer::yes;},[&](){U n;bool full;if(!x.cardinality(n,full)||full)throw std::runtime_error("count");return n;},setup,build,0,"adaptive");}
 else throw std::invalid_argument("policy");}
}
int main(int argc,char** argv){if(argc!=4)return 2;try{qual::run(std::stoul(argv[1]),std::stoul(argv[2]),argv[3]);}catch(const od8::Resource&){std::cout<<"resource\n";}catch(const ascx::AlgebraResource&){std::cout<<"resource\n";}catch(const std::bad_alloc&){std::cout<<"resource\n";}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
