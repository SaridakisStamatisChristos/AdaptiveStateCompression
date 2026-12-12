// Native CUDD 3.0.0 subset-sum adapter, frozen research workload.
#include "../../asc-symbolic.hpp"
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
constexpr U cap=256ULL<<20, fuel=100000000;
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
            Cudd_SetMaxLive(p,1U<<22);}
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
