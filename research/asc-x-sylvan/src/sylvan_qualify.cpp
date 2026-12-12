// Research-only Sylvan vector-compose baseline. Same reusable 64-bit numerical-set contract.
#define main ascx_local_driver_main
#include "../../asc-x-r8/src/qualify_r8.cpp"
#undef main
#include <sylvan.h>
#include <atomic>
#include <exception>
#include <unistd.h>
namespace sylcmp {
using namespace sylvan;
using U=ascx::U;
using V=std::vector<U>;
using W=od8::W;
using Clock=std::chrono::steady_clock;
struct Ref{
    BDD p=sylvan_false;
    explicit Ref(BDD x):p(sylvan_ref(x)){}
    Ref(const Ref&)=delete;Ref& operator=(const Ref&)=delete;
    Ref(Ref&& r)noexcept:p(std::exchange(r.p,sylvan_false)){}
    Ref& operator=(Ref&& r)noexcept{if(this!=&r){sylvan_deref(p);p=std::exchange(r.p,sylvan_false);}return *this;}
    ~Ref(){sylvan_deref(p);}
};
static std::atomic_flag refused=ATOMIC_FLAG_INIT;
[[noreturn]] void table_full(const char*,size_t,size_t){
    if(!refused.test_and_set()){static constexpr char msg[]="resource\n";(void)::write(STDOUT_FILENO,msg,sizeof(msg)-1);std::_Exit(0);}
    for(;;){}
}
class Manager{
public:
    Manager(){sylvan_set_limits(256ULL<<20,1,5);sylvan_init_package();sylvan_init_bdd();sylvan_set_table_full_handler(table_full);}
    Manager(const Manager&)=delete;~Manager(){sylvan_quit();}
    Ref And(BDD a,BDD b){return Ref(sylvan_and(a,b));}
    Ref Or(BDD a,BDD b){return Ref(sylvan_or(a,b));}
    Ref Xor(BDD a,BDD b){return Ref(sylvan_xor(a,b));}
    Ref shift(BDD root,U w){
        Ref map(sylvan_map_empty()),borrow(sylvan_false);
        for(unsigned i=0;i<64;++i){
            Ref z(sylvan_ithvar(i)),t=Xor(z.p,borrow.p);
            if((w>>i)&1)t=Ref(sylvan_not(t.p));
            map=Ref(sylvan_map_add(map.p,i,t.p));
            borrow=((w>>i)&1)?Or(sylvan_not(z.p),borrow.p):And(sylvan_not(z.p),borrow.p);
        }
        Ref p(sylvan_compose(root,map.p));return And(p.p,sylvan_not(borrow.p));
    }
    Ref build(V w){
        Ref root(sylvan_true);
        for(unsigned b=64;b--;){Ref v(sylvan_ithvar(b));root=And(root.p,sylvan_not(v.p));}
        std::sort(w.begin(),w.end());
        for(size_t i=0;i<w.size();){
            size_t j=i+1;while(j<w.size()&&w[j]==w[i])++j;
            size_t left=j-i,k=1;
            while(left){size_t take=std::min(k,left);if(w[i]&&take<=ascx::MAX/w[i]){auto p=shift(root.p,w[i]*take);root=Or(root.p,p.p);}left-=take;if(left)k=std::min(k*2,left);}
            i=j;
        }
        return root;
    }
    bool query(BDD x,U value)const{
        while(!sylvan_isconst(x)){unsigned b=sylvan_var(x);if(b>=64)throw std::runtime_error("variable range");x=(value>>b)&1?sylvan_high(x):sylvan_low(x);}
        return x==sylvan_true;
    }
    W count(BDD x)const{
        std::unordered_map<BDD,W> memo;
        auto visit=[&](auto&& self,BDD p,unsigned level)->W{
            if(p==sylvan_false)return W(0);if(p==sylvan_true)return W(1)<<(64-level);
            unsigned b=sylvan_var(p);if(b<level||b>=64)throw std::runtime_error("variable order");
            if(auto i=memo.find(p);i!=memo.end())return i->second<<(b-level);
            W c=self(self,sylvan_low(p),b+1)+self(self,sylvan_high(p),b+1);memo.emplace(p,c);return c<<(b-level);
        };return visit(visit,x,0);
    }
};
struct Work{const qual::Input* in;const char* policy;Clock::time_point start;std::exception_ptr error;};
VOID_TASK_1(execute,void*,arg){
    auto& w=*static_cast<Work*>(arg);
    try{Manager x;double setup=qual::us(w.start);auto t=Clock::now();auto p=x.build(w.in->w);double build=qual::us(t);
        qual::result(*w.in,[&](U v){return x.query(p.p,v);},[&](){return x.count(p.p);},setup,build,0,w.policy);}
    catch(...){w.error=std::current_exception();}
}
void run(unsigned f,unsigned seed,const std::string& p){
    auto input=qual::create(f,seed);Work w{&input,p.c_str(),Clock::now(),{}};
    lace_start(p=="sylvan1"?1:4,100000);
    RUN(execute,&w);
    lace_stop();
    if(w.error)std::rethrow_exception(w.error);
}
}
int main(int argc,char** argv){
    if(argc!=4)return 2;try{unsigned f=std::stoul(argv[1]),s=std::stoul(argv[2]);std::string p=argv[3];if(p=="sylvan1"||p=="sylvan4")sylcmp::run(f,s,p);else qual::run(f,s,p);}
    catch(const std::bad_alloc&){std::cout<<"resource\n";}catch(const od::Resource&){std::cout<<"resource\n";}catch(const od8::Resource&){std::cout<<"resource\n";}catch(const ascx::AlgebraResource&){std::cout<<"resource\n";}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
