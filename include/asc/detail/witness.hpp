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
}
