#pragma once
namespace asc {
struct Policy {
    double credit=0;
    bool vote=false;
    bool select(ExecutionMode mode,List<Run>& state,Input rest,U position,U switch_at){
        U run_count=state.n,target=state.t,word_count=target/64+1,
            reachable_high=state.a[run_count-1].hi;
        auto& budget=state.a.b;
        // Exclude the reduction buffer from backend availability.
        U available=budget.cap-budget.s.live+(state.a.capacity+state.tmp.capacity)*sizeof(Run);
        if(mode==ExecutionMode::schedule) return position>=switch_at;
        if(word_count>std::numeric_limits<std::ptrdiff_t>::max()/sizeof(U)
            || word_count>(available-state.a.capacity*sizeof(Run))/sizeof(U)) return false;
        // Keep the option to paint after the next buffer swap.
        if(std::max(state.tmp.capacity,2*run_count)>(available
            -8*word_count)/sizeof(Run)) return true;
        if(2*run_count>(available-state.a.capacity*sizeof(Run))/sizeof(Run)) return true;
        if(mode==ExecutionMode::threshold) return run_count>word_count/6;
        if(mode==ExecutionMode::local) return run_count>(1+std::min(reachable_high,
            target-rest.front())/64)/6 && run_count>word_count/48;
        if(run_count==1 && rest.front()<=reachable_high+1){
            vote=false;
            credit=0;
            return false;
        }
        double cost=2.0*static_cast<double>(word_count)+3.0*static_cast<double>(run_count), gain=0;
        for(U weight:rest.first(std::min<std::size_t>(rest.size(),
            mode==ExecutionMode::credit?1:8))){
            if(!weight || weight>target) continue;
            gain+=6.0*static_cast<double>(run_count)-static_cast<double>(1+std::min(reachable_high,
                target-weight)/64);
            reachable_high+=std::min(weight,target-reachable_high);
        }
        if(mode==ExecutionMode::credit){
            credit=std::max(0.,credit+gain);
            return credit>cost;
        }
        if(mode==ExecutionMode::free) return gain>0;
        bool profitable=gain>(mode==ExecutionMode::nomargin?1.:1.5)*cost;
        bool should_switch=profitable && (mode!=ExecutionMode::full || vote);
        vote=profitable;
        return should_switch;
    }
    bool select(Mode mode,List<Run>& state,Input rest,U pos,U force){
        return select(parse_mode(mode),state,rest,pos,force);
    }
};
inline void paint(Bits& bits,List<Run>& s){
    s.tmp.clear();
    bits.init();
    bits.hi=s.a[s.n-1].hi;
    for(U i=0;i<s.n;++i){
        auto [l,h]=s.a[i];
        U a=l/64,b=h/64,low=~U(0)<<(l%64),high=~U(0)>>(63-h%64);
        if(a==b) bits.d[a]|=low&high;
        else {
            bits.d[a]|=low;
            std::fill(bits.d.p.get()+a+1,bits.d.p.get()+b,~U(0));
            bits.d[b]|=high;
        }
    }
    s.a.clear();
}
using Clock=std::chrono::steady_clock;
inline U elapsed(Clock::time_point start){
    return static_cast<U>(std::chrono::duration_cast<std::chrono::nanoseconds>(
        Clock::now()-start).count());
}
// Threshold after each exact modular convolution. Boolean coefficients
// imply each convolution coefficient <= min(lengths), below the prime.
inline constexpr std::uint32_t ntt_prime=998244353;
inline std::uint32_t ntt_pow(std::uint32_t a,U e){
    U r=1;
    while(e){
        if(e&1)r=r*a%ntt_prime;
        a=std::uint32_t(U(a)*a%ntt_prime);
        e>>=1;
    }
    return std::uint32_t(r);
}
inline void ntt_transform(std::uint32_t* a,U n,bool inverse,U& fuel,Stats& z){
    U cost=(n/2)*static_cast<U>(std::bit_width(n-1))+n;
    if(cost>fuel)throw Limit{LimitReason::fuel};
    fuel-=cost;
    z.ntt_work+=cost;
    for(U i=1,j=0;i<n;++i){
        U bit=n>>1;
        while(j&bit){
            j^=bit;
            bit>>=1;
        }
        j^=bit;
        if(i<j)std::swap(a[i],a[j]);
    }
    for(U len=2;len<=n;len*=2){
        auto wlen=ntt_pow(3,(ntt_prime-1)/len);
        if(inverse)wlen=ntt_pow(wlen,ntt_prime-2);
        for(U i=0;i<n;i+=len){
            U w=1;
            for(U j=0;j<len/2;++j){
                auto u=a[i+j],v=std::uint32_t(U(a[i+j+len/2])*w%ntt_prime);
                auto add=u+v;
                a[i+j]=add>=ntt_prime?add-ntt_prime:add;
                a[i+j+len/2]=u>=v?u-v:u+ntt_prime-v;
                w=w*wlen%ntt_prime;
            }
        }
    }
    if(inverse){
        U inv=ntt_pow(std::uint32_t(n),ntt_prime-2);
        for(U i=0;i<n;++i)a[i]=std::uint32_t(U(a[i])*inv%ntt_prime);
    }
}
inline bool polynomial_ntt(Input a,U t,Budget& b,U fuel=80000000){
    if(!t)return true;
    if(a.size()>16384)throw Limit{LimitReason::item_limit};
    if(t>262143)throw Limit{LimitReason::work_limit};
    ++b.s.ntt_calls;
    using C=std::uint32_t;
    auto product=[&](auto&& self,Input in,Array<C>& out)->U{
        if(in.size()<=16){
            U hi=0;
            for(U x:in)if(x && x<=t)hi+=std::min(x,t-hi);
            out.reserve(hi+1);
            std::fill_n(out.p.get(),hi+1,0);
            out[0]=1;
            U reach=0;
            for(U x:in)if(x && x<=t){
                U end=std::min(reach,t-x);
                if(end+1>fuel)throw Limit{LimitReason::fuel};
                fuel-=end+1;
                b.s.ntt_work+=end+1;
                for(U j=end+1;j--;)out[j+x]|=out[j];
                reach+=std::min(x,t-reach);
            }
            return hi+1;
        }
        Array<C> left(b),right(b);
        U nl=self(self,in.first(in.size()/2),left),nr=self(self,in.subspan(in.size()/2),right);
        if(nl==1){
            out.swap(right);
            return nr;
        }
        if(nr==1){
            out.swap(left);
            return nl;
        }
        U size=std::min(t+1,nl+nr-1);
        if(nl*nr<=4096){
            U cost=nl*nr;
            if(cost>fuel)throw Limit{LimitReason::fuel};
            fuel-=cost;
            b.s.ntt_work+=cost;
            out.reserve(size);
            std::fill_n(out.p.get(),size,0);
            for(U i=0;i<nl && i<size;++i)if(left[i])for(U j=0;j<nr && j<size-i;
                ++j)out[i+j]|=right[j];
            return size;
        }
        U n=std::bit_ceil(nl+nr-1);
        Array<C> x(b),y(b);
        x.reserve(n);
        y.reserve(n);
        std::fill_n(x.p.get(),n,0);
        std::fill_n(y.p.get(),n,0);
        std::copy_n(left.p.get(),nl,x.p.get());
        std::copy_n(right.p.get(),nr,y.p.get());
        left.clear();
        right.clear();
        ntt_transform(x.p.get(),n,false,fuel,b.s);
        ntt_transform(y.p.get(),n,false,fuel,b.s);
        if(n>fuel)throw Limit{LimitReason::fuel};
        fuel-=n;
        b.s.ntt_work+=n;
        for(U i=0;i<n;++i)x[i]=C(U(x[i])*y[i]%ntt_prime);
        y.clear();
        ntt_transform(x.p.get(),n,true,fuel,b.s);
        ++b.s.ntt_merges;
        out.reserve(size);
        for(U i=0;i<size;++i)out[i]=x[i]!=0;
        return size;
    };
    Array<C> out(b);
    U size=product(product,a,out);
    return t<size && out[t];
}

template<bool Profile=false>
inline bool solve(Input weights,U target,ExecutionMode mode,Budget& budget,U switch_at=~U(0)){
    if(mode==ExecutionMode::schedule&&switch_at==~U(0))switch_at=weights.size()/2;
    if(!target) return true;
    U reachable=0;
    for(U weight:weights) if(weight<=target){
        if(weight==target) return true;
        reachable+=std::min(weight,target-reachable);
    }
    if(reachable<target) return false;
    auto scan=[&](auto& state,Input tail){
        for(U index=0;index<tail.size();++index){
            U weight=tail[index];
            if(!weight || weight>target) continue;
            ++budget.s.steps;
            if constexpr(std::is_same_v<std::remove_reference_t<decltype(state)>,Bits>){
                if(state.step(weight)) return true;
            }else if(state.advance(weight,tail.subspan(index))) return true;
        }
        return false;
    };
    if(mode==ExecutionMode::ntt)return polynomial_ntt(weights,target,budget);
    if(mode==ExecutionMode::sparse){
        List<U> sparse_states(budget,target);
        return scan(sparse_states,weights);
    }
    if(mode==ExecutionMode::mitm)return mitm_sorted(weights,target,budget);
    if(mode==ExecutionMode::quarter)return quarter_mitm(weights,target,budget);
    if(mode==ExecutionMode::blocks){
        Blocks blocks(budget,target);
        for(U weight:weights)if(weight && weight<=target){
            ++budget.s.steps;
            if(blocks.step(weight))return true;
        }
        return false;
    }
    Bits bits(budget,target,mode==ExecutionMode::grow);
    if((mode==ExecutionMode::static_ || mode==ExecutionMode::direct) && !weights.empty()){
        bool use_bitmap=weights.front()>1 && (target/64+1)/256<weights.size();
        mode=use_bitmap?ExecutionMode::dense:(mode==ExecutionMode::static_
            ?ExecutionMode::runs:ExecutionMode::threshold);
    }
    if(mode==ExecutionMode::dense || mode==ExecutionMode::grow){
        bits.init();
        return scan(bits,weights);
    }
    if(mode!=ExecutionMode::runs && mode!=ExecutionMode::schedule && budget.fits(target/64+1,8) &&
        budget.cap-budget.s.live-8*(target/64+1)<sizeof(Run)){
        bits.init();
        return scan(bits,weights);
    }
    List<Run> runs(budget,target);
    if(mode==ExecutionMode::runs) return scan(runs,weights);
    Policy policy;
    for(U index=0;index<weights.size();++index){
        U weight=weights[index];
        if(!weight || weight>target) continue;
        Clock::time_point start;
        if constexpr(Profile) start=Clock::now();
        bool should_switch=policy.select(mode,runs,weights.subspan(index),index,switch_at);
        if constexpr(Profile) budget.s.controller+=elapsed(start);
        if(should_switch){
            if constexpr(Profile) start=Clock::now();
            try {
                paint(bits,runs);
            }
            catch(Limit&){
                return runs.finish(weights.subspan(index));
            }
            catch(std::bad_alloc&){
                return runs.finish(weights.subspan(index));
            }
            if constexpr(Profile) budget.s.conversion+=elapsed(start);
            ++budget.s.switches;
            return scan(bits,weights.subspan(index));
        }
        ++budget.s.steps;
        if(runs.advance(weight,weights.subspan(index))) return true;
    }
    return false;
}
template<bool Profile=false>
inline bool solve(Input weights,U target,Mode mode,Budget& budget,U force=~U(0)){
    return solve<Profile>(weights,target,parse_mode(mode),budget,force);
}
}
