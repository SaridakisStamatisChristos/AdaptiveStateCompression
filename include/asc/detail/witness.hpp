#pragma once
namespace asc {
// Witness reconstruction over original item indices. Caller owns the mask;
// it is zeroed on any non-Yes result. Compiled child graphs are discarded
// before recursion; simultaneous heap usage is bounded by cap.
namespace detail {
    // Oracle injection supports testing contradictions independently of the solver.
    template<class Oracle>
    Answer witness_suffix(Input a,U rem,std::span<std::uint8_t> out,U& fuel,Oracle&& query){
        for(std::size_t i=0;i<a.size()&&rem;++i){
            if(!fuel)return Answer::resource;
            --fuel;
            auto q=query(a.subspan(i+1),rem);
            if(q==Answer::yes)continue;
            if(a[i]>rem)return i==0&&q==Answer::no?Answer::no:Answer::resource;
            if(!fuel)return Answer::resource;
            --fuel;
            auto p=query(a.subspan(i+1),rem-a[i]);
            if(p==Answer::yes){
                out[i]=1;
                rem-=a[i];
                continue;
            }
            return i==0&&q==Answer::no&&p==Answer::no?Answer::no:Answer::resource;
        }
        return rem?Answer::resource:Answer::yes;
    }
}
struct WitnessStats {
    U peak_heap=0,splits=0,solver_calls=0;
};
inline Answer recover_witness(Input weights,U target,std::span<std::uint8_t> mask,U cap,
    WitnessStats* report,U fuel,SymbolicLimits limits){
    WitnessStats st;
    std::fill(mask.begin(),mask.end(),0);
    if(mask.size()!=weights.size()){
        if(report)*report=st;
        return Answer::invalid;
    }
    // Conservative global bound on witness recursion and fallback calls.
    auto solve=[&](auto&& self,Input a,U t,std::span<std::uint8_t> out)->Answer{
        if(!t)return Answer::yes;
        if(a.empty())return Answer::no;
        if(!fuel)return Answer::resource;
        --fuel;
        if(a.size()==1){
            if(a[0]!=t)return Answer::no;
            out[0]=1;
            return Answer::yes;
        }
        auto mid=a.size()/2;
        U l=0,r=0;
        Answer split=Answer::resource;
        {
        DecisionIndex x(cap,limits);
        if(x.build(a.first(mid),1000000)){
            st.peak_heap=std::max(st.peak_heap,x.peak_heap());
            DecisionIndex other(cap-x.live_heap(),limits);
            bool ok=other.build(a.subspan(mid),1000000);
            st.peak_heap=std::max(st.peak_heap,x.live_heap()+other.peak_heap());
            if(ok){
                ++st.splits;
                split=DecisionIndex::split_sum(x,other,t,l,r,1000000);
            }
        }else st.peak_heap=std::max(st.peak_heap,x.peak_heap());
        }
        if(split==Answer::no)return split;
        if(split==Answer::yes){
            auto q=self(self,a.first(mid),l,out.first(mid));
            if(q!=Answer::yes)return Answer::resource;
            q=self(self,a.subspan(mid),r,out.subspan(mid));
            return q==Answer::yes?q:Answer::resource;
        }
        // Bounded exact fallback: test exclusion then inclusion. Do not treat
        // an inconclusive oracle result as an impossibility certificate.
        if(a.size()>limits.max_items)return Answer::resource;
        return detail::witness_suffix(a,t,out,fuel,[&](Input suffix,U rem){
                Stats z;
            ++st.solver_calls;
            auto q=evaluate(suffix,rem,cap,"auto",z);
                st.peak_heap=std::max(st.peak_heap,z.peak);
            return q;
        });
    };
    auto result=solve(solve,weights,target,mask);
    if(result!=Answer::yes)std::fill(mask.begin(),mask.end(),0);
    if(report)*report=st;
    return result;
}
inline Answer recover_witness(Input weights,U target,std::span<std::uint8_t> mask,U cap=64ULL<<20,
    WitnessStats* report=nullptr,U fuel=1000000){
    return recover_witness(weights,target,mask,cap,report,fuel,SymbolicLimits{});
}
// A persistent execution tree: each node retains the exact reachability
// function for a disjoint range of original weights. A witness query splits
// its target at internal nodes and enumerates at most eight items at leaves.
// Heap accounting includes owned child objects, child graphs and input copy.
class WitnessIndex {
    struct Part {
        std::unique_ptr<DecisionIndex> graph;
        std::size_t begin=0,end=0;
    };
    Stats st_{};
    SymbolicLimits limits_;
    Budget budget_;
    Array<Part> tree_;
    Array<U> weights_;
    std::size_t n_=0;
    U composed_=0,fallback_=0;
    bool ready_=false;
    void reset(){
        ready_=false;
        tree_.clear();
        weights_.clear();
        st_={};
        n_=0;
        composed_=fallback_=0;
    }
    bool compile(U id,std::size_t begin,std::size_t end,U fuel){
        if(id>=tree_.capacity){st_.limit_reason=LimitReason::item_limit;return false;}
        auto& part=tree_[id];
        part.begin=begin;
        part.end=end;
        bool leaf=end-begin<=8;
        if(!leaf){
            auto mid=begin+(end-begin)/2;
            if(!compile(id*2,begin,mid,fuel)||!compile(id*2+1,mid,end,fuel))return false;
        }
        if(!budget_.fits(1,sizeof(DecisionIndex))){
            st_.limit_reason=LimitReason::memory;return false;
        }
        auto p=std::make_unique<DecisionIndex>(budget_.cap-st_.live-sizeof(DecisionIndex),limits_);
        auto peak=[&](){
            st_.peak=std::max(st_.peak,st_.live+sizeof(DecisionIndex)+p->peak_heap());
        };
        bool ok=false;
        if(!leaf){
            ok=p->compose(*tree_[id*2].graph,*tree_[id*2+1].graph,SetOp::minkowski,fuel);
            peak();
            if(ok)++composed_;
            else ++fallback_;
        }
        if(!ok){
            const U* ptr=weights_.p.get();
            if(begin)ptr+=begin;
            ok=p->build({
                ptr,end-begin
            },fuel);
            peak();
        }
        if(!ok){st_.limit_reason=failure_reason(p->limit_reason());return false;}
        st_.live+=sizeof(DecisionIndex)+p->live_heap();
        part.graph=std::move(p);
        return true;
    }
    Answer descend(U id,U t,std::span<std::uint8_t> mask,U fuel,LimitReason* reason)const{
        if(!t)return Answer::yes;
        const auto& p=tree_.p[id];
        std::size_t n=p.end-p.begin;
        if(n<=8){
            for(unsigned bits=1;bits<(1u<<n);++bits){
                U sum=0;
                bool valid=true;
                for(unsigned j=0;j<n;++j)if((bits>>j)&1){
                    U x=weights_.p[p.begin+j];
                    if(x>t-sum){
                        valid=false;
                        break;
                    }
                    sum+=x;
                }
                if(valid&&sum==t){
                    for(unsigned j=0;j<n;++j)mask[p.begin+j]=std::uint8_t((bits>>j)&1);
                    return Answer::yes;
                }
            }
            if(reason)*reason=LimitReason::unspecified;
            return Answer::resource;
            // impossible for a valid compiled tree
        }
        U l,r;
        auto q=DecisionIndex::split_sum(*tree_.p[id*2].graph,*tree_.p[id*2+1].graph,t,l,r,fuel,
            reason);
        if(q!=Answer::yes){
            if(reason)*reason=failure_reason(*reason);
            return Answer::resource;
        }
        q=descend(id*2,l,mask,fuel,reason);
        if(q!=Answer::yes)return q;
        return descend(id*2+1,r,mask,fuel,reason);
    }
    public:
    explicit WitnessIndex(U cap=64ULL<<20,SymbolicLimits limits={}):limits_(limits),budget_{cap,st_}
        ,tree_(budget_),weights_(budget_){
    }
    WitnessIndex(const WitnessIndex&)=delete;
    WitnessIndex& operator=(const WitnessIndex&)=delete;
    void clear(){
        reset();
    }
    bool build(Input a,U fuel_per_node=12000000){
        reset();
        if(a.size()>limits_.max_items){st_.limit_reason=LimitReason::item_limit;return false;}
        bool ok=false;
        try{
            n_=a.size();
            tree_.reserve(2*std::bit_ceil(std::max<U>(1,(n_+7)/8)));
            if(n_){
                weights_.reserve(n_);
                std::copy(a.begin(),a.end(),weights_.p.get());
            }
            ok=compile(1,0,n_,fuel_per_node);
        }catch(const Limit& e){
            st_.limit_reason=e.reason;
        }catch(const std::bad_alloc&){
            st_.limit_reason=LimitReason::memory;
        }
        if(!ok){
            U peak=st_.peak;
            auto reason=failure_reason(st_.limit_reason);
            reset();
            st_.peak=peak;
            st_.limit_reason=reason;
            return false;
        }
        ready_=true;
        st_.limit_reason=LimitReason::none;
        return true;
    }
    Answer query(U t)const{
        return ready_?tree_.p[1].graph->query(t):Answer::resource;
    }
    Answer witness(U t,std::span<std::uint8_t> mask,U fuel_per_split,LimitReason* reason)const{
        if(reason)*reason=LimitReason::none;
        std::fill(mask.begin(),mask.end(),0);
        if(!ready_){
            if(reason)*reason=failure_reason(st_.limit_reason);
            return Answer::resource;
        }
        if(mask.size()!=n_)return Answer::invalid;
        auto q=query(t);
        if(q!=Answer::yes)return q;
        q=descend(1,t,mask,fuel_per_split,reason);
        if(q!=Answer::yes)std::fill(mask.begin(),mask.end(),0);
        return q;
    }
    Answer witness(U t,std::span<std::uint8_t> mask,U fuel_per_split=1000000)const{
        return witness(t,mask,fuel_per_split,nullptr);
    }
    SymbolicLimits symbolic_limits()const noexcept{return limits_;}
    LimitReason limit_reason()const noexcept{return st_.limit_reason;}
    bool ready()const{
        return ready_;
    }
    U live_heap()const{
        return st_.live;
    }
    U peak_heap()const{
        return st_.peak;
    }
    U composed_nodes()const{
        return ready_?composed_:0;
    }
    U fallback_nodes()const{
        return ready_?fallback_:0;
    }
};
}
