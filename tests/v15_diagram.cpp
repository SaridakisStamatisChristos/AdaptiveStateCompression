#include <asc/diagram.hpp>
#include <iostream>
#include <random>
#include <vector>
#include <cstdlib>
using namespace asc;
static U checks=0;
static void req(bool ok,const char* why){
    ++checks;
    if(!ok){std::cerr<<"FAIL "<<why<<'\n';std::exit(1);}
}
int main(){
    std::mt19937_64 rng(2026121215ULL);
    constexpr U M=~U(0), cap=128ULL<<20;
    for(unsigned n=2;n<=32;++n){
        std::vector<U> w;
        U ordinary=0,bridge=(U(1)<<(2*n-1))+1;
        for(unsigned j=0;j<n;++j){w.push_back(U(1)<<(2*j));ordinary|=w.back();}
        w.push_back(bridge);
        DecisionIndex d(cap);
        req(d.build(w),"bridge build");
        U count=0;bool full=false;
        req(d.cardinality(count,full)&&!full&&count==(U(1)<<(n+1)),"bridge cardinality");
        req(d.nodes()==n+63,"bridge exact node theorem");
        U top=U(1)<<(2*n-1),allowed=(ordinary&~U(1))|top|3;
        auto oracle=[&](U t){
            return !(t&~allowed)&&((t&top)?((t&3)==1||(t&3)==2):(t&3)<=1);
        };
        for(unsigned i=0;i<256;++i){
            U a=rng()&ordinary,t=a+(i%2?bridge:0);
            req(oracle(t)&&d.query(t)==Answer::yes,"bridge positive");
            t=rng()&(n<32?((U(1)<<(2*n))-1):M);
            req(d.query(t)==(oracle(t)?Answer::yes:Answer::no),"bridge predicate");
        }
        if(n<=7){
            std::vector<U> v{0};
            for(U x:w){auto z=v.size();for(std::size_t j=0;j<z;++j)v.push_back(v[j]+x);}
            std::sort(v.begin(),v.end());
            for(U t=0;t<(U(1)<<(2*n));++t)
                req(d.query(t)==(std::binary_search(v.begin(),v.end(),t)?Answer::yes:Answer::no),"bridge exhaustive");
        }
        std::cout<<"bridge n="<<n<<" states="<<count<<" nodes="<<d.nodes()<<'\n';
    }
    for(unsigned m=1;m<=12;++m){
        std::vector<U> w;
        for(unsigned i=0;i<m;++i)w.push_back((U(1)<<i)+(U(1)<<(i+m)));
        DecisionIndex d(cap,{4096,1ULL<<22});
        req(d.build(w,120000000),"paired build");
        U count=0;bool full=false;
        req(d.cardinality(count,full)&&!full&&count==(U(1)<<m),"paired cardinality");
        req(d.nodes()==3*(U(1)<<m)-3+64-2*m,"paired node theorem");
        U mask=(U(1)<<m)-1;
        for(unsigned i=0;i<256;++i){
            U v=rng()&mask;
            req(d.query(v|(v<<m))==Answer::yes,"paired positive");
            U t=rng()&((U(1)<<(2*m))-1);
            req(d.query(t)==((t&mask)==(t>>m)?Answer::yes:Answer::no),"paired predicate");
        }
        // Force exact interleaving by adjacent swaps, without the optimizer's
        // profitability heuristic. Verify the second variable-order formula.
        if(m<=8){
            OrderedDecisionIndex o(cap,1ULL<<22);req(o.build(d),"ordered build");
            for(unsigned k=0;k<m;++k){
                unsigned at=m+k,want=2*k+1;
                while(at>want){req(o.reorder_pair(at-1,at,{},false),"paired reorder");--at;}
            }
            req(o.nodes()==64+m,"paired interleaved theorem");
            for(U t=0;t<(U(1)<<(2*m));++t)
                req(o.query(t)==((t&mask)==(t>>m)?Answer::yes:Answer::no),"reordered exhaustive");
        }
        std::cout<<"paired m="<<m<<" states="<<count<<" nodes="<<d.nodes()<<'\n';
    }
    for(unsigned n=0;n<=64;++n){
        std::vector<U> w;
        for(unsigned j=0;j<n;++j)w.push_back(U(1)<<j);
        DecisionIndex d(cap);req(d.build(w),"binary powers build");
        U count=0;bool full=false;
        req(d.nodes()==64-n&&d.cardinality(count,full),"binary powers nodes");
        if(n==64)req(full,"full domain");
        else req(!full&&count==(U(1)<<n),"binary powers cardinality");
    }
    std::cout<<"diagram_checks="<<checks<<" mismatches=0\n";
}
