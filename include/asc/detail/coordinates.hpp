#pragma once
namespace asc {
// Bounded dimension-independent mixed-radix planner. Only complete
// coordinate enumeration can certify impossibility.
inline constexpr U coordinate_limit=16;
struct CoordinatePlan {
    U dim=0,count=0,span=0;
    std::array<U,coordinate_limit> base{},bound{},stride{};
    std::array<U,256> goals{};
    U encode(U x) const {
        U y=0;
        for(U i=0;i<dim;++i){
            y+=(x/base[i])*stride[i];
            x%=base[i];
        }
        return y;
    }
};
inline bool coordinate_basis(Input a,U t,Input scales,CoordinatePlan& p,U& total){
    p={};
    total=0;
    if(!t || scales.empty() || scales.size()>=coordinate_limit || a.size()>4096)return false;
    p.dim=scales.size()+1;
    for(U i=0;i<scales.size();++i){
        U v=scales[i];
        if(v<2 || v>t || (i && v>=scales[i-1]))return false;
        p.base[i]=v;
    }
    U d=0;
    for(U x:a)if(x && x<=t){
        for(U v:scales)x%=v;
        d=std::gcd(d,x);
    }
    if(!d)return false;
    p.base[p.dim-1]=d;
    if(d>=p.base[p.dim-2])return false;
    constexpr U max=~U(0);
    for(U x:a)if(x && x<=t){
        for(U i=0;i<p.dim;++i){
            U q=x/p.base[i];
            if(q>max-p.bound[i])return false;
            p.bound[i]+=q;
            x%=p.base[i];
        }
    }
    p.stride[p.dim-1]=1;
    for(U i=p.dim-1;i--;){
        U r=p.bound[i+1];
        if(r==max || p.stride[i+1]>max/(r+1))return false;
        p.stride[i]=p.stride[i+1]*(r+1);
    }
    for(U i=0;i<p.dim;++i){
        if(p.bound[i]>(max-total)/p.stride[i])return false;
        total+=p.bound[i]*p.stride[i];
    }
    return true;
}
inline int coordinate_targets(const CoordinatePlan& basis,U t,CoordinatePlan& out,U fuel=20000){
    out={};
    if(!basis.dim)return -1;
    CoordinatePlan p=basis;
    p.count=p.span=0;
    std::array<U,coordinate_limit+1> g{},reach{};
    for(U i=p.dim;i--;){
        g[i]=std::gcd(p.base[i],g[i+1]);
        U add=std::min(p.bound[i],t/p.base[i])*p.base[i];
        if(p.bound[i]>t/p.base[i])add=t;
        reach[i]=reach[i+1]+std::min(add,t-reach[i+1]);
    }
    if(t%g[0] || t>reach[0])return 0;
    auto visit=[&](auto&& self,U i,U rem,U packed)->bool{
        if(!fuel)return false;
        --fuel;
        if(rem>reach[i] || rem%g[i])return true;
        U v=p.base[i];
        if(i+1==p.dim){
            U k=rem/v;
            if(k>p.bound[i])return true;
            if(p.count==p.goals.size())return false;
            U y=packed+k*p.stride[i];
            p.goals[p.count++]=y;
            p.span=std::max(p.span,y);
            return true;
        }
        U hi=std::min(p.bound[i],rem/v),lo=rem>reach[i+1]?1+(rem-reach[i+1]-1)/v:0;
        if(lo>hi)return true;
        U h=std::gcd(v,g[i+1]);
        if(rem%h)return true;
        U period=g[i+1]/h,first=lo;
        if(period>1){
            U r=mulmod((rem/h)%period,invmod(v/h,period),period),lr=lo%period;
            U gap=r>=lr?r-lr:period-(lr-r);
            if(gap>hi-lo)return true;
            first+=gap;
        }
        for(U k=first;;){
            if(!self(self,i+1,rem-k*v,packed+k*p.stride[i]))return false;
            if(period>hi-k)break;
            k+=period;
        }
        return true;
    };
    if(!visit(visit,0,t,0))return -1;
    if(!p.count)return 0;
    out=p;
    return -1;
}
inline int coordinate_plan(Input a,U t,Input scales,CoordinatePlan& out,U fuel=20000){
    out={};
    CoordinatePlan basis;
    U total;
    if(!coordinate_basis(a,t,scales,basis,total))return -1;
    int c=coordinate_targets(basis,t,out,fuel);
    if(out.count && out.span>=t/2)out={};
    return c;
}
inline int coordinate_execute(Input a,U t,const CoordinatePlan& p,Budget& b){
    if(!p.count){
        b.s.limit_reason=LimitReason::unspecified;
        return -1;
    }
    U words=p.span/64+1;
    if(!b.fits(words,8)){
        b.s.limit_reason=LimitReason::memory;
        return -1;
    }
    if(a.size()>b.work_limit/words){
        b.s.limit_reason=LimitReason::work_limit;
        return -1;
    }
    Bits bits(b,p.span);
    bits.init();
    for(U x:a)if(x && x<=t){
        U y=p.encode(x);
        if(y && y<=p.span){
            bits.step(y);
            ++b.s.coordinate_steps;
        }
    }
    ++b.s.coordinate_certificates;
    for(U i=0;i<p.count;++i){
        U y=p.goals[i];
        if((bits.d[y/64]>>(y%64))&1)return 1;
    }
    return 0;
}
// Target-independent reachability index. Owns only the packed bitmap and
// validated basis; never retains pointers into caller-owned input. Rebuild
// invalidates old results before allocation. Queries are const/read-only.
class CoordinateIndex {
    Stats stats_{};
    Budget budget_;
    Array<U> data_;
    CoordinatePlan basis_{};
    U span_=0;
    bool ready_=false;
    public:
    explicit CoordinateIndex(U cap=64ULL<<20,U work_limit=default_work_limit):budget_{cap,stats_,
        work_limit},data_(budget_){
    }
    CoordinateIndex(const CoordinateIndex&)=delete;
    CoordinateIndex& operator=(const CoordinateIndex&)=delete;
    CoordinateIndex(CoordinateIndex&&)=delete;
    CoordinateIndex& operator=(CoordinateIndex&&)=delete;
    bool build(Input a,Input scales){
        ready_=false;
        data_.clear();
        stats_={};
        basis_={};
        span_=0;
        CoordinatePlan p;
        U span;
        if(a.size()>4096){
            stats_.limit_reason=LimitReason::item_limit;
            return false;
        }
        if(!coordinate_basis(a,~U(0),scales,p,span)){
            stats_.limit_reason=LimitReason::unspecified;
            return false;
        }
        U words=span/64+1;
        if(!budget_.fits(words,8)){
            stats_.limit_reason=LimitReason::memory;
            return false;
        }
        if(a.size()>budget_.work_limit/words){
            stats_.limit_reason=LimitReason::work_limit;
            return false;
        }
        try{
            Bits bits(budget_,span);
            bits.init();
            for(U x:a)if(x){
                U y=p.encode(x);
                if(y)bits.step(y);
            }
            data_.swap(bits.d);
        }
        catch(const Limit&){
            return false;
        }catch(const std::bad_alloc&){
            return false;
        }
        basis_=p;
        span_=span;
        ready_=true;
        return true;
    }
    Answer query(U t,U fuel=20000)const{
        if(!ready_)return Answer::resource;
        if(!t)return Answer::yes;
        CoordinatePlan p;
        int c=coordinate_targets(basis_,t,p,fuel);
        if(c==0)return Answer::no;
        if(!p.count)return Answer::resource;
        for(U i=0;i<p.count;++i){
            U y=p.goals[i];
            if((data_.p[y/64]>>(y%64))&1)return Answer::yes;
        }
        return Answer::no;
    }
    LimitReason limit_reason()const{
        return stats_.limit_reason;
    }
    bool ready()const{
        return ready_;
    }
    U span()const{
        return span_;
    }
    U dimensions()const{
        return basis_.dim;
    }
    U peak_heap()const{
        return stats_.peak;
    }
    U live_heap()const{
        return stats_.live;
    }
};
}
