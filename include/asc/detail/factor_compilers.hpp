#pragma once
namespace asc {
// Canonical cuts in sorted nonzero weights: suffix gcd exceeds prefix sum.
struct FactorCertificate {
    U count=0;
    std::array<U,64> end{},base{};
    bool operator==(const FactorCertificate&) const = default;
    // Portable little-endian wire format; no object-layout serialization.
    U wire_size()const{
        return count<=64?16+16*count:0;
    }
    bool write(std::span<std::byte> out)const{
        U size=wire_size();
        if(!size || out.size()!=size)return false;
        auto put=[&](U pos,U x){
            for(U j=0;j<8;++j)out[pos+j]=std::byte((x>>(8*j))&255);
        };
        put(0,0x31435446435341ULL);
        put(8,count);
        for(U i=0;i<count;++i){
            put(16+16*i,end[i]);
            put(24+16*i,base[i]);
        }
        return true;
    }
    static bool read(std::span<const std::byte> in,FactorCertificate& result){
        result={};
        if(in.size()<16)return false;
        auto get=[&](U pos){
            U x=0;
            for(U j=0;j<8;++j)x|=U(std::to_integer<unsigned>(in[pos+j]))<<(8*j);
            return x;
        };
        U n=get(8);
        if(get(0)!=0x31435446435341ULL || n>64 || in.size()!=16+16*n)return false;
        FactorCertificate p;
        p.count=n;
        for(U i=0;i<n;++i){
            p.end[i]=get(16+16*i);
            p.base[i]=get(24+16*i);
            if(!p.base[i] || !p.end[i] || p.end[i]>4096 || (i && p.end[i]<=p.end[i-1]))return false;
        }
        result=p;
        return true;
    }
};
class FactorIndex {
    struct Group {
        U base=0,span=0,count=0;
        unsigned kind=0;
        std::unique_ptr<U[]> bits;
        std::unique_ptr<Run[]> runs;
    };
    Stats stats_{};
    Budget budget_;
    std::array<Group,64> groups_{};
    FactorCertificate cert_{};
    bool ready_=false,full_band_=false;
    U full_span_=0;
    void reset(){
        ready_=false;
        for(auto& g:groups_)g=Group{};
        stats_={};
        cert_={};
        full_band_=false;
        full_span_=0;
    }
    bool make_group(Input a,Group& g,U base,U& fuel){
        g.base=base;
        U cap=~U(0)/base,span=0,reach=0;
        bool band=true;
        for(U x:a){
            U q=x/base;
            span+=std::min(q,cap-span);
            if(band && q-1<=reach)reach+=std::min(q,cap-reach);
            else band=false;
        }
        g.span=span;
        if(band){
            g.kind=1;
            return true;
        }
        U words=span/64+1;
        if(words<=fuel/a.size() && budget_.fits(words,8)){
            fuel-=words*a.size();
            Bits bits(budget_,span);
            bits.init();
            for(U x:a)bits.step(x/base);
            g.kind=2;
            g.bits=std::move(bits.d.p);
            bits.d.capacity=0;
            return true;
        }
        // Canonical maximal disjoint intervals; retain all reachable sums.
        Array<Run> cur(budget_),next(budget_);
        cur.reserve(1);
        cur[0]={0,0};
        U n=1;
        for(U x:a){
            U q=x/base;
            if(n>fuel/2){
                stats_.limit_reason=LimitReason::fuel;
                return false;
            }
            fuel-=2*n;
            next.reserve(2*n);
            U i=0,j=0,m=0;
            while(i<n || (j<n && cur[j].lo<=span-q)){
                bool shifted=i==n || (j<n && cur[j].lo<=span-q && cur[j].lo+q<cur[i].lo);
                Run r=shifted?cur[j++]:cur[i++];
                if(shifted){
                    r.lo+=q;
                    r.hi=std::min(r.hi,span-q)+q;
                }
                if(m && (r.lo<=next[m-1].hi || r.lo-next[m-1].hi==1))next[m-1].hi=std::max(next[m
                    -1].hi,r.hi);
                else next[m++]=r;
            }
            cur.swap(next);
            n=m;
        }
        g.kind=3;
        g.count=n;
        g.runs=std::move(cur.p);
        cur.capacity=0;
        return true;
    }
    public:
    explicit FactorIndex(U cap=64ULL<<20):budget_{cap,stats_}{}
    FactorIndex(const FactorIndex&)=delete;
    FactorIndex& operator=(const FactorIndex&)=delete;
    FactorIndex(FactorIndex&&)=delete;
    FactorIndex& operator=(FactorIndex&&)=delete;
    void clear(){
        reset();
    }
    bool build(Input a,const FactorCertificate* expected=nullptr,U fuel=4000000){
        reset();
        if(a.size()>4096){
            stats_.limit_reason=LimitReason::item_limit;
            return false;
        }
        bool ok=false;
        try{
            ok=[&](){
                Array<U> work(budget_),suffix(budget_);
                U n=0;
                for(U x:a)if(x)++n;
                if(!n){
                    if(expected && *expected!=cert_)return false;
                    full_band_=true;
                    return true;
                }
                work.reserve(n);
                U k=0;
                for(U x:a)if(x)work[k++]=x;
                std::sort(work.p.get(),work.p.get()+n);
                full_band_=true;
                for(U i=0;i<n;++i){
                    U x=work[i];
                    if(x-1>full_span_){
                        full_band_=false;
                        break;
                    }
                    full_span_+=std::min(x,~U(0)-full_span_);
                }
                suffix.reserve(n);
                U gcd=0;
                for(U i=n;i--;){
                    gcd=std::gcd(gcd,work[i]);
                    suffix[i]=gcd;
                }
                U prefix=0,start=0;
                bool overflow=false;
                for(U i=0;i<n;++i){
                    U x=work[i];
                    if(x>~U(0)-prefix)overflow=true;
                    else if(!overflow)prefix+=x;
                    if(i+1==n || (!overflow && suffix[i+1]>prefix)){
                        if(cert_.count==64)return false;
                        U base=0;
                        for(U j=start;j<=i;++j)base=std::gcd(base,work[j]);
                        U id=cert_.count++;
                        cert_.end[id]=i+1;
                        cert_.base[id]=base;
                        start=i+1;
                    }
                }
                if(expected && *expected!=cert_)return false;
                suffix.clear();
                start=0;
                for(U i=0;i<cert_.count;++i){
                    U end=cert_.end[i];
                    if(!make_group({work.p.get()+start,static_cast<std::size_t>(end-start)},
                        groups_[i],cert_.base[i],fuel))return false;
                    start=end;
                }
                return true;
            }
            ();
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        if(!ok){
            U peak=stats_.peak;
            auto reason=stats_.limit_reason;
            reset();
            stats_.peak=peak;
            stats_.limit_reason=reason==LimitReason::none?LimitReason::unspecified:reason;
            return false;
        }
        ready_=true;
        return true;
    }
    Answer query(U t)const{
        if(!ready_)return Answer::resource;
        if(full_band_)return t<=full_span_?Answer::yes:Answer::no;
        for(U i=cert_.count;i--;){
            const auto& g=groups_[i];
            U q=t/g.base;
            t%=g.base;
            if(q>g.span)return Answer::no;
            if(g.kind==2 && !((g.bits[q/64]>>(q%64))&1))return Answer::no;
            if(g.kind==3){
                auto end=g.runs.get()+g.count;
                auto it=std::lower_bound(g.runs.get(),end,q,[](Run r,U k){
                    return r.hi<k;
                });
                if(it==end || it->lo>q)return Answer::no;
            }
        }
        return t?Answer::no:Answer::yes;
    }
    LimitReason limit_reason()const{
        return stats_.limit_reason;
    }
    bool ready()const{
        return ready_;
    }
    U factors()const{
        return cert_.count;
    }
    U live_heap()const{
        return stats_.live;
    }
    U peak_heap()const{
        return stats_.peak;
    }
    FactorCertificate certificate()const{
        return cert_;
    }
    U intervals()const{
        U n=0;
        for(U i=0;i<cert_.count;++i)if(groups_[i].kind==3)n+=groups_[i].count;
        return n;
    }
};
// Bounded integer basis discovery, not LLL. Validate every proposal on full input.
inline U discover_index_basis(Input a,U cap,std::array<U,coordinate_limit-1>& best,
    U work_limit=default_work_limit){
    if(a.size()<4 || a.size()>4096)return 0;
    std::array<U,8> smallest{};
    U nsmall=0;
    for(U x:a)if(x){
        U pos=0;
        while(pos<nsmall && smallest[pos]<=x)++pos;
        if(pos<smallest.size()){
            for(U j=std::min<U>(nsmall,7);j>pos;--j)smallest[j]=smallest[j-1];
            smallest[pos]=x;
            if(nsmall<8)++nsmall;
        }
    }
    U bestspan=~U(0),bestn=0;
    for(U seed=1;seed<nsmall;++seed){
        U B=0;
        for(U j=0;j<=seed;++j)B=std::gcd(B,smallest[j]);
        if(B<16)continue;
        std::array<U,coordinate_limit-1> s{};
        s[0]=B;
        U ns=1;
        while(true){
            CoordinatePlan p;
            U span;
            if(coordinate_basis(a,~U(0),{s.data(),static_cast<std::size_t>(ns)},p,span)){
                U words=span/64+1;
                if(words<=cap/8 && words<=work_limit/a.size() && span<bestspan){
                    bestspan=span;
                    bestn=ns;
                    best=s;
                }
            }
            if(ns==s.size())break;
            U g=0,count=0;
            for(U x:a){
                for(U j=0;j<ns;++j)x%=s[j];
                if(x){
                    g=std::gcd(g,x);
                    if(++count==4)break;
                }
            }
            if(count<4 || g<2 || g>=s[ns-1])break;
            s[ns++]=g;
        }
    }
    return bestn;
}
class CompiledIndex {
    U cap_,work_limit_;
    FactorIndex factors_;
    CoordinateIndex coordinates_;
    unsigned kind_=0;
    U peak_=0;
    LimitReason reason_=LimitReason::none;
    public:
    explicit CompiledIndex(U cap=64ULL<<20,U work_limit=default_work_limit):cap_(cap),
        work_limit_(work_limit),factors_(cap),coordinates_(cap,work_limit){
    }
    void clear(){
        kind_=0;
        peak_=0;
        reason_=LimitReason::none;
        factors_.clear();
        coordinates_.build({},{});
    }
    bool build(Input a,Input scales={}){
        clear();
        if(!scales.empty()){
            if(coordinates_.build(a,scales)){
                kind_=2;
                peak_=coordinates_.peak_heap();
                return true;
            }
            peak_=coordinates_.peak_heap();
            reason_=coordinates_.limit_reason();
        }
        if(factors_.build(a,nullptr,work_limit_)){
            kind_=1;
            peak_=std::max(peak_,factors_.peak_heap());
            return true;
        }
        peak_=std::max(peak_,factors_.peak_heap());
        reason_=factors_.limit_reason();
        std::array<U,coordinate_limit-1> s{};
        U n=discover_index_basis(a,cap_,s,work_limit_);
        if(n && coordinates_.build(a,{s.data(),static_cast<std::size_t>(n)})){
            kind_=2;
            peak_=std::max(peak_,coordinates_.peak_heap());
            return true;
        }
        peak_=std::max(peak_,coordinates_.peak_heap());
        if(n)reason_=coordinates_.limit_reason();
        return false;
    }
    Answer query(U t,U fuel=20000)const{
        return kind_==1?factors_.query(t):kind_==2?coordinates_.query(t,fuel):Answer::resource;
    }
    LimitReason limit_reason()const{
        return ready()?LimitReason::none:reason_;
    }
    bool ready()const{
        return kind_!=0;
    }
    unsigned strategy()const{
        return kind_;
    }
    U factors()const{
        return kind_==1?factors_.factors():0;
    }
    U dimensions()const{
        return kind_==2?coordinates_.dimensions():0;
    }
    U peak_heap()const{
        return peak_;
    }
    U live_heap()const{
        return factors_.live_heap()+coordinates_.live_heap();
    }
};

}
