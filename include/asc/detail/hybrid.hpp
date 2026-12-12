#pragma once
namespace asc {
// A cheap structural profitability hint, not a correctness condition.
inline bool diagram_hint(Input a){
    if(a.size()<16 || a.size()>128)return false;
    U powers=0,nonzero=0,wide=0;
    bool bridge=false;
    for(U x:a)if(x){
        ++nonzero;
        wide|=x;
        unsigned k=static_cast<unsigned>(std::popcount(x));
        powers+=k==1;
        bridge|=k==2;
        if(k>2)return false;
    }
    return nonzero>=16 && bridge && powers>=nonzero-nonzero/4 && std::bit_width(wide)>=32;
}
// A factorized symbolic compiler: independent numerical groups may select
// different local representations. Child object payloads AND child heap
// allocations are charged to the global budget. Fixed object/stack excluded.
class HybridIndex {
    struct Group {
        U base=0,span=0;
        unsigned kind=0;
        std::unique_ptr<FactorIndex> factor;
        std::unique_ptr<DecisionIndex> diagram;
    };
    Stats st_{};
    SymbolicLimits limits_;
    U work_limit_;
    Budget budget_;
    std::array<Group,64> groups_{};
    U count_=0;
    bool ready_=false;
    void reset(){
        ready_=false;
        for(U i=0;i<count_;++i)groups_[i]=Group{};
        count_=0;
        st_={};
    }
    bool local(Input a,Group& g){
        U limit=~U(0)/g.base,reach=0;
        bool band=true;
        for(U q:a){
            g.span+=std::min(q,limit-g.span);
            if(band&&q-1<=reach)reach+=std::min(q,limit-reach);
            else band=false;
        }
        if(band){
            g.kind=1;
            return true;
        }
        auto factor=[&](){
            if(!budget_.fits(1,sizeof(FactorIndex))){
                st_.limit_reason=LimitReason::memory;return false;
            }
            auto p=std::make_unique<FactorIndex>(budget_.cap-st_.live-sizeof(FactorIndex));
            bool ok=p->build(a,nullptr,work_limit_);
            st_.peak=std::max(st_.peak,st_.live+sizeof(FactorIndex)+p->peak_heap());
            if(!ok){st_.limit_reason=failure_reason(p->limit_reason());return false;}
            st_.live+=sizeof(FactorIndex)+p->live_heap();
            g.factor=std::move(p);
            g.kind=2;
            return true;
        };
        auto diagram=[&](){
            if(!budget_.fits(1,sizeof(DecisionIndex))){
                st_.limit_reason=LimitReason::memory;return false;
            }
            auto p=std::make_unique<DecisionIndex>(budget_.cap-st_.live-sizeof(DecisionIndex),
                limits_);
            bool ok=p->build(a);
            st_.peak=std::max(st_.peak,st_.live+sizeof(DecisionIndex)+p->peak_heap());
            if(!ok){st_.limit_reason=failure_reason(p->limit_reason());return false;}
            st_.live+=sizeof(DecisionIndex)+p->live_heap();
            g.diagram=std::move(p);
            g.kind=3;
            return true;
        };
        if(diagram_hint(a))return diagram()||factor();
        return factor()||diagram();
    }
    public:
    // Cheap bounded planning probe. Try hybrid first only when a separated
    // normalized group has the known symbolic bridge structure.
    static bool profitable_hint(Input a){
        if(a.size()<17||a.size()>128)return false;
        U wide=0;
        for(U x:a)wide|=x;
        if(std::bit_width(wide)<32)return false;
        std::array<U,128> v{},suffix{};
        U n=0;
        for(U x:a)if(x)v[n++]=x;
        if(n<17)return false;
        std::sort(v.begin(),v.begin()+n);
        U g=0;
        for(U i=n;i--;){
            g=std::gcd(g,v[i]);
            suffix[i]=g;
        }
        U prefix=0,start=0,groups=0;
        bool overflow=false,structured=false;
        for(U i=0;i<n;++i){
            U x=v[i];
            if(x>~U(0)-prefix)overflow=true;
            else if(!overflow)prefix+=x;
            if(i+1==n||(!overflow&&suffix[i+1]>prefix)){
                ++groups;
                U base=0;
                for(U j=start;j<=i;++j)base=std::gcd(base,v[j]);
                for(U j=start;j<=i;++j)v[j]/=base;
                structured|=diagram_hint({v.data()+start,static_cast<std::size_t>(i+1-start)});
                start=i+1;
            }
        }
        return groups>=2&&structured;
    }
    explicit HybridIndex(U cap=64ULL<<20,SymbolicLimits limits={},
        U work_limit=default_work_limit):limits_(limits),work_limit_(work_limit),budget_{cap,st_}{}
    HybridIndex(const HybridIndex&)=delete;
    HybridIndex& operator=(const HybridIndex&)=delete;
    void clear(){
        reset();
    }
    bool build(Input a){
        reset();
        if(a.size()>limits_.max_items){st_.limit_reason=LimitReason::item_limit;return false;}
        bool ok=false;
        try{
            ok=[&](){
                Array<U> work(budget_),suffix(budget_);
                U n=0;
                for(U x:a)if(x)++n;
                if(n<2)return false;
                work.reserve(n);
                U k=0;
                for(U x:a)if(x)work[k++]=x;
                std::sort(work.p.get(),work.p.get()+n);
                suffix.reserve(n);
                U gcd=0;
                for(U i=n;i--;){
                    gcd=std::gcd(gcd,work[i]);
                    suffix[i]=gcd;
                }
                U prefix=0,start=0;
                bool overflow=false;
                std::array<U,64> ends{};
                for(U i=0;i<n;++i){
                    U x=work[i];
                    if(x>~U(0)-prefix)overflow=true;
                    else if(!overflow)prefix+=x;
                    if(i+1==n||(!overflow&&suffix[i+1]>prefix)){
                        if(count_==64)return false;
                        U base=0;
                        for(U j=start;j<=i;++j)base=std::gcd(base,work[j]);
                        groups_[count_].base=base;
                        ends[count_++]=i+1;
                        start=i+1;
                    }
                }
                if(count_<2)return false;
                suffix.clear();
                start=0;
                for(U i=0;i<count_;++i){
                    auto& g=groups_[i];
                    U end=ends[i];
                    for(U j=start;j<end;++j)work[j]/=g.base;
                    if(!local({work.p.get()+start,static_cast<std::size_t>(end-start)},
                        g))return false;
                    start=end;
                }
                return true;
            }
            ();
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
        if(!ready_)return Answer::resource;
        for(U i=count_;i--;){
            const auto& g=groups_[i];
            U q=t/g.base;
            t%=g.base;
            if(q>g.span)return Answer::no;
            if(g.kind==2){
                auto r=g.factor->query(q);
                if(r!=Answer::yes)return r;
            }
            if(g.kind==3){
                auto r=g.diagram->query(q);
                if(r!=Answer::yes)return r;
            }
        }
        return t?Answer::no:Answer::yes;
    }
    U factors()const{
        return ready_?count_:0;
    }
    U symbolic_factors()const{
        U n=0;
        for(U i=0;i<count_;++i)n+=groups_[i].kind==3;
        return n;
    }
    U nodes()const{
        U n=0;
        for(U i=0;i<count_;++i)if(groups_[i].diagram)n+=groups_[i].diagram->nodes();
        return n;
    }
    SymbolicLimits symbolic_limits()const noexcept{return limits_;}
    LimitReason limit_reason()const noexcept{return st_.limit_reason;}
    bool ready()const{
        return ready_;
    }
    U peak_heap()const{
        return st_.peak;
    }
    U live_heap()const{
        return st_.live;
    }
};
// Bounded representation graph: choose an initial candidate from the input
// structure, release unsuccessful candidates, and try the other exact route.
class SuperIndex {
    CompiledIndex compiled_;
    DecisionIndex diagram_;
    HybridIndex hybrid_;
    unsigned kind_=0;
    U peak_=0;
    LimitReason reason_=LimitReason::none;
    public:
    explicit SuperIndex(U cap=64ULL<<20,SolverLimits limits={}):compiled_(cap,limits.work_limit),
        diagram_(cap,limits.symbolic),hybrid_(cap,limits.symbolic,limits.work_limit){
    }
    void clear(){
        kind_=0;
        peak_=0;
        reason_=LimitReason::none;
        compiled_.clear();
        diagram_.clear();
        hybrid_.clear();
    }
    bool build(Input a,Input scales={}){
        clear();
        bool first=scales.empty()&&diagram_hint(a);
        auto try_diagram=[&](){
            bool ok=diagram_.build(a);
            peak_=std::max(peak_,diagram_.peak_heap());
            if(ok)kind_=3;
            else {
                reason_=diagram_.limit_reason();
                diagram_.clear();
            }
            return ok;
        };
        if(first&&try_diagram())return true;
        auto try_hybrid=[&](){
            bool ok=hybrid_.build(a);
            peak_=std::max(peak_,hybrid_.peak_heap());
            if(ok)kind_=4;
            else hybrid_.clear();
            return ok;
        };
        bool hfirst=!first&&scales.empty()&&HybridIndex::profitable_hint(a);
        if(hfirst&&try_hybrid())return true;
        bool ok=compiled_.build(a,scales);
        peak_=std::max(peak_,compiled_.peak_heap());
        if(ok){
            kind_=compiled_.strategy();
            return true;
        }
        reason_=compiled_.limit_reason();
        compiled_.clear();
        if(!hfirst&&try_hybrid())return true;
        return !first&&try_diagram();
    }
    Answer query(U t,U fuel=20000)const{
        return kind_==3?diagram_.query(t):kind_==4?hybrid_.query(t):kind_?compiled_.query(t,
            fuel):Answer::resource;
    }
    LimitReason limit_reason()const{
        return ready()?LimitReason::none:reason_;
    }
    unsigned strategy()const{
        return kind_;
    }
    bool ready()const{
        return kind_!=0;
    }
    U peak_heap()const{
        return peak_;
    }
    U live_heap()const{
        return compiled_.live_heap()+diagram_.live_heap()+hybrid_.live_heap();
    }
    U nodes()const{
        return diagram_.nodes()+hybrid_.nodes();
    }
};

}
