#include "asc-symbolic.hpp"
#define asc asc_rc2
#include "asc-rc2-frozen.hpp"
#undef asc
#include <iostream>
#include <vector>
#include <random>
#include <iomanip>
#include <string>
#include <limits>
using U=asc::U; using V=std::vector<U>;
constexpr U cap=64ULL<<20,M=~U(0);
struct Case {std::string name; V w; unsigned family=0,param=0;};
// An independent baseline: materialize each half, sort one and query
// exact clipped sums by complement. No ASC code is used in this baseline.
struct MITM {
    V l,r;
    bool build(const V& a){
        unsigned n=static_cast<unsigned>(a.size()),k=n/2;
        if(n-k>=63)return false;
        U ln=U(1)<<k,rn=U(1)<<(n-k);
        if(ln>cap/sizeof(U)||rn>cap/sizeof(U)-ln)return false;
        l.reserve(ln);r.reserve(rn);l.push_back(0);r.push_back(0);
        for(unsigned i=0;i<n;++i){auto& v=i<k?l:r;U old=v.size();
            for(U j=0;j<old;++j)if(a[i]<=M-v[j])v.push_back(v[j]+a[i]);}
        std::sort(r.begin(),r.end());return true;
    }
    bool query(U t)const{for(U x:l)if(x<=t&&std::binary_search(r.begin(),r.end(),t-x))return true;return false;}
    U bytes()const{return (l.capacity()+r.capacity())*sizeof(U);}
};
static volatile unsigned sink=0;
using Clock=std::chrono::steady_clock;
template<class F> double timed(F&& f){auto a=Clock::now();f();return std::chrono::duration<double,std::micro>(Clock::now()-a).count();}
static double median(std::vector<double> x){std::sort(x.begin(),x.end());return x[x.size()/2];}
int main(){
    std::mt19937_64 rng(202612121500ULL);
    std::vector<Case> cases;
    for(unsigned n:{4U,8U,16U,24U,32U}){
        Case c{"bridge_"+std::to_string(n),{},1,n};
        for(unsigned j=0;j<n;++j)c.w.push_back(U(1)<<(2*j));
        c.w.push_back((U(1)<<(2*n-1))+1);cases.push_back(c);
    }
    for(unsigned m:{4U,8U,10U,12U,14U}){
        Case c{"paired_"+std::to_string(m),{},2,m};
        for(unsigned j=0;j<m;++j)c.w.push_back((U(1)<<j)+(U(1)<<(j+m)));
        cases.push_back(c);
    }
    for(unsigned n:{16U,32U,64U}){
        Case c{"binary_"+std::to_string(n),{},3,n};
        for(unsigned j=0;j<n;++j)c.w.push_back(U(1)<<j);cases.push_back(c);
    }
    for(unsigned n:{12U,20U,64U}){
        Case c{"dense_"+std::to_string(n),{}};
        for(unsigned j=0;j<n;++j)c.w.push_back(1+rng()%1000);cases.push_back(c);
    }
    for(unsigned n:{8U,12U,16U,20U}){
        Case c{"wide_"+std::to_string(n),{}};
        for(unsigned j=0;j<n;++j)c.w.push_back(1+(rng()&((U(1)<<45)-1)));cases.push_back(c);
    }
    std::cout<<"case,weights,queries,cap,states,rc2_status,v15_status,mitm_status,rc2_nodes,v15_nodes,rc2_peak,v15_peak,mitm_payload,rc2_build_us,v15_build_us,mitm_build_us,rc2_query_batch_us,v15_query_batch_us,mitm_query_batch_us\n";
    std::cout<<std::setprecision(9);
    for(auto& c:cases){
        U total=0;for(U x:c.w)total+=std::min(x,M-total);
        V q;std::vector<bool> expected;MITM ref;bool rb=ref.build(c.w);
        // Independent byte DP for the one small-span case whose MITM cannot fit.
        std::vector<unsigned char> dense;
        if(!rb&&c.family==0){if(total>1000000)return 9;dense.resize(total+1);dense[0]=1;for(U x:c.w)for(U t=total+1;t-->x;)dense[t]|=dense[t-x];}
        for(unsigned k=0;k<64;++k){
            U t=0;if(k%2){for(U x:c.w)if((rng()&1)&&x<=M-t)t+=x;}
            else t=total==M?rng():rng()%(total+1);
            q.push_back(t);bool e=false;
            if(c.family==1){unsigned n=c.param;U allowed=3,top=U(1)<<(2*n-1);allowed|=top;
                for(unsigned j=1;j<n;++j)allowed|=U(1)<<(2*j);
                e=!(t&~allowed)&&((t&top)?((t&3)==1||(t&3)==2):(t&3)<=1);}
            else if(c.family==2){unsigned m=c.param;U mask=(U(1)<<m)-1;e=(t&mask)==(t>>m);}
            else if(c.family==3)e=t<=total;
            else e=rb?ref.query(t):dense[t]!=0;
            if(rb&&ref.query(t)!=e)return 2;
            expected.push_back(e);
        }
        asc_rc2::DecisionIndex baseline(cap);asc::DecisionIndex candidate(cap);
        bool old=baseline.build(c.w),now=candidate.build(c.w);
        if(old!=now)return 3;
        for(unsigned i=0;i<q.size();++i){if(old&&((baseline.query(q[i])==asc_rc2::Answer::yes)!=expected[i]))return 4;if(now&&((candidate.query(q[i])==asc::Answer::yes)!=expected[i]))return 5;}
        if(old&&baseline.nodes()!=candidate.nodes())return 6;
        U old_peak=baseline.peak_heap(),now_peak=candidate.peak_heap();
        U count=0;bool full=false;std::string states="NA";
        if(now&&candidate.cardinality(count,full))states=full?"18446744073709551616":std::to_string(count);
        std::vector<double> b0,b1,b2,t0,t1,t2;
        for(unsigned rep=0;rep<7;++rep){
            auto old_run=[&](){asc_rc2::DecisionIndex d(cap);bool ok=false;b0.push_back(timed([&]{ok=d.build(c.w);}));if(ok!=old)std::abort();if(ok)t0.push_back(timed([&]{unsigned s=0;for(U t:q)s+=d.query(t)==asc_rc2::Answer::yes;sink=s;}));};
            auto new_run=[&](){asc::DecisionIndex d(cap);bool ok=false;b1.push_back(timed([&]{ok=d.build(c.w);}));if(ok!=now)std::abort();if(ok)t1.push_back(timed([&]{unsigned s=0;for(U t:q)s+=d.query(t)==asc::Answer::yes;sink=s;}));};
            if(rep%2){new_run();old_run();}else{old_run();new_run();}
            if(rb){MITM m;b2.push_back(timed([&]{if(!m.build(c.w))std::abort();}));t2.push_back(timed([&]{unsigned s=0;for(U t:q)s+=m.query(t);sink=s;}));}
        }
        auto num=[](const std::vector<double>& x){return x.empty()?std::string("NA"):std::to_string(median(x));};
        std::cout<<c.name<<','<<c.w.size()<<','<<q.size()<<','<<cap<<','<<states<<','<<(old?"exact":"resource")<<','<<(now?"exact":"resource")<<','<<(rb?"exact":"resource")<<','<<baseline.nodes()<<','<<candidate.nodes()<<','<<old_peak<<','<<now_peak<<','<<ref.bytes()<<','<<num(b0)<<','<<num(b1)<<','<<num(b2)<<','<<num(t0)<<','<<num(t1)<<','<<num(t2)<<std::endl;
    }
}
