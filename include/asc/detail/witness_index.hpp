#pragma once
namespace asc {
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
    bool compile(U part_id,std::size_t begin,std::size_t end,U fuel){
        if(part_id>=tree_.capacity){st_.limit_reason=LimitReason::item_limit;return false;}
        auto& part=tree_[part_id];
        part.begin=begin;
        part.end=end;
        bool leaf=end-begin<=8;
        if(!leaf){
            auto middle=begin+(end-begin)/2;
            if(!compile(part_id*2,begin,middle,fuel)||!compile(part_id*2+1,middle,end,
                fuel))return false;
        }
        if(!budget_.fits(1,sizeof(DecisionIndex))){
            st_.limit_reason=LimitReason::memory;return false;
        }
        auto graph=std::make_unique<DecisionIndex>(budget_.cap-st_.live-sizeof(DecisionIndex),
            limits_);
        auto peak=[&](){
            st_.peak=std::max(st_.peak,st_.live+sizeof(DecisionIndex)+graph->peak_heap());
        };
        bool built=false;
        if(!leaf){
            built=graph->compose(*tree_[part_id*2].graph,*tree_[part_id*2+1].graph,SetOp::minkowski,
                fuel);
            peak();
            if(built)++composed_;
            else ++fallback_;
        }
        if(!built){
            const U* weight_data=weights_.p.get();
            if(begin)weight_data+=begin;
            built=graph->build({
                weight_data,end-begin
            },fuel);
            peak();
        }
        if(!built){st_.limit_reason=failure_reason(graph->limit_reason());return false;}
        st_.live+=sizeof(DecisionIndex)+graph->live_heap();
        part.graph=std::move(graph);
        return true;
    }
    Answer descend(U part_id,U target,std::span<std::uint8_t> mask,U fuel,LimitReason* reason)const{
        if(!target)return Answer::yes;
        const auto& part=tree_.p[part_id];
        std::size_t count=part.end-part.begin;
        if(count<=8){
            for(unsigned selection=1;selection<(1u<<count);++selection){
                U sum=0;
                bool fits_target=true;
                for(unsigned index=0;index<count;++index)if((selection>>index)&1){
                    U weight=weights_.p[part.begin+index];
                    if(weight>target-sum){
                        fits_target=false;
                        break;
                    }
                    sum+=weight;
                }
                if(fits_target&&sum==target){
                    for(unsigned index=0;index<count;++index)mask[part.begin+index]
                        =std::uint8_t((selection>>index)&1);
                    return Answer::yes;
                }
            }
            if(reason)*reason=LimitReason::unspecified;
            return Answer::resource;
            // impossible for a valid compiled tree
        }
        U left_target,right_target;
        auto answer=DecisionIndex::split_sum(*tree_.p[part_id*2].graph,*tree_.p[part_id*2+1].graph,
            target,left_target,right_target,fuel,
            reason);
        if(answer!=Answer::yes){
            if(reason)*reason=failure_reason(*reason);
            return Answer::resource;
        }
        answer=descend(part_id*2,left_target,mask,fuel,reason);
        if(answer!=Answer::yes)return answer;
        return descend(part_id*2+1,right_target,mask,fuel,reason);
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
