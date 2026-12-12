#define ASC_CUDD_LIBRARY_ONLY
// Native CUDD 3.0.0 subset-sum adapter, frozen research workload.
#include "../../../asc.hpp"
#include <cudd.h>
#include <algorithm>
#include <map>
#include <set>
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
    Ref append_one(Node a,U w){
        remaining=fuel;
        Memo memo;
        Node p=shift(a,w,0,0,memo);
        return Ref(d,Cudd_bddOr(d,a,p));
    }
    Ref transfer_from(CuddSet& source,Node p){return Ref(d,Cudd_bddTransfer(source.d,d,p));}
    U peak_nodes()const{return Cudd_ReadPeakLiveNodeCount(d);}
    U gc_ms()const{return Cudd_ReadGarbageCollectionTime(d);}
    U gc_count()const{return Cudd_ReadGarbageCollections(d);}
    U dead_count()const{return Cudd_ReadDead(d);}
    U manager_nodes()const{return Cudd_ReadNodeCount(d);}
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
        Cudd_SetMaxMemory(d,cap); Cudd_SetMaxLive(d,1U<<22);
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
    std::pair<Ref,Ref> relation_plan(){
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
        return {std::move(rel),std::move(cube)};
    }
    Ref apply_relation(Node a,Node b,Node rel,Node cube,bool fused){
        auto ab=And(a,b);
        if(fused)return Ref(d,Cudd_bddAndAbstract(d,ab.p,rel,cube));
        auto tmp=And(ab.p,rel);
        return Ref(d,Cudd_bddExistAbstract(d,tmp.p,cube));
    }
    Ref relation(Node a,Node b,bool fused){
        auto [rel,cube]=relation_plan();
        return apply_relation(a,b,rel.p,cube.p,fused);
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

std::vector<U> independent(const std::vector<U>& w){
    require(w.size()<=18,"oracle max width");
    std::vector<U> out;
    for(U mask=0;mask<(U(1)<<w.size());++mask){
        Wide sum=0;for(size_t i=0;i<w.size();++i)if((mask>>i)&1)sum+=w[i];
        if(sum<=max)out.push_back(U(sum));
    }
    std::sort(out.begin(),out.end());out.erase(std::unique(out.begin(),out.end()),out.end());return out;
}
std::vector<U> sparse(const std::vector<U>& w){
    std::set<U> a{0};
    for(U x:w){
        std::vector<U> next;
        for(U t:a)if(t<=max-x)next.push_back(t+x);
        a.insert(next.begin(),next.end());
    }
    return {a.begin(),a.end()};
}
void valid_asc(asc::DecisionIndex& x,const std::vector<U>& ex){
    U n=0;bool full=false;require(x.cardinality(n,full)&&!full&&n==ex.size(),"ASC cardinality");
    for(U v:ex)require(x.query(v)==asc::Answer::yes,"ASC membership");
}
template<class S,class H> void valid_store(S& x,H h,const std::vector<U>& ex){
    require(x.contains(h),"store handle");
    asc::DecisionIndex out(cap);require(x.export_graph(h,out),"store export");
    valid_asc(out,ex);
    for(U v:ex)require(x.query(h,v)==asc::Answer::yes,"store membership");
}
template<class S> void valid_set(S& x,const std::vector<U>& ex){
    U n=0;bool full=false;require(x.cardinality(n,full)&&!full&&n==ex.size(),"adaptive cardinality");
    for(U v:ex)require(x.query(v)==asc::Answer::yes,"adaptive membership");
}
template<class S> void valid_cudd(S& x,Node p,const std::vector<U>& ex){
    require(x.count(p)==ex.size(),"CUDD cardinality");
    for(U v:ex)require(x.query(p,v),"CUDD membership");
}
void relation_reuse(unsigned id,const std::string& p){
    auto [a,b]=operands(id);auto c=b;c.push_back(3);
    auto ex=expected_algebra(sums(a),sums(b),asc::SetOp::minkowski);
    auto ey=expected_algebra(sums(a),sums(c),asc::SetOp::minkowski);
    double setup=0,plan=0,operands_us=0,first=0,repeat=0,changed=0;U mem=0,nodes=0;
    auto t=Clock::now();
    if(p=="carry"){
        CuddSet x;setup=us(t);t=Clock::now();auto l=x.build(a),r=x.build(b),s=x.build(c);operands_us=us(t);
        t=Clock::now();auto z=x.compose(l.p,r.p,asc::SetOp::minkowski);first=us(t);
        t=Clock::now();auto zz=x.compose(l.p,r.p,asc::SetOp::minkowski);repeat=us(t);
        t=Clock::now();auto y=x.compose(l.p,s.p,asc::SetOp::minkowski);changed=us(t);
        require(z.p==zz.p,"carry canonical");valid_cudd(x,z.p,ex);valid_cudd(x,y.p,ey);mem=x.memory();nodes=x.nodes(z.p);
    }else if(p=="asc"){
        asc::DecisionIndex l(cap),r(cap),s(cap),z(cap),zz(cap),y(cap);setup=us(t);t=Clock::now();
        if(!l.build(a,fuel)||!r.build(b,fuel)||!s.build(c,fuel))throw Exhausted{};operands_us=us(t);
        t=Clock::now();if(!z.compose(l,r,asc::SetOp::minkowski,fuel))throw Exhausted{};first=us(t);
        t=Clock::now();if(!zz.compose(l,r,asc::SetOp::minkowski,fuel))throw Exhausted{};repeat=us(t);
        t=Clock::now();if(!y.compose(l,s,asc::SetOp::minkowski,fuel))throw Exhausted{};changed=us(t);
        valid_asc(z,ex);valid_asc(zz,ex);valid_asc(y,ey);nodes=z.nodes();mem=l.live_heap()+r.live_heap()+s.live_heap()+z.live_heap()+zz.live_heap()+y.live_heap();
    }else{
        Native x(192);std::vector<int> order;for(int i=0;i<64;++i){order.push_back(64+i);order.push_back(128+i);order.push_back(i);}
        x.shuffle(order);setup=us(t);t=Clock::now();auto [rel,cube]=x.relation_plan();plan=us(t);
        t=Clock::now();auto l=x.build(a,64),r=x.build(b,128),s=x.build(c,128);operands_us=us(t);
        bool fused=p=="fused_prebuilt";
        t=Clock::now();auto z=x.apply_relation(l.p,r.p,rel.p,cube.p,fused);first=us(t);
        t=Clock::now();auto zz=x.apply_relation(l.p,r.p,rel.p,cube.p,fused);repeat=us(t);
        t=Clock::now();auto y=x.apply_relation(l.p,s.p,rel.p,cube.p,fused);changed=us(t);
        require(z.p==zz.p,"relation canonical");valid_cudd(x,z.p,ex);valid_cudd(x,y.p,ey);nodes=x.nodes(z.p);mem=x.mem();
    }
    std::cout<<"REL,"<<setup<<","<<plan<<","<<operands_us<<","<<first<<","<<repeat<<","<<changed<<","<<nodes<<","<<mem<<","<<rss()<<","<<ex.size()<<","<<ey.size()<<"\n";
}
void lifecycle(unsigned seed,const std::string& p){
    std::mt19937_64 rng(0x4153434c494645ULL+seed);
    std::vector<U>a;for(unsigned i=0;i<16;++i)a.push_back(1+rng()%63);
    U w=101+seed;auto b=a;b.push_back(w);auto ar=a;std::reverse(ar.begin(),ar.end());
    auto ex=independent(a),ey=independent(b);
    double setup=0,miss=0,hit=0,related=0,freshsetup=0,fresh=0,release=0,collect=0;U before=0,after=0,bytes=0,cachehits=0,extension=0,gcs=0,dead=0;
    auto t=Clock::now();
    if(p=="carry_rebuild"||p=="carry_append"){
        CuddSet x;setup=us(t);
        std::map<std::vector<U>,Ref> cache;
        auto get=[&](std::vector<U> k)->Node{
            std::sort(k.begin(),k.end());auto it=cache.find(k);
            if(it!=cache.end()){++cachehits;return it->second.p;}
            auto z=x.build(k);return cache.emplace(std::move(k),std::move(z)).first->second.p;
        };
        t=Clock::now();Node l=get(a);miss=us(t);
        t=Clock::now();Node dup=get(ar);hit=us(t);require(l==dup,"cache duplicate");
        t=Clock::now();Ref y;
        Node r=nullptr;
        if(p=="carry_append"){y=x.append_one(l,w);r=y.p;++extension;}else r=get(b);
        related=us(t);
        valid_cudd(x,l,ex);valid_cudd(x,r,ey);
        t=Clock::now();{CuddSet other;freshsetup=us(t);t=Clock::now();auto z=other.build(b);fresh=us(t);valid_cudd(other,z.p,ey);}
        before=x.manager_nodes();bytes=x.memory();t=Clock::now();y=Ref{};cache.clear();release=us(t);
        after=x.manager_nodes();gcs=x.gc_count();dead=x.dead_count(); // no public forced GC in this comparison
    }else{
        auto run=[&]<class S>(S& x){
            setup=us(t);
            t=Clock::now();auto l=x.compile(a,fuel);miss=us(t);
            t=Clock::now();auto dup=x.compile(ar,fuel);hit=us(t);
            t=Clock::now();auto r=x.compile(b,fuel);related=us(t);
            if(!x.contains(l)||!x.contains(r)||!x.contains(dup))throw Exhausted{};
            require(x.equivalent(l,dup)==asc::Answer::yes,"dedup");
            valid_store(x,l,ex);valid_store(x,r,ey);
            t=Clock::now();{S other(cap);freshsetup=us(t);t=Clock::now();auto z=other.compile(b,fuel);fresh=us(t);if(!other.contains(z))throw Exhausted{};valid_store(other,z,ey);}
            before=x.nodes();bytes=x.live_heap();
            if constexpr(std::is_same_v<S,asc::ManagedKnowledgeStore>){
                auto m=x.cache_metrics();cachehits=m.weight_hits;extension=m.extension_hits;
                t=Clock::now();require(x.release(l)&&x.release(r)&&x.release(dup),"release");release=us(t);
                t=Clock::now();x.collect();collect=us(t);gcs=x.metrics().collections;
            }else{auto m=x.metrics();cachehits=m.weight_hits;extension=m.extension_hits;}
            after=x.nodes();
        };
        if(p=="knowledge"){asc::KnowledgeStore x(cap);run(x);}
        else if(p=="managed"){asc::ManagedKnowledgeStore x(cap);run(x);}
        else throw std::runtime_error("lifecycle policy");
    }
    std::cout<<"LIFE,"<<setup<<","<<miss<<","<<hit<<","<<related<<","<<freshsetup<<","<<fresh<<","<<release<<","<<collect<<","<<before<<","<<after<<","<<bytes<<","<<cachehits<<","<<extension<<","<<gcs<<","<<dead<<","<<rss()<<"\n";
}
void large_pool(const std::string& p){
    auto [a,b]=operands(3);auto ex=expected_algebra(sums(a),sums(b),asc::SetOp::minkowski);
    asc::KnowledgeStore::Config cfg;cfg.nodes=1ULL<<20;cfg.memo=1ULL<<18;cfg.symbolic={4096,1ULL<<22};
    auto t=Clock::now();double setup=0,build=0,first=0,repeat=0;U nodes=0,mem=0;
    if(p=="carry"){
        CuddSet x;setup=us(t);t=Clock::now();auto l=x.build(a),r=x.build(b);build=us(t);
        t=Clock::now();auto z=x.compose(l.p,r.p,asc::SetOp::minkowski);first=us(t);
        t=Clock::now();auto zz=x.compose(l.p,r.p,asc::SetOp::minkowski);repeat=us(t);
        require(z.p==zz.p,"repeat");valid_cudd(x,z.p,ex);nodes=x.nodes(z.p);mem=x.memory();
    }else{
        auto run=[&](auto& x){
            setup=us(t);t=Clock::now();auto l=x.compile(a,fuel),r=x.compile(b,fuel);build=us(t);
            if(!x.contains(l)||!x.contains(r))throw Exhausted{};
            t=Clock::now();auto z=x.compose(l,r,asc::SetOp::minkowski,fuel);first=us(t);if(!x.contains(z))throw Exhausted{};
            t=Clock::now();auto zz=x.compose(l,r,asc::SetOp::minkowski,fuel);repeat=us(t);if(!x.contains(zz))throw Exhausted{};
            require(x.equivalent(z,zz)==asc::Answer::yes,"repeat");valid_store(x,z,ex);nodes=x.nodes();mem=x.live_heap();
        };
        if(p=="knowledge_big"){asc::KnowledgeStore x(cap,cfg);run(x);}
        else if(p=="managed_big"){asc::ManagedKnowledgeStore x(cap,cfg);run(x);}
        else throw std::runtime_error("pool policy");
    }
    std::cout<<"POOL,"<<setup<<","<<build<<","<<first<<","<<repeat<<","<<nodes<<","<<mem<<","<<rss()<<","<<ex.size()<<"\n";
}
std::pair<std::vector<U>,std::vector<U>> mixed_weights(unsigned id,unsigned seed){
    std::mt19937_64 rng(0x4153434d4958ULL+seed);
    switch(id){
    case 0:return {{1,2,4,8,16,32},{(U(1)<<40)+3,(U(1)<<44)+5,(U(1)<<50)+7,31,9}};
    case 1:return {std::vector<U>(10,6),std::vector<U>(10,35)};
    case 2:{std::vector<U>a,b;for(unsigned i=0;i<8;++i){a.push_back(97*(1+rng()%17));b.push_back(101*(1+rng()%17));}return {a,b};}
    case 3:return {{1,2,4,1ULL<<20,2ULL<<20,1ULL<<40,2ULL<<40},{3,6,3ULL<<20,3ULL<<40,6ULL<<40}};
    case 4:return {std::vector<U>(12,3),{3,3,3,4,4,4,5,5,6,6}};
    case 5:return {{max-4,2,3,0,1},{max-1,1,2,5,0}};
    default:throw std::runtime_error("mixed id");
    }
}
void representations(unsigned id,unsigned opid,unsigned seed,const std::string& p){
    auto [a,b]=mixed_weights(id,seed);auto op=static_cast<asc::SetOp>(opid);
    auto ea=independent(a),eb=independent(b),ex=expected_algebra(ea,eb,op);
    std::mt19937_64 rng(0x112233ULL+seed);
    std::vector<U> q;for(unsigned i=0;i<8192;++i){
        U v=rng();if(i%3==0&&!ex.empty())v=ex[rng()%ex.size()];else if(i%3==1&&!ex.empty()){v=ex[rng()%ex.size()];if(v!=max)++v;}q.push_back(v);
    }
    std::vector<unsigned char> got(q.size());double setup=0,build=0,apply=0,query=0;U mem=0,nodes=0,kind_a=0,kind_b=0,kind_z=0;
    auto t=Clock::now();
    if(p=="carry"){
        CuddSet x;setup=us(t);t=Clock::now();auto l=x.build(a),r=x.build(b);build=us(t);
        t=Clock::now();auto z=x.compose(l.p,r.p,op);apply=us(t);
        t=Clock::now();for(size_t i=0;i<q.size();++i)got[i]=x.query(z.p,q[i]);query=us(t);
        valid_cudd(x,l.p,ea);valid_cudd(x,r.p,eb);valid_cudd(x,z.p,ex);nodes=x.nodes(z.p);mem=x.memory();
    }else if(p=="asc"){
        asc::DecisionIndex l(cap),r(cap),z(cap);setup=us(t);t=Clock::now();if(!l.build(a,fuel)||!r.build(b,fuel))throw Exhausted{};build=us(t);
        t=Clock::now();if(!z.compose(l,r,op,fuel))throw Exhausted{};apply=us(t);
        t=Clock::now();for(size_t i=0;i<q.size();++i){auto v=z.query(q[i]);require(v==asc::Answer::yes||v==asc::Answer::no,"query status");got[i]=v==asc::Answer::yes;}query=us(t);
        valid_asc(l,ea);valid_asc(r,eb);valid_asc(z,ex);nodes=z.nodes();mem=l.live_heap()+r.live_heap()+z.live_heap();
    }else if(p=="adaptive"){
        asc::AdaptiveSet l(cap),r(cap),z(cap);asc::AdaptiveSet::Policy pol;pol.fuel=fuel;setup=us(t);t=Clock::now();if(!l.build(a,pol)||!r.build(b,pol))throw Exhausted{};build=us(t);
        t=Clock::now();if(!z.compose(l,r,op,pol))throw Exhausted{};apply=us(t);
        t=Clock::now();for(size_t i=0;i<q.size();++i){auto v=z.query(q[i]);require(v==asc::Answer::yes||v==asc::Answer::no,"query status");got[i]=v==asc::Answer::yes;}query=us(t);
        valid_set(l,ea);valid_set(r,eb);valid_set(z,ex);mem=l.live_heap()+r.live_heap()+z.live_heap();kind_a=U(l.kind());kind_b=U(r.kind());kind_z=U(z.kind());
    }else if(p=="sparse"){
        setup=us(t);t=Clock::now();auto l=sparse(a),r=sparse(b);build=us(t);
        t=Clock::now();std::set<U> z;
        if(op==asc::SetOp::minkowski){for(U x:l)for(U y:r)if(x<=max-y)z.insert(x+y);}
        else if(op==asc::SetOp::unite){z.insert(l.begin(),l.end());z.insert(r.begin(),r.end());}
        else {for(U x:l)if(std::binary_search(r.begin(),r.end(),x)==(op==asc::SetOp::intersect))z.insert(x);}
        std::vector<U> v(z.begin(),z.end());apply=us(t);
        t=Clock::now();for(size_t i=0;i<q.size();++i)got[i]=std::binary_search(v.begin(),v.end(),q[i]);query=us(t);
        require(l==ea&&r==eb&&v==ex,"independent sparse oracle");
    }else throw std::runtime_error("representation policy");
    for(size_t i=0;i<q.size();++i)require(bool(got[i])==std::binary_search(ex.begin(),ex.end(),q[i]),"mixed probe");
    std::cout<<"REP,"<<setup<<","<<build<<","<<apply<<","<<query<<","<<nodes<<","<<mem<<","<<kind_a<<","<<kind_b<<","<<kind_z<<","<<rss()<<","<<ex.size()<<"\n";
}

void transfer_test(unsigned id,const std::string& p){
    auto [a,b]=mixed_weights(id,0);a.insert(a.end(),b.begin(),b.end());
    // Max 18 oracle inputs: use first operand for larger repeated families.
    if(a.size()>18)a.resize(18);
    auto ex=independent(a);
    double sb=0,ds=0,export_us=0,import_us=0,fresh=0;U bytes=0,mem=0;
    auto t=Clock::now();
    if(p=="carry"){
        CuddSet src;auto root=src.build(a);sb=us(t);
        t=Clock::now();CuddSet dst;ds=us(t);
        t=Clock::now();auto z=dst.transfer_from(src,root.p);import_us=us(t);
        valid_cudd(dst,z.p,ex);mem=dst.memory();
        CuddSet other;t=Clock::now();auto q=other.build(a);fresh=us(t);valid_cudd(other,q.p,ex);
    }else if(p=="knowledge"){
        asc::KnowledgeStore src(cap);auto h=src.compile(a,fuel);if(!src.contains(h))throw Exhausted{};sb=us(t);
        t=Clock::now();asc::KnowledgeStore dst(cap);ds=us(t);
        asc::DecisionIndex x(cap);t=Clock::now();require(src.export_graph(h,x),"export");export_us=us(t);bytes=x.live_heap();
        t=Clock::now();auto z=dst.import_graph(x,fuel);import_us=us(t);if(!dst.contains(z))throw Exhausted{};
        valid_store(dst,z,ex);mem=dst.live_heap();
        asc::KnowledgeStore other(cap);t=Clock::now();auto q=other.compile(a,fuel);fresh=us(t);if(!other.contains(q))throw Exhausted{};valid_store(other,q,ex);
    }else if(p=="standalone"){
        asc::DecisionIndex src(cap);if(!src.build(a,fuel))throw Exhausted{};sb=us(t);
        t=Clock::now();asc::DecisionIndex dst(cap);ds=us(t);
        t=Clock::now();std::vector<std::byte> buf(src.snapshot_size());require(src.write(buf),"snapshot write");export_us=us(t);bytes=buf.size();
        t=Clock::now();if(!dst.restore_trusted_snapshot(buf,fuel))throw Exhausted{};import_us=us(t);valid_asc(dst,ex);mem=dst.live_heap();
        asc::DecisionIndex other(cap);t=Clock::now();if(!other.build(a,fuel))throw Exhausted{};fresh=us(t);valid_asc(other,ex);
    }else if(p=="managed"||p=="managed_verified"){
        asc::ManagedKnowledgeStore src(cap);auto h=src.compile(a,fuel);if(!src.contains(h))throw Exhausted{};sb=us(t);
        t=Clock::now();asc::ManagedKnowledgeStore dst(cap);ds=us(t);
        std::vector<std::byte> buf;asc::ManagedKnowledgeStore::Handle z;
        if(p=="managed"){
            std::array<asc::ManagedKnowledgeStore::Handle,1> roots{h},out{};
            t=Clock::now();buf.resize(src.checkpoint_size(roots));require(src.write_checkpoint(roots,buf),"checkpoint write");export_us=us(t);
            t=Clock::now();if(!dst.restore_checkpoint_trusted(buf,out,fuel))throw Exhausted{};import_us=us(t);z=out[0];
        }else{
            asc::DecisionIndex x(cap);
            t=Clock::now();require(src.export_graph(h,x),"export");buf.resize(x.snapshot_size());require(x.write(buf),"snapshot");export_us=us(t);
            t=Clock::now();z=dst.restore_verified(a,buf,fuel);import_us=us(t);if(!dst.contains(z))throw Exhausted{};
        }
        bytes=buf.size();valid_store(dst,z,ex);mem=dst.live_heap();
        asc::ManagedKnowledgeStore other(cap);t=Clock::now();auto q=other.compile(a,fuel);fresh=us(t);if(!other.contains(q))throw Exhausted{};valid_store(other,q,ex);
    }else throw std::runtime_error("transfer policy");
    std::cout<<"TRANSFER,"<<sb<<","<<ds<<","<<export_us<<","<<import_us<<","<<fresh<<","<<bytes<<","<<mem<<","<<rss()<<","<<ex.size()<<"\n";
}
struct LifeTask{std::vector<U>a,b,expected;asc::SetOp op;};
std::vector<LifeTask> life_tasks(bool churn){
    std::mt19937_64 rng(0x4153434c4f4e47ULL);std::vector<LifeTask> tasks;
    for(unsigned i=0;i<(churn?512:32);++i){
        std::vector<U>a{1,2,4,8},b{1,3,7};
        if(churn){a.push_back(64+i);b.push_back(1024+3*i);}
        else{a.push_back(1+rng()%63);b.push_back(1+rng()%63);}
        auto op=static_cast<asc::SetOp>(i%4);auto ex=expected_algebra(independent(a),independent(b),op);
        tasks.push_back({std::move(a),std::move(b),std::move(ex),op});
    }
    return tasks;
}
void long_run(bool churn,const std::string& p){
    auto tasks=life_tasks(churn);double setup=0,precompile=0,work=0,validation=0,release=0,collect=0;U before=0,after=0,peak_nodes=0,peak_payload=0,mem=0,dead=0,gcs=0,gc_ms=0,hits=0,checks=0;
    auto t=Clock::now();
    if(p=="carry"){
        CuddSet x;setup=us(t);
        std::vector<Ref> a,b,z;
        if(!churn){
            t=Clock::now();for(auto& q:tasks){a.push_back(x.build(q.a));b.push_back(x.build(q.b));z.push_back(x.compose(a.back().p,b.back().p,q.op));}precompile=us(t);
            for(unsigned i=0;i<tasks.size();++i)valid_cudd(x,z[i].p,tasks[i].expected);
        }
        for(unsigned i=0;i<512;++i){
            auto& q=tasks[i%tasks.size()];
            if(churn){
                t=Clock::now();auto l=x.build(q.a),r=x.build(q.b),out=x.compose(l.p,r.p,q.op);work+=us(t);
                t=Clock::now();valid_cudd(x,out.p,q.expected);validation+=us(t);checks+=q.expected.size();
                t=Clock::now();out=Ref{};l=Ref{};r=Ref{};release+=us(t);
            }else{
                // Explicit application cache; canonical operand identity is
                // retained by the fixed workload slot, verified before timing.
                t=Clock::now();Node out=z.at(i%tasks.size()).p;require(out!=nullptr,"cache root");work+=us(t);++hits;
                t=Clock::now();valid_cudd(x,out,q.expected);validation+=us(t);checks+=q.expected.size();
            }
        }
        before=x.manager_nodes();mem=x.memory();t=Clock::now();z.clear();a.clear();b.clear();release+=us(t);after=x.manager_nodes();
        dead=x.dead_count();gcs=x.gc_count();gc_ms=x.gc_ms();peak_nodes=x.peak_nodes();
    }else{
        auto run=[&]<class S>(S& x){
            setup=us(t);
            using H=decltype(x.compile(tasks[0].a,fuel));std::vector<H>a,b,z;
            if(!churn){
                t=Clock::now();for(auto& q:tasks){
                    a.push_back(x.compile(q.a,fuel));b.push_back(x.compile(q.b,fuel));
                    if(!x.contains(a.back())||!x.contains(b.back()))throw Exhausted{};
                    z.push_back(x.compose(a.back(),b.back(),q.op,fuel));if(!x.contains(z.back()))throw Exhausted{};
                }precompile=us(t);
                for(unsigned i=0;i<tasks.size();++i)valid_store(x,z[i],tasks[i].expected);
            }
            for(unsigned i=0;i<512;++i){
                auto& q=tasks[i%tasks.size()];H l,r,out;
                t=Clock::now();
                if(churn){l=x.compile(q.a,fuel);r=x.compile(q.b,fuel);}
                else{l=a[i%tasks.size()];r=b[i%tasks.size()];}
                if(!x.contains(l)||!x.contains(r))throw Exhausted{};
                out=x.compose(l,r,q.op,fuel);work+=us(t);if(!x.contains(out))throw Exhausted{};
                t=Clock::now();valid_store(x,out,q.expected);validation+=us(t);checks+=q.expected.size();
                if constexpr(std::is_same_v<S,asc::ManagedKnowledgeStore>){
                    t=Clock::now();require(x.release(out),"release output");if(churn)require(x.release(l)&&x.release(r),"release input");release+=us(t);
                    if(churn&&i%32==31){t=Clock::now();x.collect();collect+=us(t);}
                }
            }
            before=x.nodes();mem=x.live_heap();peak_payload=x.peak_heap();
            if constexpr(std::is_same_v<S,asc::ManagedKnowledgeStore>){
                hits=x.cache_metrics().operation_hits;t=Clock::now();
                for(auto h:z)require(x.release(h),"release z");for(auto h:a)require(x.release(h),"release a");for(auto h:b)require(x.release(h),"release b");release+=us(t);
                t=Clock::now();x.collect();collect+=us(t);gcs=x.metrics().collections;
            }else hits=x.metrics().operation_hits;
            after=x.nodes();
        };
        if(p=="knowledge"){asc::KnowledgeStore x(cap);run(x);}
        else if(p=="managed"){asc::ManagedKnowledgeStore x(cap);run(x);}
        else throw std::runtime_error("lifetime policy");
    }
    std::cout<<"LONG,"<<setup<<","<<precompile<<","<<work<<","<<validation<<","<<release<<","<<collect<<","<<before<<","<<after<<","<<peak_nodes<<","<<peak_payload<<","<<mem<<","<<dead<<","<<gcs<<","<<gc_ms<<","<<hits<<","<<rss()<<","<<checks<<"\n";
}
int main(int argc,char** argv){
    try{
        if(argc!=4)return 2;std::string mode=argv[1],p=argv[3];unsigned id=std::stoul(argv[2]);
        if(mode=="transfer")transfer_test(id,p);else if(mode=="long")long_run(id!=0,p);else return 2;
        return 0;
    }catch(const Exhausted&){std::cout<<"RESOURCE\n";return 3;}
    catch(const std::bad_alloc&){std::cout<<"RESOURCE\n";return 3;}
    catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
