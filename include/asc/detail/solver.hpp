#pragma once
namespace asc {
inline int discover_coordinates(U* a,U& n,U& t,Budget& b){
    while(n && a[n-1]>t)--n;
    if(n<32 || n>4096 || t<(U(1)<<36))return -1;
    Input in{a,static_cast<std::size_t>(n)};
    U B=0;
    for(U i=0;i<4;++i)B=std::gcd(B,a[i]);
    if(B<65536)return -1;
    std::array<U,coordinate_limit-1> scales{};
    scales[0]=B;
    U ns=1;
    CoordinatePlan best{};
    while(ns<scales.size()){
        U g=0,count=0;
        for(U x:in){
            for(U i=0;i<ns;++i)x%=scales[i];
            if(x){
                g=std::gcd(g,x);
                if(++count==4)break;
            }
        }
        if(count<4 || g<16 || g>=scales[ns-1])break;
        scales[ns++]=g;
        if(ns<3)continue;
        CoordinatePlan p;
        int c=coordinate_plan(in,t,{scales.data(),static_cast<std::size_t>(ns)},p);
        ++b.s.coordinate_plans;
        if(c==0){
            ++b.s.coordinate_rejections;
            return 0;
        }
        if(!p.count)continue;
        U words=p.span/64+1;
        if(p.count>1 && (!b.fits(words,8)||n>b.work_limit/words))continue;
        if(!best.count || p.span<best.span)best=p;
    }
    if(!best.count)return -1;
    if(best.count>1)return coordinate_execute(in,t,best,b);
    for(U i=0;i<n;++i)a[i]=best.encode(a[i]);
    std::sort(a,a+n);
    t=best.span;
    ++b.s.coordinate_transforms;
    return -1;
}
// Implicit decision DAG: exact key (prefix length, remaining target).
// Only completely disproved nodes are cached.
inline int residue_dag(Input a,U t,Stats& z,U fuel=120000){
    if(!t)return 1;
    if(a.size()>128){
        z.limit_reason=LimitReason::item_limit;
        return -1;
    }
    std::array<U,128> v{};
    U n=0;
    for(U x:a)if(x && x<=t){
        if(x==t)return 1;
        v[n++]=x;
    }
    std::sort(v.begin(),v.begin()+n);
    std::array<U,129> sum{},g{},r64{},r63{};
    r64[0]=r63[0]=1;
    for(U i=0;i<n;++i){
        U x=v[i];
        sum[i+1]=sum[i]+std::min(x,t-sum[i]);
        g[i+1]=std::gcd(g[i],x);
        r64[i+1]=r64[i]|std::rotl(r64[i],int(x%64));
        r63[i+1]=r63[i]|rotate_mod(r63[i],x%63,63);
    }
    struct Entry{
        U target=0,level=0;
    };
    std::array<Entry,1024> memo{};
    ++z.dag_calls;
    auto visit=[&](auto&& self,U i,U rem)->int{
        if(!rem)return 1;
        if(!i || rem>sum[i] || rem%g[i])return 0;
        if(!(r64[i]&(U(1)<<(rem%64))) || !(r63[i]&(U(1)<<(rem%63)))){
            ++z.dag_cuts;
            return 0;
        }
        if(!fuel){
            z.limit_reason=LimitReason::fuel;
            return -1;
        }
        --fuel;
        ++z.dag_nodes;
        U h=(rem^(rem>>31))*0x9e3779b97f4a7c15ULL ^ i*0xbf58476d1ce4e5b9ULL;
        auto& e=memo[h&(memo.size()-1)];
        if(e.level==i && e.target==rem){
            ++z.dag_hits;
            return 0;
        }
        U x=v[i-1];
        if(x<=rem){
            int c=self(self,i-1,rem-x);
            if(c!=0)return c;
        }
        int c=self(self,i-1,rem);
        if(c==0)e={rem,i};
        return c;
    };
    int c=visit(visit,n,t);
    if(c>=0)++z.dag_certificates;
    return c;
}

template<bool Profile=false>
inline bool reduced_solve(Input in,U t,Mode m,Budget& b,const Preflight* pf=nullptr){
    auto& z=b.s;
    Clock::time_point start;
    if constexpr(Profile)start=Clock::now();
    auto done=[&](){
        if constexpr(Profile)z.pre+=elapsed(start);
    };
    if(!t){
        done();
        return true;
    }
    U n=0,reach=0;
    if(pf){
        n=pf->n;
        reach=pf->reach;
    }
    else for(U x:in)if(x && x<=t){
        if(x==t){
            done();
            return true;
        }
        ++n;
        reach+=std::min(t-reach,x);
    }
    if(reach<t){
        done();
        return false;
    }
    Array<U> work(b);
    work.reserve(n);
    U j=0;
    for(U x:in)if(x && x<=t)work[j++]=x;
    U* p=work.p.get();
    if(!std::is_sorted(p,p+n))std::sort(p,p+n);
    if(m=="auto"){
        if(t>=(U(1)<<20) && n>=16){
            int c=small_cardinality({p,static_cast<std::size_t>(n)},t,z);
            if(c>=0){
                done();
                return c!=0;
            }
        }
        int cert=congruence_peel(p,n,t,z);
        if(cert>=0){
            done();
            return cert!=0;
        }
        cert=force_suffix(p,n,t,z);
        if(cert>=0){
            done();
            return cert!=0;
        }
    }
    if(m=="auto"){
        int c=discover_join({p,static_cast<std::size_t>(n)},t,b);
        if(c>=0){
            done();
            return c!=0;
        }
        for(int pass=0;pass<3;++pass){
            U prior=t;
            c=plan_digits(p,n,t,b);
            if(c>=0){
                done();
                return c!=0;
            }
            if(t>=prior)break;
        }
        if(t>=(U(1)<<30)){
            c=discover_hierarchy(p,n,t,b);
            if(c>=0){
                done();
                return c!=0;
            }
        }
        if(t>=(U(1)<<36)){
            c=discover_coordinates(p,n,t,b);
            if(c>=0){
                done();
                return c!=0;
            }
        }
    }
    Window w{p,n,t,t,z};
    int cert=w.reduce(m);
    if(cert>=0){
        done();
        return cert!=0;
    }
    if(m=="auto" && w.lo==w.hi && w.n){
        // Compose reductions only on exact targets, with strict progress.
        for(int pass=0;pass<6 && w.lo==w.hi && w.n && w.hi>=(U(1)<<20);++pass){
            U before=w.hi,n0=w.n;
            cert=radix(w.a,w.n,w.hi,z);
            if(cert>=0){
                done();
                return cert!=0;
            }
            if(w.hi==before){
                cert=affine(w.a,w.n,w.hi,z);
                if(cert>=0){
                    done();
                    return cert!=0;
                }
            }
            if(w.hi==before && w.n<=256 && w.n>=8){
                for(U mod:{U(64),U(63),U(61)}){
                    cert=modular_peel(w.a,w.n,w.hi,z,mod);
                    if(cert>=0){
                        done();
                        return cert!=0;
                    }
                    if(w.n!=n0)break;
                }
            }
            if(w.hi==before && w.n==n0){
                cert=gcd_propagate(w.a,w.n,w.hi,z);
                if(cert>=0){
                    done();
                    return cert!=0;
                }
            }
            if(w.hi==before && w.n==n0)break;
            ++z.recursive_passes;
            w.lo=w.hi;
            cert=w.reduce(m);
            if(cert>=0){
                done();
                return cert!=0;
            }
        }
        if(w.lo==w.hi && w.hi>=(U(1)<<20) && w.n>=8){
            cert=small_cardinality({w.a,static_cast<std::size_t>(w.n)},w.hi,z);
            if(cert>=0){
                done();
                return cert!=0;
            }
        }
    }
    if(m=="auto" && w.lo==w.hi && w.n){
        Input exact{w.a,static_cast<std::size_t>(w.n)};
        int c=quick_wide(exact,w.hi,z);
        if(c>=0){
            done();
            return c!=0;
        }
        c=search_portfolio(exact,w.hi,b);
        if(c>=0){
            done();
            return c!=0;
        }
    }
    if(m=="auto")w.n=group_duplicates(w.a,w.n,w.hi,z);
    Input a=w.expand(p);
    // Historical v2 empirical threshold; not a trained model.
    constexpr U legacy_dense_target_per_item=1389;
    if(m=="trained")m=t/in.size()<=legacy_dense_target_per_item?"dense":"runs";
    z.span=w.hi;
    z.reduced=a.size();
    done();
    bool automatic=m=="auto";
    if(automatic)m=backend(a,w.hi,b);
    if(m=="noshift" || m=="basic" || m=="nooffset" || m=="noband")m="local";
    if(!automatic)return solve<Profile>(a,w.hi,m,b);
    try{
        return solve<Profile>(a,w.hi,m,b);
    }
    catch(const Limit&){
    }catch(const std::bad_alloc&){
    }
    // All backend state is reclaimed before retry; retain the exact reduced
    // instance. A failed sparse representation is not a negative decision.
    ++z.backend_retries;
    try{
        return solve<Profile>(a,w.hi,m=="mitm"?"local":"blocks",b);
    }
    catch(const Limit&){
    }catch(const std::bad_alloc&){
    }
    if(m!="quarter" && a.size()>=16 && a.size()<=44){
        try{
            return quarter_mitm(a,w.hi,b);
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
    }
    if(w.hi>=(U(1)<<20) && a.size()>=8 && a.size()<=256){
        for(U mod:{U(127),U(251)}){
            int c=residue_bounds(a,w.hi,mod,z);
            if(c>=0)return c!=0;
        }
    }
    int pc=search_portfolio(a,w.hi,b,true);
    if(pc>=0)return pc!=0;
    if(a.size()>=16 && a.size()<=128){
        int c=residue_dag(a,w.hi,z,30000);
        if(c>=0)return c!=0;
    }
    int fallback=bounded_search(a,w.hi,z);
    if(fallback>=0)return fallback!=0;
    throw Limit{};
}
inline bool valid(Mode m){
    return m=="bdd" || m=="super" || m=="compile" || m=="dag" || m=="ntt" || m=="quarter" || m
        =="mitm" || m=="blocks" || m=="grow" || m=="trained" || m=="noshift" || m=="auto" || m
        =="threshold" || m=="dense" || m=="runs" ||
    m=="sparse" || m=="local" || m=="direct" || m=="static" ||
    m=="basic" || m=="nooffset" || m=="noband" || m=="full" ||
    m=="credit" || m=="free" || m=="nomargin" || m=="predict" || m=="adaptive" || m=="schedule";
}
template<bool Profile=false>
inline Answer evaluate_impl(Input a,U t,U cap,Mode m,Stats& z,SolverLimits limits){
    z={};
    if(!valid(m))return Answer::invalid;
    // Historical predict was exactly the default adaptive policy. Keep it as a documented alias.
    if(m=="predict")m="adaptive";
    Budget b{cap,z,limits.work_limit};
    if(m=="bdd"){
        if(!t)return Answer::yes;
        DecisionIndex index(cap,limits.symbolic);
        bool ok=index.build(a);
        z.peak=index.peak_heap();
        z.limit_reason=index.limit_reason();
        return ok?index.query(t):Answer::resource;
    }
    if(m=="super"){
        if(!t)return Answer::yes;
        SuperIndex index(cap,limits);
        bool ok=index.build(a);
        z.peak=index.peak_heap();
        z.limit_reason=index.limit_reason();
        return ok?index.query(t):Answer::resource;
    }
    if(m=="compile"){
        if(!t)return Answer::yes;
        ++z.compiled_calls;
        CompiledIndex index(cap,limits.work_limit);
        bool ok=index.build(a);
        z.peak=index.peak_heap();
        z.compiled_factors=index.factors();
        if(!ok){
            z.limit_reason=index.limit_reason();
            return Answer::resource;
        }
        auto r=index.query(t);
        if(r!=Answer::resource)++z.compiled_certificates;
        return r;
    }
    if(m=="dag"){
        int c=residue_dag(a,t,z);
        return c<0?Answer::resource:c?Answer::yes:Answer::no;
    }
    try{
        try{
            if(m=="auto"){
                if(t>=8192 && a.size()>=32){
                    int c=small_alphabet(a,t);
                    if(c>=0){
                        ++z.count_certificates;
                        return c?Answer::yes:Answer::no;
                    }
                }
                if(t<64){
                    ++z.fast_paths;
                    U d=1,goal=U(1)<<t;
                    if(d&goal)return Answer::yes;
                    for(U x:a)if(x && x<=t){
                        ++z.steps;
                        d|=d<<x;
                        if(d&goal)return Answer::yes;
                    }
                    return Answer::no;
                }
                // Avoid a full input scan when a short, diverse prefix can
                // already reach a small target. The exact DP continues if needed.
                if(t<8192 && a.size()>=16 && b.fits(t/64+1,8)){
                    U r=0,g=0;
                    for(U x:a.first(8))if(x && x<=t){
                        r+=std::min(x,t-r);
                        if(g!=1)g=std::gcd(g,x);
                    }
                    if(r==t && g==1){
                        ++z.fast_paths;
                        Bits bits(b,t);
                        bits.init();
                        for(U x:a)if(x && x<=t){
                            ++z.steps;
                            if(bits.step(x))return Answer::yes;
                        }
                        return Answer::no;
                    }
                }
                Clock::time_point start;
                if constexpr(Profile)start=Clock::now();
                Preflight p=inspect(a,t);
                if constexpr(Profile)z.pre+=elapsed(start);
                if(p.cert>=0)return p.cert?Answer::yes:Answer::no;
                if(t>=(U(1)<<20) && p.n<=256 && !residue64(a,t)){
                    ++z.residue_rejections;
                    return Answer::no;
                }
                if(p.n>=64 && t>=(U(1)<<30) && !b.fits(p.n,8)){
                    int c=quick_wide(a,t,z);
                    if(c>=0)return c?Answer::yes:Answer::no;
                }
                U words=t/64+1;
                // Direct execution wins when the target is cheap and no
                // strong compression signal is visible. Preserve input order.
                if(p.g==1 && b.fits(words,8) &&
                    (words<=128 || (words<=256 && p.small>1 && p.large-p.small>=p.small && words/p.n
                        <=8))){
                    ++z.fast_paths;
                    Bits bits(b,t);
                    bits.init();
                    for(U x:a)if(x && x<=t){
                        ++z.steps;
                        if(bits.step(x))return Answer::yes;
                    }
                    return Answer::no;
                }
                // Bounded speculation only when the entire bitmap is small.
                // Skip clustered/GCD instances that favor exact reduction.
                if(p.g==1 && p.large-p.small>=p.small && words<=1024 && b.fits(words,8)){
                    // A probe cannot reach the target before its prefix sum
                    // does. Gate the probe on a short, cheap prefix bound.
                    U prefix=0,work=0;
                    for(U x:a.first(std::min<std::size_t>(a.size(),8)))if(x && x<=t){
                        work+=1+std::min(prefix,t-x)/64;
                        prefix+=std::min(x,t-prefix);
                        if(prefix==t)break;
                    }
                    if(prefix==t && work<=2048){
                        int hit=probe(a,t,b);
                        if(hit>=0){
                            ++z.fast_paths;
                            return hit?Answer::yes:Answer::no;
                        }
                    }
                }
                return reduced_solve<Profile>(a,t,m,b,&p)?Answer::yes:Answer::no;
            }
            return reduced_solve<Profile>(a,t,m,b)?Answer::yes:Answer::no;
        }
        catch(const Limit& e){
            if(e.reason!=LimitReason::unspecified)z.limit_reason=e.reason;
        }catch(const std::bad_alloc&){
            z.limit_reason=LimitReason::memory;
        }
        // Reclaim the sort buffer and use the exact original path.
        ++z.retries;
        Mode retry=(m=="ntt" || m=="dense" || m=="runs" || m=="sparse" || m=="blocks" || m=="grow"
            || m=="mitm" || m=="quarter")?m:"threshold";
        try{
            return solve<Profile>(a,t,retry,b)?Answer::yes:Answer::no;
        }
        catch(const Limit& e){
            if(e.reason!=LimitReason::unspecified)z.limit_reason=e.reason;
        }catch(const std::bad_alloc&){
            z.limit_reason=LimitReason::memory;
        }
        // If even the original representation does not fit, attempt a
        // bounded exact search without dynamic storage, only in auto mode.
        if(m=="auto"){
            if(t>=(U(1)<<20) && a.size()>=8 && a.size()<=256){
                for(U mod:{U(127),U(251)}){
                    int c=residue_bounds(a,t,mod,z);
                    if(c>=0)return c?Answer::yes:Answer::no;
                }
            }
            int c=bounded_search(a,t,z);
            if(c>=0)return c?Answer::yes:Answer::no;
            c=search_portfolio(a,t,b,true);
            if(c>=0)return c?Answer::yes:Answer::no;
            if(a.size()>=16 && t>=(U(1)<<20))for(U mod:{U(509),U(1021),U(4093)}){
                c=wide_residue(a,t,mod,z);
                if(c>=0)return c?Answer::yes:Answer::no;
            }
        }
        if(m=="auto" && a.size()>=16 && a.size()<=128){
            int c=residue_dag(a,t,z,30000);
            if(c>=0)return c?Answer::yes:Answer::no;
        }
        if(m=="auto" && a.size()>=16 && t>=(U(1)<<36)){
            ++z.compiled_calls;
            FactorIndex index(cap);
            bool ok=index.build(a,nullptr,limits.work_limit);
            z.peak=std::max(z.peak,index.peak_heap());
            if(ok){
                ++z.compiled_certificates;
                z.compiled_factors=index.factors();
                return index.query(t);
            }
        }
        return Answer::resource;
    }catch(const Limit& e){
        if(e.reason!=LimitReason::unspecified)z.limit_reason=e.reason;
        return Answer::resource;
    }
    catch(const std::bad_alloc&){
        z.limit_reason=LimitReason::memory;
        return Answer::resource;
    }
}
template<bool Profile=false>
inline Answer evaluate(Input a,U t,U cap,Mode m,Stats& z,SolverLimits limits){
    auto result=evaluate_impl<Profile>(a,t,cap,m,z,limits);
    if(result!=Answer::resource)z.limit_reason=LimitReason::none;
    else if(z.limit_reason==LimitReason::none)z.limit_reason=LimitReason::unspecified;
    return result;
}
template<bool Profile=false>
inline Answer evaluate(Input a,U t,U cap,Mode m,Stats& z){
    return evaluate<Profile>(a,t,cap,m,z,SolverLimits{});
}
inline Answer decide_coordinates(Input a,U t,Input scales,U cap,Stats& z,SolverLimits limits){
    z={};
    if(!t)return Answer::yes;
    if(a.size()>4096){
        z.limit_reason=LimitReason::item_limit;
        return Answer::resource;
    }
    Budget b{cap,z,limits.work_limit};
    CoordinatePlan p;
    try{
        ++z.coordinate_plans;
        int c=coordinate_plan(a,t,scales,p);
        if(c==0){
            ++z.coordinate_rejections;
            return Answer::no;
        }
        c=coordinate_execute(a,t,p,b);
        return c<0?Answer::resource:c?Answer::yes:Answer::no;
    }catch(const Limit& e){
        z.limit_reason=e.reason;
        return Answer::resource;
    }catch(const std::bad_alloc&){
        z.limit_reason=LimitReason::memory;
        return Answer::resource;
    }
}
inline Answer decide_coordinates(Input a,U t,Input scales,U cap,Stats& z){
    return decide_coordinates(a,t,scales,cap,z,SolverLimits{});
}
inline Answer decide(Input a,U t,U cap,Mode m,SolverLimits limits){
    Stats stats;
    return evaluate(a,t,cap,m,stats,limits);
}
inline Answer decide(Input a,U t,U cap=64ULL<<20,Mode m="auto"){
    Stats stats;
    return evaluate(a,t,cap,m,stats);
}
}
