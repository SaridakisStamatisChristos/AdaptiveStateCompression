#include "portfolio.hpp"
#include "portfolio_r8.hpp"
#ifdef ASCX_NATIVE_CUDD
#define main ascx_phase2_driver_main
#include "../../../benchmarks/cudd/phase2/phase2.cpp"
#undef main
#else
#include "../recovered/baseline/asc.hpp"
#endif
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
void result_batch(const Input&a,const ascx::r8::Portfolio& x,double build){
    auto t=C::now();auto c=x.count();double card=us(t);if(c.full||c.low!=a.truth.size())throw std::runtime_error("cardinality");
    t=C::now();U hits=x.count_matches(a.queries);double first=us(t);t=C::now();U repeat=x.count_matches(a.queries);double warm=us(t);
    std::vector<std::uint8_t> batch(a.queries.size());x.query_batch(a.queries,batch);U expected=0;for(size_t i=0;i<a.queries.size();++i){U v=a.queries[i];bool yes=std::binary_search(a.truth.begin(),a.truth.end(),v);expected+=yes;if(x.query(v)!=yes||batch[i]!=yes)throw std::runtime_error("query");}if(hits!=expected||repeat!=expected)throw std::runtime_error("timed hits");for(U v:a.truth)if(!x.query(v))throw std::runtime_error("positive");
    std::cout<<"exact,"<<x.kind()<<",0,"<<build<<",0,"<<card<<","<<first<<","<<warm<<","<<rss()<<","<<a.truth.size()<<"\n";
}
void run(unsigned f,unsigned seed,const std::string& p){auto a=create(f,seed);auto t=C::now();
    if(p=="r8"||p=="r8_batch"){auto x=ascx::r8::Portfolio::build(a.w);double build=us(t);if(p=="r8_batch")result_batch(a,x,build);else result(a,[&](U v){return x.query(v);},[&](){auto c=x.count();if(c.full)throw std::runtime_error("unexpected full");return c.low;},0,build,0,x.kind());}
    else if(p=="portfolio"){auto x=ascx::Portfolio::build(a.w);double build=us(t);result(a,[&](U v){return x.query(v);},[&](){auto c=x.count();if(c.full)throw std::runtime_error("unexpected full");return c.low;},0,build,0,x.kind());}
    else if(p=="decision"){asc::DecisionIndex x(256ULL<<20,{4096,1ULL<<22});double setup=us(t);t=C::now();if(!x.build(a.w,100000000))throw ascx::AlgebraResource{};double build=us(t);result(a,[&](U v){return x.query(v)==asc::Answer::yes;},[&](){U n;bool full;if(!x.cardinality(n,full)||full)throw std::runtime_error("count");return n;},setup,build,0,"decision");}
    else if(p=="adaptive"){asc::AdaptiveSet x(256ULL<<20,{4096,1ULL<<22});asc::AdaptiveSet::Policy policy;policy.fuel=100000000;double setup=us(t);t=C::now();if(!x.build(a.w,policy))throw ascx::AlgebraResource{};double build=us(t);result(a,[&](U v){return x.query(v)==asc::Answer::yes;},[&](){U n;bool full;if(!x.cardinality(n,full)||full)throw std::runtime_error("count");return n;},setup,build,0,"adaptive");}
    else if(p=="radix"){V s{0};for(U v:a.w)if(v)s=ascx::shift_merge(s,v,262144);rs::Index x(std::move(s));double build=us(t);result(a,[&](U v){return x.query(v);},[&](){return x.values().size();},0,build,0,"radix");}
#ifdef ASCX_NATIVE_CUDD
    else if(p=="carry"){CuddSet x;double setup=us(t);t=C::now();auto z=x.build(a.w);double build=us(t);result(a,[&](U v){return x.query(z.p,v);},[&](){return x.count(z.p);},setup,build,0,"carry");}
    else if(p=="native"||p=="auto_sift"||p=="auto_window"||p=="post") {Native x(64);if(p=="auto_sift"||p=="auto_window")x.automatic(p=="auto_window");double setup=us(t);t=C::now();auto z=x.build(a.w);double build=us(t),post=0;if(p=="post"){t=C::now();x.sift();post=us(t);}result(a,[&](U v){return x.query(z.p,v);},[&](){return x.count(z.p);},setup,build,post,p.c_str());}
#endif
    else throw std::invalid_argument("unknown policy");
}
}
int main(int argc,char** argv){if(argc!=4)return 2;try{qual::run(std::stoul(argv[1]),std::stoul(argv[2]),argv[3]);}catch(const od8::Resource&){std::cout<<"resource\n";}catch(const od::Resource&){std::cout<<"resource\n";}catch(const ascx::AlgebraResource&){std::cout<<"resource\n";}catch(const std::bad_alloc&){std::cout<<"resource\n";}
#ifdef ASCX_NATIVE_CUDD
catch(const Exhausted&){std::cout<<"resource\n";}
#endif
catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
