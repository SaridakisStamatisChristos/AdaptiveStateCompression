#define ASC_CUDD_LIBRARY_ONLY
// Native CUDD 3.0.0 subset-sum adapter, frozen research workload.
#ifdef ASC_PROBE
#include "asc-diagnostic.hpp"
extern "C" unsigned long asc_probe_peak_keys;
#else
#include "../../../asc.hpp"
#endif
#include <iomanip>
#include <cudd.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include <sys/resource.h>

using U=std::uint64_t;
using Wide=__uint128_t;
using Node=DdNode*;
using Clock=std::chrono::steady_clock;
U cap=256ULL<<20, fuel=100000000, nodecap=1ULL<<22;
constexpr U max=std::numeric_limits<U>::max();
struct Exhausted {};
void require(bool b,const char* why){if(!b)throw std::runtime_error(why);}
double us(Clock::time_point a){return std::chrono::duration<double,std::micro>(Clock::now()-a).count();}
struct Ref {
    DdManager* d=nullptr; Node p=nullptr;
    Ref()=default;
    Ref(DdManager* dd,Node n):d(dd),p(n){if(!p)throw Exhausted{};Cudd_Ref(p);}
    Ref(const Ref&)=delete;
    Ref& operator=(const Ref&)=delete;
    Ref(Ref&& r)noexcept:d(r.d),p(std::exchange(r.p,nullptr)){}
    Ref& operator=(Ref&& r)noexcept{
        if(this!=&r){if(p)Cudd_RecursiveDeref(d,p);d=r.d;p=std::exchange(r.p,nullptr);}
        return *this;
    }
    ~Ref(){if(p)Cudd_RecursiveDeref(d,p);}
};
struct Key{
    Node a,b; unsigned bit,carry;
    bool operator==(const Key&)const=default;
};
struct Hash{
    size_t operator()(const Key& k)const noexcept{
        size_t h=std::hash<Node>{}(k.a);
        h^=std::hash<Node>{}(k.b)+0x9e3779b9+(h<<6)+(h>>2);
        return h^(size_t(k.bit*2+k.carry)+0x9e3779b9+(h<<6)+(h>>2));
    }
};
class CuddSet {
    struct Manager {
        DdManager* p=Cudd_Init(64,0,CUDD_UNIQUE_SLOTS,CUDD_CACHE_SLOTS,cap);
        Manager(){if(!p)throw Exhausted{};Cudd_AutodynDisable(p);Cudd_SetMaxMemory(p,cap);
            Cudd_SetMaxLive(p,static_cast<unsigned>(nodecap));}
        ~Manager(){Cudd_Quit(p);}
    } manager;
    DdManager* d=manager.p;
    Node zero()const{return Cudd_ReadLogicZero(d);}
    Node one()const{return Cudd_ReadOne(d);}
    // All algebra is performed before reordering, in LSB-first order.
    Node branch(Node n,unsigned bit,unsigned value)const{
        Node r=Cudd_Regular(n);
        if(Cudd_IsConstant(r)||Cudd_NodeReadIndex(r)>bit)return n;
        require(Cudd_NodeReadIndex(r)==bit,"unordered cofactor");
        Node child=value?Cudd_T(r):Cudd_E(r);
        return Cudd_IsComplement(n)?Cudd_Not(child):child;
    }
    using Memo=std::unordered_map<Key,Ref,Hash>;
    U remaining=fuel;
    void spend(){if(!remaining)throw Exhausted{};--remaining;}
    Node shift(Node p,U weight,unsigned bit,unsigned carry,Memo& memo){
        if(p==zero())return zero();
        if(bit==64)return carry?zero():p;
        Key k{p,nullptr,bit,carry};
        if(auto it=memo.find(k);it!=memo.end())return it->second.p;
        spend();
        unsigned wb=unsigned((weight>>bit)&1), x=(wb+carry)&1;
        Node lo=shift(branch(p,bit,x),weight,bit+1,(x+wb+carry)>>1,memo);
        x^=1;
        Node hi=shift(branch(p,bit,x),weight,bit+1,(x+wb+carry)>>1,memo);
        Ref result(d,Cudd_bddIte(d,Cudd_bddIthVar(d,int(bit)),hi,lo));
        return memo.emplace(k,std::move(result)).first->second.p;
    }
    Node sum(Node a,Node b,unsigned bit,unsigned carry,Memo& memo){
        if(a==zero()||b==zero())return zero();
        if(bit==64)return carry?zero():one();
        if(std::less<Node>{}(b,a))std::swap(a,b);
        Key k{a,b,bit,carry};
        if(auto it=memo.find(k);it!=memo.end())return it->second.p;
        spend();
        Ref lo(d,zero()),hi(d,zero());
        for(unsigned x=0;x<2;++x)for(unsigned y=0;y<2;++y){
            unsigned v=x+y+carry;
            Node r=sum(branch(a,bit,x),branch(b,bit,y),bit+1,v>>1,memo);
            Ref& out=(v&1)?hi:lo;
            out=Ref(d,Cudd_bddOr(d,out.p,r));
        }
        Ref result(d,Cudd_bddIte(d,Cudd_bddIthVar(d,int(bit)),hi.p,lo.p));
        return memo.emplace(k,std::move(result)).first->second.p;
    }
public:
    Ref build(std::vector<U> w){
        remaining=fuel;
        Ref root(d,one());
        for(unsigned b=64;b--;)root=Ref(d,Cudd_bddIte(d,Cudd_bddIthVar(d,int(b)),zero(),root.p));
        std::sort(w.begin(),w.end());
        auto add=[&](U x){
            if(!x)return;
            Memo memo;
            Node r=shift(root.p,x,0,0,memo);
            root=Ref(d,Cudd_bddOr(d,root.p,r));
        };
        // Same binary multiplicity grouping as the specialized compiler.
        for(size_t i=0;i<w.size();){
            size_t j=i+1;while(j<w.size()&&w[j]==w[i])++j;
            size_t left=j-i,k=1;
            while(left){
                size_t take=std::min(k,left);
                // When a bundle exceeds uint64, no valid subset can select it.
                if(w[i]==0||take<=max/w[i])add(w[i]*U(take));
                left-=take;k*=2;
            }
            i=j;
        }
        return root;
    }
    Ref compose(Node a,Node b,asc::SetOp op){
        remaining=fuel;
        if(op==asc::SetOp::unite)return Ref(d,Cudd_bddOr(d,a,b));
        if(op==asc::SetOp::intersect)return Ref(d,Cudd_bddAnd(d,a,b));
        if(op==asc::SetOp::difference)return Ref(d,Cudd_bddAnd(d,a,Cudd_Not(b)));
        Memo memo;return Ref(d,sum(a,b,0,0,memo));
    }
    void reorder(){if(!Cudd_ReduceHeap(d,CUDD_REORDER_SIFT,0))throw Exhausted{};}
    bool query(Node p,U value)const{
        while(!Cudd_IsConstant(Cudd_Regular(p))){
            Node r=Cudd_Regular(p);
            auto bit=Cudd_NodeReadIndex(r);
            Node child=(value>>bit)&1?Cudd_T(r):Cudd_E(r);
            p=Cudd_IsComplement(p)?Cudd_Not(child):child;
        }
        return p==one();
    }
    Wide count(Node p)const{
        std::unordered_map<Node,Wide> memo;
        // Exact unsigned 128-bit counting; no floating-point minterm oracle.
        auto visit=[&](auto&& self,Node n,unsigned level)->Wide{
            if(n==zero())return 0;
            if(n==one())return Wide(1)<<(64-level);
            Node r=Cudd_Regular(n);
            unsigned l=unsigned(Cudd_ReadPerm(d,int(Cudd_NodeReadIndex(r))));
            require(l>=level&&l<64,"count order");
            if(auto i=memo.find(n);i!=memo.end())return i->second<<(l-level);
            Node lo=Cudd_E(r),hi=Cudd_T(r);
            if(Cudd_IsComplement(n)){lo=Cudd_Not(lo);hi=Cudd_Not(hi);}
            Wide c=self(self,lo,l+1)+self(self,hi,l+1);
            memo.emplace(n,c);return c<<(l-level);
        };
        return visit(visit,p,0);
    }
    U nodes(Node p)const{return U(Cudd_DagSize(p)-1);}
    U memory()const{return U(Cudd_ReadMemoryInUse(d));}
    U peak_live()const{return Cudd_ReadPeakLiveNodeCount(d);}
    U peak_alloc()const{return Cudd_ReadPeakNodeCount(d);}
    U keys()const{return Cudd_ReadKeys(d);}
    U error()const{return U(Cudd_ReadErrorCode(d));}
    U fuel_left()const{return remaining;}
};
std::vector<U> sums(const std::vector<U>& w){
    std::vector<U> r{0};
    for(U x:w){
        size_t n=r.size();
        for(size_t i=0;i<n;++i)if(r[i]<=max-x)r.push_back(r[i]+x);
        std::sort(r.begin(),r.end());r.erase(std::unique(r.begin(),r.end()),r.end());
    }
    return r;
}
bool contains(const std::vector<U>& r,U t){return std::binary_search(r.begin(),r.end(),t);}
void compare(asc::DecisionIndex& a,CuddSet& c,Node n,const std::vector<U>& r,
             std::mt19937_64& rng,U& checks){
    U cnt=0;bool full=false;
    require(a.cardinality(cnt,full)&&!full&&cnt==r.size(),"ASC cardinality");
    require(c.count(n)==r.size(),"CUDD cardinality");
    for(U t:r){require(a.query(t)==asc::Answer::yes&&c.query(n,t),"positive");++checks;}
    for(unsigned i=0;i<64;++i){
        U t=i%2?r[rng()%r.size()]+1:rng();
        bool v=contains(r,t);
        require(a.query(t)==(v?asc::Answer::yes:asc::Answer::no)&&c.query(n,t)==v,"probe");
        ++checks;
    }
}
void qualify(){
    std::mt19937_64 rng(0x4153434355444430ULL);
    U checks=0,algebra=0;
    for(unsigned i=0;i<1000;++i){
        std::vector<U> w(1+rng()%10);
        for(U& x:w){
            if(i%4==0)x=rng()%1000;
            else if(i%4==1)x=rng()&((U(1)<<60)-1);
            else if(i%4==2)x=rng()%8;
            else x=(rng()%3==0)?max-rng()%16:rng()%32;
        }
        auto r=sums(w);
        CuddSet c;auto n=c.build(w);
        asc::DecisionIndex a(cap,{4096,1ULL<<22});
        require(a.build(w,fuel),"qualification ASC resource");
        compare(a,c,n.p,r,rng,checks);
        if(i<96){
            std::vector<U> v(1+rng()%5);for(U& x:v)x=rng()%64;
            // Keep algebra test sizes bounded independently of wide input weights.
            std::vector<U> small;for(U x:w)small.push_back(x%64);
            auto l=sums(small),rr=sums(v);
            auto ca=c.build(small),cb=c.build(v);
            asc::DecisionIndex aa(cap),bb(cap),out(cap);
            require(aa.build(small,fuel)&&bb.build(v,fuel),"algebra operand");
            for(auto op:{asc::SetOp::unite,asc::SetOp::intersect,asc::SetOp::difference,asc::SetOp::minkowski}){
                std::vector<U> expected;
                if(op==asc::SetOp::unite)std::set_union(l.begin(),l.end(),rr.begin(),rr.end(),std::back_inserter(expected));
                else if(op==asc::SetOp::intersect)std::set_intersection(l.begin(),l.end(),rr.begin(),rr.end(),std::back_inserter(expected));
                else if(op==asc::SetOp::difference)std::set_difference(l.begin(),l.end(),rr.begin(),rr.end(),std::back_inserter(expected));
                else{
                    for(U x:l)for(U y:rr)if(x<=max-y)expected.push_back(x+y);
                    std::sort(expected.begin(),expected.end());
                    expected.erase(std::unique(expected.begin(),expected.end()),expected.end());
                }
                auto z=c.compose(ca.p,cb.p,op);
                require(out.compose(aa,bb,op,fuel),"ASC compose resource");
                U count=0;bool full=false;
                require(out.cardinality(count,full)&&!full&&count==expected.size()&&c.count(z.p)==expected.size(),"algebra count");
                for(U t=0;t<=1000;++t){
                    bool yes=contains(expected,t);
                    require(out.query(t)==(yes?asc::Answer::yes:asc::Answer::no)&&c.query(z.p,t)==yes,"algebra oracle");
                    ++algebra;
                }
            }
        }
        if(i%100==99)std::cout<<"QUAL_PROGRESS "<<i+1<<" "<<checks<<" "<<algebra<<std::endl;
    }
    // Explicit no-wrap algebra at uint64 boundary.
    CuddSet c; auto a=c.build({max}),b=c.build({1});
    auto z=c.compose(a.p,b.p,asc::SetOp::minkowski);
    require(c.count(z.p)==3&&c.query(z.p,0)&&c.query(z.p,1)&&c.query(z.p,max)&&!c.query(z.p,2),"overflow");
    std::cout<<"QUALIFIED cases=1000 membership="<<checks<<" algebra="<<algebra<<std::endl;
}
struct Case{
    std::string name;std::vector<U> w,oracle;int kind=0;unsigned n=0;
    bool query(U t)const{
        if(kind==1)return t<(U(1)<<n);
        if(kind==2){
            U mask=0;for(unsigned i=0;i<n;++i)mask|=U(1)<<(2*i);
            U bridge=(U(1)<<(2*n-1))+1;
            return !(t&~mask)||(t>=bridge&&!((t-bridge)&~mask));
        }
        if(kind==3){U mask=(U(1)<<n)-1;return t>>(2*n)==0&&(t&mask)==((t>>n)&mask);}
        if(kind==4)return t<=U(n)*7&&t%7==0;
        return contains(oracle,t);
    }
    Wide count()const{
        if(kind==1||kind==3)return Wide(1)<<n;
        if(kind==2)return Wide(1)<<(n+1);
        if(kind==4)return n+1;
        return oracle.size();
    }
};
Case make_case(unsigned i){
    Case c;std::mt19937_64 rng(0x8cdd002ULL+i);
    if(i<2){c.kind=1;c.n=i?60:40;c.name="powers_"+std::to_string(c.n);
        for(unsigned j=0;j<c.n;++j)c.w.push_back(U(1)<<j);}
    else if(i<4){c.kind=2;c.n=i==2?16:32;c.name="bridge_"+std::to_string(c.n);
        for(unsigned j=0;j<c.n;++j)c.w.push_back(U(1)<<(2*j));
        c.w.push_back((U(1)<<(2*c.n-1))+1);}
    else if(i<7){c.kind=3;c.n=8+4*(i-4);c.name="pairs_"+std::to_string(c.n);
        for(unsigned j=0;j<c.n;++j)c.w.push_back((U(1)<<j)+(U(1)<<(c.n+j)));}
    else if(i==7){c.kind=4;c.n=256;c.name="repeated_256";c.w.assign(c.n,7);}
    else if(i<12){c.n=8+2*(i-8);c.name="random60_"+std::to_string(c.n);
        for(unsigned j=0;j<c.n;++j)c.w.push_back(rng()&((U(1)<<60)-1));
        c.oracle=sums(c.w);}
    else if(i==12){c.n=128;c.name="dense_128";for(unsigned j=0;j<c.n;++j)c.w.push_back(rng()%64);c.oracle=sums(c.w);}
    else if(i==13){c.name="overflow";c.w={max,max-1,1,2,3,7,0};c.oracle=sums(c.w);}
    else throw std::runtime_error("unknown case");
    return c;
}
std::vector<U> probes(const Case& c){
    std::mt19937_64 rng(0x517cc1b7ULL);std::vector<U> q;
    for(unsigned i=0;i<8192;++i){
        U t=0;
        if(i%4==0)t=rng();
        else{
            for(U w:c.w)if((rng()&1)&&t<=max-w)t+=w;
            if(i%4==1&&t<max)++t;
        }
        q.push_back(t);
    }
    return q;
}
void bench(unsigned id,const std::string& engine,bool optimize){
    Case c=make_case(id);auto q=probes(c);
    std::vector<unsigned char> expected;for(U t:q)expected.push_back(c.query(t));
    double build=0,order=0,query=0;U nodes=0,before=0,mem=0;U hits=0;
    auto start=Clock::now();
    if(engine=="asc"){
        asc::DecisionIndex a(cap,{4096,1ULL<<22});
        if(!a.build(c.w,fuel))throw Exhausted{};
        build=us(start);before=a.nodes();
        U count=0;bool full=false;
        require(a.cardinality(count,full)&&(full?Wide(1)<<64:Wide(count))==c.count(),"ASC benchmark count");
        if(optimize){
            auto begin=Clock::now();asc::OrderedDecisionIndex b(cap,1ULL<<22);
            if(!b.build(a,c.w,64))throw Exhausted{};
            order=us(begin);nodes=b.nodes();mem=a.live_heap()+b.live_heap();
            for(size_t i=0;i<q.size();++i)require(b.query(q[i])==(expected[i]?asc::Answer::yes:asc::Answer::no),"ASC ordered benchmark");
            auto t=Clock::now();for(U x:q)hits+=b.query(x)==asc::Answer::yes;query=us(t);
        }else{
            nodes=before;mem=a.live_heap();
            for(size_t i=0;i<q.size();++i)require(a.query(q[i])==(expected[i]?asc::Answer::yes:asc::Answer::no),"ASC benchmark");
            auto t=Clock::now();for(U x:q)hits+=a.query(x)==asc::Answer::yes;query=us(t);
        }
    }else if(engine=="cudd"){
        CuddSet a;auto r=a.build(c.w);build=us(start);before=a.nodes(r.p);
        if(optimize){auto t=Clock::now();a.reorder();order=us(t);}
        nodes=a.nodes(r.p);mem=a.memory();
        require(a.count(r.p)==c.count(),"CUDD benchmark count");
        for(size_t i=0;i<q.size();++i)require(a.query(r.p,q[i])==bool(expected[i]),"CUDD benchmark");
        auto t=Clock::now();for(U x:q)hits+=a.query(r.p,x);query=us(t);
    }else throw std::runtime_error("unknown engine");
    require(hits==std::count(expected.begin(),expected.end(),1),"timed query result");
    rusage usage{};getrusage(RUSAGE_SELF,&usage);
    std::cout<<"ROW,"<<c.name<<","<<engine<<","<<optimize<<",exact,"<<build<<","<<order<<","<<query
             <<","<<before<<","<<nodes<<","<<mem<<","<<usage.ru_maxrss<<","<<hits<<"\n";
}
#ifndef ASC_CUDD_LIBRARY_ONLY
int main(int argc,char** argv){
    try{
        if(argc==2&&std::string(argv[1])=="qualify"){qualify();return 0;}
        if(argc!=4)return 2;
        bench(unsigned(std::stoul(argv[1])),argv[2],std::string(argv[3])=="1");return 0;
    }catch(const Exhausted&){std::cout<<"RESOURCE\n";return 3;}
    catch(const std::bad_alloc&){std::cout<<"RESOURCE\n";return 3;}
    catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}

#endif

U rss(){rusage u{};getrusage(RUSAGE_SELF,&u);return U(u.ru_maxrss);}
void check_asc(asc::DecisionIndex& a,const Case& c,const std::vector<U>& q){
    U n=0;bool full=false;
    require(a.cardinality(n,full)&&(full?Wide(1)<<64:Wide(n))==c.count(),"warm ASC count");
    for(U t:q)require(a.query(t)==(c.query(t)?asc::Answer::yes:asc::Answer::no),"warm ASC membership");
}
void check_cudd(CuddSet& c,Node n,const Case& v,const std::vector<U>& q){
    require(c.count(n)==v.count(),"warm CUDD count");
    for(U t:q)require(c.query(n,t)==v.query(t),"warm CUDD membership");
}
void warm(unsigned id,const std::string& engine){
    Case c=make_case(id);auto q=probes(c);
    // Construct manager/index before any measured build. Exclude prior verification
    // from the construction RSS reading; verify after the second construction.
    double first=0,second=0;U before=0,after_first=0,after_second=0,n1=0,n2=0;
    if(engine=="asc"){
        asc::DecisionIndex a(cap,{4096,1ULL<<22});before=rss();
        auto start=Clock::now();if(!a.build(c.w,fuel))throw Exhausted{};
        first=us(start);after_first=rss();n1=a.nodes();
        a.clear();
        start=Clock::now();if(!a.build(c.w,fuel))throw Exhausted{};
        second=us(start);after_second=rss();n2=a.nodes();
        check_asc(a,c,q);
    }else if(engine=="cudd"){
        CuddSet a;before=rss();
        {auto start=Clock::now();auto r=a.build(c.w);
         first=us(start);after_first=rss();n1=a.nodes(r.p);}
        // Root released, manager retains its unique and computed tables.
        auto start=Clock::now();auto r=a.build(c.w);
        second=us(start);after_second=rss();n2=a.nodes(r.p);
        check_cudd(a,r.p,c,q);
    }else throw std::runtime_error("engine");
    require(n1==n2,"noncanonical repeated build");
    std::cout<<"WARM,"<<c.name<<","<<engine<<",exact,"<<first<<","<<second<<","<<n1<<","<<before
             <<","<<after_first<<","<<after_second<<"\n";
}
std::pair<std::vector<U>,std::vector<U>> operands(unsigned id){
    std::mt19937_64 rng(0xa6e6b21ULL+id);std::vector<U> a,b;
    if(id==0){for(unsigned j=0;j<10;++j){a.push_back(rng()%80);b.push_back(rng()%80);}}
    else if(id==1){a.assign(64,7);b.assign(64,7);}
    else if(id==2){for(unsigned j=0;j<8;++j){a.push_back((U(1)<<j)+(U(1)<<(8+j)));b.push_back(U(1)<<(2*j));}}
    else if(id==3){for(unsigned j=0;j<6;++j){a.push_back(rng()&((U(1)<<60)-1));b.push_back(rng()&((U(1)<<60)-1));}}
    else if(id==4){a={max,max-1,2,3};b={max-3,1,7,9};}
    else if(id==5){for(unsigned j=0;j<10;++j){a.push_back(U(1)<<j);b.push_back(U(1)<<(2*j));}b.push_back((U(1)<<19)+1);}
    else throw std::runtime_error("algebra workload");
    return {a,b};
}
std::vector<U> expected_algebra(const std::vector<U>& a,const std::vector<U>& b,asc::SetOp op){
    std::vector<U> result;
    if(op==asc::SetOp::unite)std::set_union(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(result));
    else if(op==asc::SetOp::intersect)std::set_intersection(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(result));
    else if(op==asc::SetOp::difference)std::set_difference(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(result));
    else {
        for(U x:a)for(U y:b)if(x<=max-y)result.push_back(x+y);
        std::sort(result.begin(),result.end());result.erase(std::unique(result.begin(),result.end()),result.end());
    }
    return result;
}
void algebra_bench(unsigned id,const std::string& engine,unsigned op_id){
    static constexpr const char* names[]={"uniform","repeated","correlated","random60","overflow","powers_bridge"};
    static constexpr const char* operations[]={"union","intersection","difference","minkowski"};
    require(op_id<4&&id<6,"bad algebra case");
    auto [a,b]=operands(id);
    auto op=static_cast<asc::SetOp>(op_id);
    auto r=expected_algebra(sums(a),sums(b),op);
    std::mt19937_64 rng(0x6411b2ULL);
    std::vector<U> q;
    for(unsigned i=0;i<8192;++i){
        U t=rng();
        if(!r.empty()&&i%2)t=r[rng()%r.size()];
        q.push_back(t);
    }
    double elapsed=0;U n=0,rss_before=0,rss_after=0;
    if(engine=="asc"){
        asc::DecisionIndex x(cap,{4096,1ULL<<22}),y(cap,{4096,1ULL<<22}),z(cap,{4096,1ULL<<22});
        if(!x.build(a,fuel)||!y.build(b,fuel))throw Exhausted{};
        rss_before=rss();
        auto start=Clock::now();if(!z.compose(x,y,op,fuel))throw Exhausted{};
        elapsed=us(start);rss_after=rss();n=z.nodes();
        U count=0;bool full=false;
        require(z.cardinality(count,full)&&!full&&count==r.size(),"algebra ASC count");
        for(U t:r)require(z.query(t)==asc::Answer::yes,"algebra ASC positive");
        for(U t:q)require(z.query(t)==(contains(r,t)?asc::Answer::yes:asc::Answer::no),"algebra ASC probe");
    }else if(engine=="cudd"){
        CuddSet c;auto x=c.build(a),y=c.build(b);rss_before=rss();
        auto start=Clock::now();auto z=c.compose(x.p,y.p,op);
        elapsed=us(start);rss_after=rss();n=c.nodes(z.p);
        require(c.count(z.p)==r.size(),"algebra CUDD count");
        for(U t:r)require(c.query(z.p,t),"algebra CUDD positive");
        for(U t:q)require(c.query(z.p,t)==contains(r,t),"algebra CUDD probe");
    }else throw std::runtime_error("engine");
    std::cout<<"ALG,"<<names[id]<<","<<engine<<","<<operations[op_id]<<",exact,"<<elapsed<<","<<n
             <<","<<rss_before<<","<<rss_after<<","<<r.size()<<"\n";
}

/* Phase II: public API operations only; no traversal while CUDD can reorder. */
class Native {
    DdManager* d;
public:
    explicit Native(int vars):d(Cudd_Init(vars,0,CUDD_UNIQUE_SLOTS,CUDD_CACHE_SLOTS,cap)){
        if(!d)throw Exhausted{};
        Cudd_SetMaxMemory(d,cap); Cudd_SetMaxLive(d,static_cast<unsigned>(nodecap));
        Cudd_AutodynDisable(d);
    }
    Native(const Native&)=delete;
    ~Native(){Cudd_Quit(d);}
    Node one(){return Cudd_ReadOne(d);}
    Node zero(){return Cudd_ReadLogicZero(d);}
    Node var(int i){return Cudd_bddIthVar(d,i);}
    Ref And(Node a,Node b){return Ref(d,Cudd_bddAnd(d,a,b));}
    Ref Or(Node a,Node b){return Ref(d,Cudd_bddOr(d,a,b));}
    Ref Xor(Node a,Node b){return Ref(d,Cudd_bddXor(d,a,b));}
    void sift(){if(!Cudd_ReduceHeap(d,CUDD_REORDER_SIFT,0))throw Exhausted{};}
    void automatic(bool window){
        Cudd_SetNextReordering(d,256);
        Cudd_AutodynEnable(d,window?CUDD_REORDER_WINDOW3:CUDD_REORDER_SIFT);
    }
    void shuffle(std::vector<int> order){
        if(!Cudd_ShuffleHeap(d,order.data()))throw Exhausted{};
        for(int i=0;i<int(order.size());++i)
            require(Cudd_ReadInvPerm(d,i)==order[i],"permutation direction");
    }
    Ref shift(Node root,U w,int offset){
        // preimage of z-w. Borrow after bit 63 excludes underflow.
        int n=Cudd_ReadSize(d);
        std::vector<Node> map(n);
        for(int i=0;i<n;++i)map[i]=var(i);
        std::vector<Ref> bits;bits.reserve(64);
        Ref borrow(d,zero());
        for(int i=0;i<64;++i){
            Node z=var(offset+i);
            auto t=Xor(z,borrow.p);
            if((w>>i)&1)t=Ref(d,Cudd_Not(t.p));
            bits.push_back(std::move(t));map[offset+i]=bits.back().p;
            borrow=((w>>i)&1)?Or(Cudd_Not(z),borrow.p):And(Cudd_Not(z),borrow.p);
        }
        Ref p(d,Cudd_bddVectorCompose(d,root,map.data()));
        return And(p.p,Cudd_Not(borrow.p));
    }
    Ref build(std::vector<U> w,int offset=0){
        Ref root(d,one());
        for(int i=63;i>=0;--i)root=And(root.p,Cudd_Not(var(offset+i)));
        std::sort(w.begin(),w.end());
        for(size_t i=0;i<w.size();){
            size_t j=i+1;while(j<w.size()&&w[j]==w[i])++j;
            size_t left=j-i,k=1;
            while(left){
                size_t take=std::min(k,left);
                if(w[i]&&take<=max/w[i]){
                    auto p=shift(root.p,w[i]*U(take),offset);root=Or(root.p,p.p);
                }
                left-=take;k*=2;
            }
            i=j;
        }
        return root;
    }
    Ref relation(Node a,Node b,bool fused){
        // Output Z indices 0..63; operand variables X and Y at 64..191.
        Ref rel(d,one()),carry(d,zero());
        for(int i=0;i<64;++i){
            Node x=var(64+i),y=var(128+i),z=var(i);
            auto xy=Xor(x,y); auto s=Xor(xy.p,carry.p);
            auto eq=Xor(s.p,z);
            rel=And(rel.p,Cudd_Not(eq.p));
            auto g=And(x,y),p=And(xy.p,carry.p);
            carry=Or(g.p,p.p);
        }
        rel=And(rel.p,Cudd_Not(carry.p));
        Ref cube(d,one());
        for(int i=64;i<192;++i)cube=And(cube.p,var(i));
        auto ab=And(a,b);
        if(fused)return Ref(d,Cudd_bddAndAbstract(d,ab.p,rel.p,cube.p));
        auto tmp=And(ab.p,rel.p);
        return Ref(d,Cudd_bddExistAbstract(d,tmp.p,cube.p));
    }
    bool query(Node n,U x){
        while(!Cudd_IsConstant(Cudd_Regular(n))){
            Node p=Cudd_Regular(n);unsigned i=Cudd_NodeReadIndex(p);
            require(i<64,"unexpected non-output support");
            Node child=(x>>i)&1?Cudd_T(p):Cudd_E(p);
            n=Cudd_IsComplement(n)?Cudd_Not(child):child;
        }
        return n==one();
    }
    Wide count(Node n){
        std::array<unsigned,64> ranks{};
        unsigned rank=0;
        for(int l=0;l<Cudd_ReadSize(d);++l){
            int i=Cudd_ReadInvPerm(d,l);if(i<64)ranks[i]=rank++;
        }
        require(rank==64,"output width");
        std::unordered_map<Node,Wide> memo;
        auto visit=[&](auto&& self,Node p,unsigned level)->Wide{
            if(p==zero())return 0;
            if(p==one())return Wide(1)<<(64-level);
            Node r=Cudd_Regular(p);unsigned i=Cudd_NodeReadIndex(r);
            require(i<64,"unquantified support");
            unsigned l=ranks[i];require(l>=level,"count ordering");
            if(auto it=memo.find(p);it!=memo.end())return it->second<<(l-level);
            Node lo=Cudd_E(r),hi=Cudd_T(r);
            if(Cudd_IsComplement(p)){lo=Cudd_Not(lo);hi=Cudd_Not(hi);}
            Wide c=self(self,lo,l+1)+self(self,hi,l+1);memo.emplace(p,c);
            return c<<(l-level);
        };
        return visit(visit,n,0);
    }
    U nodes(Node p){return Cudd_DagSize(p)-1;}
    U peak(){return Cudd_ReadPeakLiveNodeCount(d);}
    U peak_alloc(){return Cudd_ReadPeakNodeCount(d);}
    U keys(){return Cudd_ReadKeys(d);}
    U mem(){return Cudd_ReadMemoryInUse(d);}
    U reorders(){return Cudd_ReadReorderings(d);}
    U reorder_ms(){return Cudd_ReadReorderingTime(d);}
};
std::string decimal(Wide n){std::string s;do{s+=char('0'+n%10);n/=10;}while(n);std::reverse(s.begin(),s.end());return s;}
Case phase_case(unsigned id,unsigned seed){
    if(id<14)return make_case(id);
    Case c;std::mt19937_64 rng(0x9d37b1ULL+1009ULL*seed+id);
    c.name="extra_"+std::to_string(id)+"_"+std::to_string(seed);
    if(id<22){
        unsigned n=8+2*((id-14)%4);
        for(unsigned j=0;j<n;++j)c.w.push_back(id<18?rng()&((U(1)<<60)-1):rng());
    }else if(id==22){for(unsigned j=0;j<20;++j)c.w.push_back((U(1)<<j)+1);}
    else if(id==23){for(unsigned j=0;j<128;++j)c.w.push_back(1024+rng()%3);}
    else if(id==24){for(unsigned j=0;j<16;++j)c.w.push_back((U(1)<<(2*j))+3);}
    else if(id==25){c.w={max,1,max-1,2,0,17};}
    else throw std::runtime_error("case id");
    c.oracle=sums(c.w);return c;
}
void checked(asc::DecisionIndex& x,const Case& c,const std::vector<U>& q){
    check_asc(x,c,q);
    for(U t:c.oracle)require(x.query(t)==asc::Answer::yes,"enumerated positive ASC");
}
void checked(Native& x,Node p,const Case& c,const std::vector<U>& q){
    require(x.count(p)==c.count(),"native cardinality");
    for(U t:q)require(x.query(p,t)==c.query(t),"native probe");
    for(U t:c.oracle)require(x.query(p,t),"enumerated positive native");
}
void build2(unsigned id,unsigned seed,std::string policy){
    auto c=phase_case(id,seed);auto q=probes(c);
    double setup=0,build=0,post=0,query=0;U nodes=0,peak=0,mem=0,orders=0,order_ms=0,hits=0;
    auto t=Clock::now();
    if(policy=="asc"){
        asc::DecisionIndex x(cap,{4096,1ULL<<22});setup=us(t);
        t=Clock::now();if(!x.build(c.w,fuel))throw Exhausted{};build=us(t);
        nodes=x.nodes();mem=x.live_heap();
        t=Clock::now();for(U v:q)hits+=x.query(v)==asc::Answer::yes;query=us(t);
        checked(x,c,q);
    }else if(policy=="carry"){
        CuddSet x;setup=us(t);t=Clock::now();auto p=x.build(c.w);build=us(t);
        nodes=x.nodes(p.p);mem=x.memory();
        t=Clock::now();for(U v:q)hits+=x.query(p.p,v);query=us(t);
        check_cudd(x,p.p,c,q);
        for(U v:c.oracle)require(x.query(p.p,v),"carry positive");
    }else if(policy=="adaptive"){
        asc::AdaptiveSet x(cap,{4096,1ULL<<22});setup=us(t);
        asc::AdaptiveSet::Policy p;p.fuel=fuel;
        t=Clock::now();if(!x.build(c.w,p))throw Exhausted{};build=us(t);
        mem=x.live_heap();
        t=Clock::now();for(U v:q)hits+=x.query(v)==asc::Answer::yes;query=us(t);
        U n=0;bool full=false;require(x.cardinality(n,full)&&(full?Wide(1)<<64:Wide(n))==c.count(),"adaptive count");
        for(U v:q)require(x.query(v)==(c.query(v)?asc::Answer::yes:asc::Answer::no),"adaptive probe");
        for(U v:c.oracle)require(x.query(v)==asc::Answer::yes,"adaptive positive");
    }else{
        Native x(64);
        if(policy=="interleave"){
            require(c.kind==3,"interleave case");
            std::vector<int> o;for(unsigned i=0;i<c.n;++i){o.push_back(i);o.push_back(c.n+i);}
            for(unsigned i=2*c.n;i<64;++i)o.push_back(i);
            x.shuffle(o);
        }
        if(policy=="auto_sift"||policy=="auto_window")x.automatic(policy=="auto_window");
        setup=us(t);t=Clock::now();auto p=x.build(c.w);build=us(t);
        if(policy=="post"){t=Clock::now();x.sift();post=us(t);}
        nodes=x.nodes(p.p);peak=x.peak();mem=x.mem();orders=x.reorders();order_ms=x.reorder_ms();
        t=Clock::now();for(U v:q)hits+=x.query(p.p,v);query=us(t);
        checked(x,p.p,c,q);
    }
    U expected=0;for(U v:q)expected+=c.query(v);
    require(hits==expected,"timed hits");
    std::cout<<"DATA,"<<setup<<","<<build<<","<<post<<","<<query<<","<<nodes<<","<<peak<<","<<mem<<","<<orders<<","<<order_ms<<","<<rss()<<","<<decimal(c.count())<<"\n";
}
void algebra2(unsigned id,unsigned opid,std::string policy){
    auto [a,b]=operands(id);auto op=static_cast<asc::SetOp>(opid);
    auto expected=expected_algebra(sums(a),sums(b),op);
    double first=0,repeat=0,setup=0;U nodes=0,mem=0;
    auto t=Clock::now();
    if(policy=="asc"){
        asc::DecisionIndex x(cap),y(cap),z(cap);
        if(!x.build(a,fuel)||!y.build(b,fuel))throw Exhausted{};
        setup=us(t);t=Clock::now();if(!z.compose(x,y,op,fuel))throw Exhausted{};first=us(t);
        t=Clock::now();if(!z.compose(x,y,op,fuel))throw Exhausted{};repeat=us(t);
        nodes=z.nodes();mem=x.live_heap()+y.live_heap()+z.live_heap();
        U n=0;bool full=false;require(z.cardinality(n,full)&&!full&&n==expected.size(),"ASC count");
        for(U v:expected)require(z.query(v)==asc::Answer::yes,"ASC positive");
    }else if(policy=="knowledge"||policy=="managed"){
        auto run=[&](auto& x){
            auto l=x.compile(a,fuel),r=x.compile(b,fuel);if(!x.contains(l)||!x.contains(r))throw Exhausted{};
            setup=us(t);t=Clock::now();auto z=x.compose(l,r,op,fuel);first=us(t);if(!x.contains(z))throw Exhausted{};
            t=Clock::now();auto zz=x.compose(l,r,op,fuel);repeat=us(t);if(!x.contains(zz))throw Exhausted{};
            require(x.equivalent(z,zz)==asc::Answer::yes,"repeat equivalent");
            nodes=x.nodes();mem=x.live_heap();
            asc::DecisionIndex out(cap);require(x.export_graph(z,out),"export");
            U n=0;bool full=false;require(out.cardinality(n,full)&&!full&&n==expected.size(),"pool count");
            for(U v:expected)require(x.query(z,v)==asc::Answer::yes&&x.query(zz,v)==asc::Answer::yes,"pool positive");
        };
        if(policy=="knowledge"){asc::KnowledgeStore x(cap);run(x);}
        else{asc::ManagedKnowledgeStore x(cap);run(x);}
    }else if(policy=="adaptive"){
        asc::AdaptiveSet x(cap),y(cap),z(cap);asc::AdaptiveSet::Policy p;p.fuel=fuel;
        if(!x.build(a,p)||!y.build(b,p))throw Exhausted{};
        setup=us(t);t=Clock::now();if(!z.compose(x,y,op,p))throw Exhausted{};first=us(t);
        t=Clock::now();if(!z.compose(x,y,op,p))throw Exhausted{};repeat=us(t);
        mem=x.live_heap()+y.live_heap()+z.live_heap();
        U n=0;bool full=false;require(z.cardinality(n,full)&&!full&&n==expected.size(),"adaptive algebra count");
        for(U v:expected)require(z.query(v)==asc::Answer::yes,"adaptive algebra positive");
    }else if(policy=="carry"){
        CuddSet x;auto l=x.build(a),r=x.build(b);setup=us(t);
        t=Clock::now();auto z=x.compose(l.p,r.p,op);first=us(t);
        t=Clock::now();auto zz=x.compose(l.p,r.p,op);repeat=us(t);
        require(z.p==zz.p,"canonical repeated operation");
        nodes=x.nodes(z.p);mem=x.memory();
        require(x.count(z.p)==expected.size(),"carry count");
        for(U v:expected)require(x.query(z.p,v),"carry positive");
    }else{
        require(op==asc::SetOp::minkowski,"relation op");
        Native x(192);
        if(policy!="grouped"){
            std::vector<int> o;for(int i=0;i<64;++i){o.push_back(64+i);o.push_back(128+i);o.push_back(i);}x.shuffle(o);
        }
        auto l=x.build(a,64),r=x.build(b,128);setup=us(t);
        t=Clock::now();auto z=x.relation(l.p,r.p,policy=="fused");first=us(t);
        t=Clock::now();auto zz=x.relation(l.p,r.p,policy=="fused");repeat=us(t);
        require(z.p==zz.p,"relation canonical repeat");
        nodes=x.nodes(z.p);mem=x.mem();
        require(x.count(z.p)==expected.size(),"relation count");
        for(U v:expected)require(x.query(z.p,v),"relation positive");
    }
    std::cout<<"ALG2,"<<setup<<","<<first<<","<<repeat<<","<<nodes<<","<<mem<<","<<rss()<<","<<expected.size()<<"\n";
}

#ifdef ASC_PROBE
U peak_slots(const asc::DecisionIndex& x){return x.probe_peak_slots();}
U peak_ordered(const asc::OrderedDecisionIndex& x){return x.probe_peak_slots();}
U native_keys(){return asc_probe_peak_keys;}
#else
U peak_slots(const asc::DecisionIndex&){return 0;}
U peak_ordered(const asc::OrderedDecisionIndex&){return 0;}
U native_keys(){return 0;}
#endif
std::vector<U> independent(const std::vector<U>& w){
    require(w.size()<=18,"bitmask width");
    std::vector<U> out;out.reserve(U(1)<<w.size());
    for(U mask=0;mask<(U(1)<<w.size());++mask){
        Wide sum=0;for(size_t i=0;i<w.size();++i)if((mask>>i)&1)sum+=w[i];
        if(sum<=max)out.push_back(U(sum));
    }
    std::sort(out.begin(),out.end());out.erase(std::unique(out.begin(),out.end()),out.end());return out;
}
std::vector<U> large_weights(unsigned n,unsigned seed){
    std::mt19937_64 rng(0x415343514C415247ULL+seed);std::vector<U> w;
    for(unsigned i=0;i<n;++i)w.push_back(rng()&((U(1)<<60)-1));
    return w;
}
void print_weights(const std::vector<U>& w){
    std::cout<<"WEIGHTS";for(U x:w)std::cout<<","<<x;std::cout<<"\n";
}
void hash_word(U& h,U x){h^=x;h*=1099511628211ULL;}
std::vector<U> holdout(const Case& c,U seed){
    std::mt19937_64 rng(seed);std::vector<U> q;
    for(unsigned i=0;i<8192;++i){
        U t=0;if(i%4==0)t=rng();
        else {for(U w:c.w)if((rng()&1)&&t<=max-w)t+=w;if(i%4==1&&t<max)++t;}
        q.push_back(t);
    }return q;
}
void order_test(unsigned id,unsigned seed,const std::string& p){
    auto c=phase_case(id,0);auto q=holdout(c,0x514f524445520000ULL+seed);
    auto profile=holdout(c,0x50524f46494c4500ULL+seed);profile.resize(4096);
    U hash=1469598103934665603ULL,n=0,before=0,ap=0,op=0,ck=0,pl=0,pa=0,mem=0,heap=0,tries=0,accepted=0,reorders=0;
    double setup=0,build=0,post=0,query=0;auto t=Clock::now();
    if(p=="asc"||p=="ordered"){
        asc::DecisionIndex x(cap,{4096,nodecap});setup=us(t);t=Clock::now();
        if(!x.build(c.w,fuel))throw Exhausted{};build=us(t);before=x.nodes();ap=peak_slots(x);heap=x.peak_heap();mem=x.live_heap();
        checked(x,c,q);
        // fingerprint canonical source graph independently of instrumentation.
        std::vector<std::byte> bytes(x.snapshot_size());require(x.write(bytes),"snapshot");
        for(auto v:bytes)hash_word(hash,std::to_integer<unsigned>(v));
        if(p=="ordered"){
            asc::OrderedDecisionIndex y(cap,nodecap);t=Clock::now();
            if(!y.build(x,profile,64))throw Exhausted{};post=us(t);
            n=y.nodes();op=peak_ordered(y);tries=y.trials();accepted=y.accepted();heap=std::max(heap,x.live_heap()+y.peak_heap());mem+=y.live_heap();
#ifdef ASC_PROBE
            require(y.probe_cardinality()==c.count(),"ordered exact cardinality");
#endif
            for(auto v:y.order())hash_word(hash,v);
            U hits=0;t=Clock::now();for(U v:q)hits+=y.query(v)==asc::Answer::yes;query=us(t);
            U ex=0;for(U v:q){bool yes=c.query(v);ex+=yes;require(y.query(v)==(yes?asc::Answer::yes:asc::Answer::no),"ordered probe");hash_word(hash,yes);}
            require(hits==ex,"ordered hits");
            for(U v:c.oracle)require(y.query(v)==asc::Answer::yes,"ordered positive");
        }else{
            n=before;U hits=0;t=Clock::now();for(U v:q)hits+=x.query(v)==asc::Answer::yes;query=us(t);
            U ex=0;for(U v:q){ex+=c.query(v);hash_word(hash,c.query(v));}require(hits==ex,"ASC hits");
        }
    }else if(p=="carry"){
        CuddSet x;setup=us(t);t=Clock::now();auto z=x.build(c.w);build=us(t);
        n=before=x.nodes(z.p);ck=native_keys();pl=x.peak_live();pa=x.peak_alloc();mem=x.memory();
#ifdef ASC_PROBE
        require(ck>=x.keys()&&ck>=n,"native key highwater");
#endif
        U hits=0;t=Clock::now();for(U v:q)hits+=x.query(z.p,v);query=us(t);
        check_cudd(x,z.p,c,q);U ex=0;for(U v:q){ex+=c.query(v);hash_word(hash,c.query(v));}require(hits==ex,"carry hits");
        for(U v:c.oracle)require(x.query(z.p,v),"carry positive");
    }else{
        Native x(64);
        if(p=="interleave"){
            require(c.kind==3,"interleave case");std::vector<int> o;
            for(unsigned i=0;i<c.n;++i){o.push_back(i);o.push_back(c.n+i);}
            for(unsigned i=2*c.n;i<64;++i)o.push_back(i);
            x.shuffle(o);
        }
        if(p=="auto_sift"||p=="auto_window")x.automatic(p=="auto_window");
        setup=us(t);t=Clock::now();auto z=x.build(c.w);build=us(t);before=x.nodes(z.p);
        if(p=="post"){t=Clock::now();x.sift();post=us(t);}
        n=x.nodes(z.p);pl=x.peak();pa=x.peak_alloc();mem=x.mem();reorders=x.reorders();
        U hits=0;t=Clock::now();for(U v:q)hits+=x.query(z.p,v);query=us(t);
        checked(x,z.p,c,q);U ex=0;for(U v:q){ex+=c.query(v);hash_word(hash,c.query(v));}require(hits==ex,"native hits");
    }
    std::cout<<"ORDER,"<<setup<<","<<build<<","<<post<<","<<query<<","<<before<<","<<n<<","<<ap<<","<<op<<","<<ck<<","<<pl<<","<<pa<<","<<heap<<","<<mem<<","<<tries<<","<<accepted<<","<<reorders<<","<<rss()<<","<<decimal(c.count())<<","<<hash<<"\n";
}
void valid_asc(asc::DecisionIndex& x,const std::vector<U>& ex,const std::vector<U>& q){
    U n=0;bool full=false;require(x.cardinality(n,full)&&!full&&n==ex.size(),"ASC exact count");
    for(U v:ex)require(x.query(v)==asc::Answer::yes,"ASC positive");
    for(U v:q)require(x.query(v)==(contains(ex,v)?asc::Answer::yes:asc::Answer::no),"ASC independent probe");
}
void valid_cudd(CuddSet& x,Node z,const std::vector<U>& ex,const std::vector<U>& q){
    require(x.count(z)==ex.size(),"CUDD exact count");
    for(U v:ex)require(x.query(z,v),"CUDD positive");
    for(U v:q)require(x.query(z,v)==contains(ex,v),"CUDD independent probe");
}
std::vector<U> oracle_probes(const std::vector<U>& ex,U seed,unsigned count){
    std::mt19937_64 rng(seed);std::vector<U> q;q.reserve(count);
    for(unsigned i=0;i<count;++i){
        U v=rng();if(i%3!=0&&!ex.empty()){v=ex[rng()%ex.size()];if(i%3==1&&v!=max)++v;}q.push_back(v);
    }return q;
}
void big_algebra(unsigned seed,unsigned opid,const std::string& p){
    cap=2ULL<<30;nodecap=1ULL<<25;fuel=1000000000;
    auto all=large_weights(18,seed);print_weights(all);
    std::vector<U>a=all,b=all;b.pop_back();
    auto op=opid==4?asc::SetOp::minkowski:static_cast<asc::SetOp>(opid);
    if(opid==3){a=b;b={all.back()};}
    if(opid==4)b={1};
    auto ea=independent(a),eb=independent(b);
    auto ex=expected_algebra(ea,eb,op);auto q=oracle_probes(ex,0x424947414c470000ULL+seed,8192);
    U na=0,nb=0,nz=0,ap=0,bp=0,zp=0,heap=0,ck=0,pl=0,pa=0,mem=0;double build=0,compose=0;
    auto t=Clock::now();
    if(p=="asc"){
        asc::DecisionIndex l(cap,{4096,nodecap}),r(cap,{4096,nodecap}),z(cap,{4096,nodecap});
        if(!l.build(a,fuel)||!r.build(b,fuel)){std::cout<<"REFUSAL,build,"<<U(l.limit_reason())<<","<<U(r.limit_reason())<<"\n";throw Exhausted{};}build=us(t);
        na=l.nodes();nb=r.nodes();ap=peak_slots(l);bp=peak_slots(r);
        t=Clock::now();if(!z.compose(l,r,op,fuel)){std::cout<<"REFUSAL,compose,"<<U(z.limit_reason())<<","<<peak_slots(z)<<","<<z.peak_heap()<<"\n";throw Exhausted{};}compose=us(t);
        nz=z.nodes();zp=peak_slots(z);heap=std::max({l.peak_heap(),l.live_heap()+r.peak_heap(),l.live_heap()+r.live_heap()+z.peak_heap()});mem=l.live_heap()+r.live_heap()+z.live_heap();
        valid_asc(z,ex,q);
        U n=0;bool f=false;require(l.cardinality(n,f)&&!f&&n==ea.size(),"left count");
        require(r.cardinality(n,f)&&!f&&n==eb.size(),"right count");
    }else{
        CuddSet x;auto l=x.build(a),r=x.build(b);build=us(t);na=x.nodes(l.p);nb=x.nodes(r.p);
        t=Clock::now();auto z=x.compose(l.p,r.p,op);compose=us(t);nz=x.nodes(z.p);ck=native_keys();pl=x.peak_live();pa=x.peak_alloc();mem=x.memory();
        valid_cudd(x,z.p,ex,q);require(x.count(l.p)==ea.size()&&x.count(r.p)==eb.size(),"CUDD input count");
    }
    std::cout<<"BIG,"<<build<<","<<compose<<","<<na<<","<<nb<<","<<nz<<","<<ap<<","<<bp<<","<<zp<<","<<ck<<","<<pl<<","<<pa<<","<<heap<<","<<mem<<","<<rss()<<","<<ex.size()<<","<<q.size()<<"\n";
}
void big_split(unsigned seed,const std::string& p){
    cap=2ULL<<30;nodecap=1ULL<<25;fuel=1000000000;
    auto a=large_weights(18,seed);print_weights(a);std::vector<U>b{1};
    auto ea=independent(a),eb=independent(b),ex=expected_algebra(ea,eb,asc::SetOp::minkowski);
    auto q=oracle_probes(ex,0x53504c4954000000ULL+seed,200000);
    std::vector<unsigned char> expected;for(U v:q)expected.push_back(contains(ex,v));
    U na=0,nb=0,hits=0,ap=0,bp=0,ck=0,resources=0;double build=0,query=0;
    std::vector<asc::Answer> ans(q.size());std::vector<U> left(q.size()),right(q.size());auto t=Clock::now();
    if(p=="asc"){
        asc::DecisionIndex l(cap,{4096,nodecap}),r(cap,{4096,nodecap});
        if(!l.build(a,fuel)||!r.build(b,fuel))throw Exhausted{};build=us(t);na=l.nodes();nb=r.nodes();ap=peak_slots(l);bp=peak_slots(r);
        t=Clock::now();for(size_t i=0;i<q.size();++i)ans[i]=asc::DecisionIndex::split_sum(l,r,q[i],left[i],right[i],1000000);query=us(t);
        for(size_t i=0;i<q.size();++i){
            if(ans[i]==asc::Answer::resource){++resources;continue;}
            require(ans[i]==(expected[i]?asc::Answer::yes:asc::Answer::no),"split ASC answer");
            if(ans[i]==asc::Answer::yes){require(left[i]<=max-right[i]&&left[i]+right[i]==q[i]&&contains(ea,left[i])&&contains(eb,right[i]),"ASC witness");++hits;}
        }
        valid_asc(l,ea,{});valid_asc(r,eb,{});
    }else{
        CuddSet x;auto l=x.build(a),r=x.build(b);build=us(t);na=x.nodes(l.p);nb=x.nodes(r.p);ck=native_keys();
        t=Clock::now();for(size_t i=0;i<q.size();++i){
            ans[i]=asc::Answer::no;
            for(U v:eb)if(v<=q[i]&&x.query(l.p,q[i]-v)){ans[i]=asc::Answer::yes;left[i]=q[i]-v;right[i]=v;break;}
        }query=us(t);
        for(size_t i=0;i<q.size();++i){
            require(ans[i]==(expected[i]?asc::Answer::yes:asc::Answer::no),"split CUDD answer");
            if(ans[i]==asc::Answer::yes){require(left[i]<=max-right[i]&&left[i]+right[i]==q[i]&&contains(ea,left[i])&&contains(eb,right[i]),"CUDD witness");++hits;}
        }
        valid_cudd(x,l.p,ea,{});valid_cudd(x,r.p,eb,{});
    }
    std::cout<<"SPLIT,"<<build<<","<<query<<","<<na<<","<<nb<<","<<ap<<","<<bp<<","<<ck<<","<<rss()<<","<<q.size()<<","<<hits<<","<<resources<<"\n";
    if(resources)throw Exhausted{};
}
void limits_test(unsigned n,unsigned seed,const std::string& p,U mib,U slots,U budgetfuel){
    cap=mib<<20;nodecap=slots;fuel=budgetfuel;auto w=large_weights(n,seed);print_weights(w);
    auto ex=independent(w);auto q=oracle_probes(ex,0x4c494d4954000000ULL+seed,8192);
    auto t=Clock::now();
    if(p=="asc"){
        asc::DecisionIndex x(cap,{4096,nodecap});bool ok=x.build(w,fuel);double build=us(t);
        auto reason=U(x.limit_reason());U peak=peak_slots(x),heap=x.peak_heap(),nodes=x.nodes();
        std::cout<<"LIMIT,"<<ok<<","<<reason<<","<<build<<","<<nodes<<","<<peak<<","<<heap<<","<<0<<","<<rss()<<"\n";
        if(!ok){require(!x.ready()&&reason!=0,"ASC refusal contract");throw Exhausted{};}
        require(reason==0&&heap<=cap,"ASC success cap/reason");valid_asc(x,ex,q);
    }else{
        CuddSet x;Ref z;
        try{z=x.build(w);}
        catch(const Exhausted&){
            std::cout<<"LIMIT,0,"<<x.error()<<","<<us(t)<<",0,"<<native_keys()<<","<<x.memory()<<","<<x.fuel_left()<<","<<rss()<<"\n";throw;
        }
        std::cout<<"LIMIT,1,"<<x.error()<<","<<us(t)<<","<<x.nodes(z.p)<<","<<native_keys()<<","<<x.memory()<<","<<x.fuel_left()<<","<<rss()<<"\n";
        valid_cudd(x,z.p,ex,q);
    }
}
void boundary(){
    using R=asc::LimitReason;using A=asc::Answer;std::vector<U>w{1,2,4,8},extra{16};U checks=0;
    auto test=[&](bool v,const char* why){require(v,why);++checks;};
    asc::DecisionIndex m(1),n(cap,{4096,64}),i(cap,{1,1024}),f(cap);
    test(!m.build(w,fuel)&&m.limit_reason()==R::memory,"memory reason");
    test(!n.build(w,fuel)&&n.limit_reason()==R::node_limit,"node reason");
    test(!i.build(w,fuel)&&i.limit_reason()==R::item_limit,"item reason");
    test(!f.build(w,0)&&f.limit_reason()==R::fuel,"fuel reason");
    test(f.build(w,fuel)&&f.limit_reason()==R::none,"success clears reason");
    test(asc::SymbolicLimits{4096,1ULL<<40}.node_limit_clamped(),"clamp visibility");
    test(!f.append(extra,0)&&f.ready()&&f.limit_reason()==R::fuel,"append failure");
    for(U v=0;v<32;++v)test(f.query(v)==(v<16?A::yes:A::no),"append rollback");
    test(f.append(extra,fuel)&&f.limit_reason()==R::none,"append success clears");
    for(U v=0;v<64;++v)test(f.query(v)==(v<32?A::yes:A::no),"append success oracle");
    asc::DecisionIndex g(cap),z(cap);test(g.build(w,fuel)&&z.build(w,fuel),"operands");
    test(!z.compose(f,g,asc::SetOp::minkowski,0)&&!z.ready()&&z.limit_reason()==R::fuel,"compose refusal contract");
    U l=1,r=1;R reason=R::none;
    test(asc::DecisionIndex::split_sum(f,g,10,l,r,0,&reason)==A::resource&&reason==R::fuel&&l==0&&r==0,"split fuel");
    test(f.query(31)==A::yes&&g.query(15)==A::yes,"split no mutation");
    test(asc::DecisionIndex::split_sum(f,g,10,l,r,fuel,&reason)==A::yes&&reason==R::none&&l+r==10,"split reason clears");
    std::cout<<"BOUNDARY,"<<checks<<"\n";
}
int main(int argc,char** argv){
    try{
        std::cout<<std::setprecision(12);
        if(argc==2&&std::string(argv[1])=="boundary"){boundary();return 0;}
        if(argc<5)return 2;
        std::string mode=argv[1],p=argv[4];unsigned id=std::stoul(argv[2]),arg=std::stoul(argv[3]);
        if(mode=="order")order_test(id,arg,p);
        else if(mode=="big")big_algebra(id,arg,p);
        else if(mode=="split")big_split(id,p);
        else if(mode=="limits"&&argc==8)limits_test(id,arg,p,std::stoull(argv[5]),std::stoull(argv[6]),std::stoull(argv[7]));
        else return 2;
        return 0;
    }catch(const Exhausted&){std::cout<<"RESOURCE\n";return 3;}
    catch(const std::bad_alloc&){std::cout<<"RESOURCE bad_alloc\n";return 3;}
    catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
