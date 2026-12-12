#pragma once
namespace asc {
// Query-only adaptive variable order. Arithmetic and persistence continue
// to use the canonical LSB-first DecisionIndex. Adjacent active variables
// are exchanged by exact Shannon cofactors; no truth-table enumeration.
class OrderedDecisionIndex {
    using Id=std::uint32_t;
    struct Node {
        Id lo,hi;
        unsigned level;
    };
    Stats st_{};
    U max_nodes_;
    Budget budget_;
    Array<Node> nodes_;
    Id used_=0,root_=0;
    std::array<unsigned,64> order_{};
    bool ready_=false;
    U trials_=0,accepted_=0;
    static U hash(U x){
        return detail::symbolic_hash(x);
    }
    static U steps(const Node* n,Id root,const std::array<unsigned,64>& order,Input profile){
        U total=0;
        for(U t:profile){
            Id i=root;
            while(i>=2){
                auto v=n[i];
                i=((t>>order[v.level])&1)?v.hi:v.lo;
                ++total;
            }
        }
        return total;
    }
    public:
    explicit OrderedDecisionIndex(U cap=64ULL<<20,U max_nodes=262144):max_nodes_(max_nodes),budget_{
        cap,st_},nodes_(budget_){
    }
    OrderedDecisionIndex(const OrderedDecisionIndex&)=delete;
    OrderedDecisionIndex& operator=(const OrderedDecisionIndex&)=delete;
    void clear(){
        nodes_.clear();
        used_=root_=0;
        ready_=false;
        trials_=accepted_=0;
        st_={};
    }
    bool build(const DecisionIndex& src,Input profile={},unsigned max_trials=0){
        clear();
        if(!src.ready_||src.used_>effective_max_nodes())return false;
        try{
            nodes_.reserve(src.used_);
            for(Id i=0;i<src.used_;++i){
                auto n=src.nodes_.p[i];
                nodes_[i]={n.lo,n.hi,n.level};
            }
            used_=src.used_;
            root_=src.root_;
            std::iota(order_.begin(),order_.end(),0u);
            ready_=true;
        }
        catch(const Limit&){
            return false;
        }catch(const std::bad_alloc&){
            return false;
        }
        if(max_trials)optimize(profile,max_trials);
        return true;
    }
    U effective_max_nodes()const noexcept{
        return std::min(max_nodes_,max_symbolic_nodes);
    }
    bool node_limit_clamped()const noexcept{
        return max_nodes_>max_symbolic_nodes;
    }
    bool ready()const{
        return ready_;
    }
    U nodes()const{
        return ready_?used_-2:0;
    }
    U live_heap()const{
        return st_.live;
    }
    U peak_heap()const{
        return st_.peak;
    }
    U trials()const{
        return trials_;
    }
    U accepted()const{
        return accepted_;
    }
    const std::array<unsigned,64>& order()const{
        return order_;
    }
    U profile_steps(Input profile)const{
        return ready_?steps(nodes_.p.get(),root_,order_,
            profile.first(std::min<std::size_t>(profile.size(),4096))):0;
    }
    Answer query(U t)const{
        if(!ready_)return Answer::resource;
        Id i=root_;
        while(i>=2){
            auto n=nodes_.p[i];
            i=((t>>order_[n.level])&1)?n.hi:n.lo;
        }
        return i?Answer::yes:Answer::no;
    }
    // Swap two adjacent active positions, or positions separated only by
    // absent variables. If profitable_only, commit only a smaller graph or
    // equal-size graph with strictly fewer supplied-profile bit tests.
    bool reorder_pair(unsigned a,unsigned b,Input profile={},bool profitable_only=true){
        if(!ready_||a>=b||b>=64||used_<=2)return false;
        profile=profile.first(std::min<std::size_t>(profile.size(),4096));
        bool hasa=false,hasb=false;
        for(Id i=2;i<used_;++i){
            auto l=nodes_[i].level;
            if(l>a&&l<b)return false;
            hasa|=l==a;
            hasb|=l==b;
        }
        if(!hasa||!hasb)return false;
        ++trials_;
        auto order=order_;
        std::swap(order[a],order[b]);
        try{
            Array<Node> dst(budget_);
            Array<Id> map(budget_),table(budget_);
            U capacity=std::min<U>(effective_max_nodes(),2+3*U(used_-2));
            dst.reserve(capacity);
            map.reserve(used_);
            table.reserve(2*std::bit_ceil(capacity));
            std::fill_n(table.p.get(),table.capacity,Id(0));
            dst[0]={0,0,64};
            dst[1]={1,1,64};
            map[0]=0;
            map[1]=1;
            Id next=2;
            auto intern=[&](unsigned l,Id lo,Id hi)->Id{
                if(lo==hi)return lo;
                U j=hash((U(lo)<<32)^hi^U(l)*0x9e3779b97f4a7c15ULL)&(table.capacity-1);
                while(table[j]){
                    Id i=table[j];
                    auto n=dst[i];
                    if(n.level==l&&n.lo==lo&&n.hi==hi)return i;
                    j=(j+1)&(table.capacity-1);
                }
                if(next>=capacity)throw Limit{};
                Id i=next++;
                dst[i]={lo,hi,l};
                table[j]=i;
                return i;
            };
            auto cof=[&](Id i,unsigned bit)->Id{
                if(i>=2&&nodes_[i].level==b){
                    auto n=nodes_[i];
                    return map[bit?n.hi:n.lo];
                }
                return map[i];
            };
            for(Id i=2;i<used_;++i){
                auto n=nodes_[i];
                if(n.level==a){
                    Id lo=intern(b,cof(n.lo,0),cof(n.hi,0)),hi=intern(b,cof(n.lo,1),cof(n.hi,1));
                    map[i]=intern(a,lo,hi);
                }
                else map[i]=intern(n.level==b?a:n.level,map[n.lo],map[n.hi]);
            }
            Id root=map[root_];
            map.clear();
            std::fill_n(table.p.get(),next,Id(0));
            table[1]=1;
            auto mark=[&](auto&& self,Id i)->void{
                if(i<2||table[i])return;
                table[i]=1;
                self(self,dst[i].lo);
                self(self,dst[i].hi);
            };
            mark(mark,root);
            Id live=2;
            for(Id i=2;i<next;++i)if(table[i]){
                auto n=dst[i];
                dst[live]={table[n.lo],table[n.hi],n.level};
                table[i]=live++;
            }
            root=table[root];
            table.clear();
            if(profitable_only&&(live>used_||(live==used_&&steps(dst.p.get(),root,order,
                profile)>=steps(nodes_.p.get(),root_,order_,profile))))return false;
            // Right-size where possible, but retain the valid graph if the
            // additional temporary copy would exceed the cap.
            if(live<dst.capacity&&budget_.fits(live,sizeof(Node))){
                try{
                    Array<Node> compact(budget_);
                    compact.reserve(live);
                    std::copy_n(dst.p.get(),live,compact.p.get());
                    dst.swap(compact);
                }catch(const std::bad_alloc&){
                }catch(const Limit&){
                }
            }
            nodes_.swap(dst);
            root_=root;
            used_=live;
            order_=order;
            ++accepted_;
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        return false;
    }
    unsigned optimize(Input profile={},unsigned max_trials=64){
        if(!ready_)return 0;
        max_trials=std::min(max_trials,4096u);
        unsigned done=0,improved=0;
        bool progress=true;
        while(done<max_trials&&progress){
            progress=false;
            std::array<bool,64> active{};
            for(Id i=2;i<used_;++i)active[nodes_[i].level]=true;
            unsigned prev=64;
            for(unsigned l=0;l<64&&done<max_trials;++l)if(active[l]){
                if(prev<64){
                    ++done;
                    if(reorder_pair(prev,l,profile)){
                        ++improved;
                        progress=true;
                    }
                }
                prev=l;
            }
        }
        return improved;
    }
};

}
