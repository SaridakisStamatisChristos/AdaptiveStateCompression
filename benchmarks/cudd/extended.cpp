// Setup-excluded compilation, cache-warmed recompilation, and precompiled set algebra.
#define ASC_CUDD_LIBRARY_ONLY
#include "compare.cpp"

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
int main(int argc,char** argv){
    try{
        if(argc==4&&std::string(argv[1])=="warm"){warm(unsigned(std::stoul(argv[2])),argv[3]);return 0;}
        if(argc==5&&std::string(argv[1])=="algebra"){algebra_bench(unsigned(std::stoul(argv[2])),argv[3],unsigned(std::stoul(argv[4])));return 0;}
        return 2;
    }catch(const Exhausted&){std::cout<<"RESOURCE\n";return 3;}
    catch(const std::bad_alloc&){std::cout<<"RESOURCE\n";return 3;}
    catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
