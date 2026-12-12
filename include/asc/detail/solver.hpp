#pragma once
namespace asc {
inline int discover_coordinates(U* a,U& n,U& t,Budget& b){
    while(n && a[n-1]>t)--n;
    if(n<32 || n>4096 || t<detail::coordinate_target)return -1;
    Input in{a,static_cast<std::size_t>(n)};
    U B=0;
    for(U i=0;i<4;++i)B=std::gcd(B,a[i]);
    if(B<detail::minimum_scale)return -1;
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
inline bool reduced_solve(Input weights,U target,ExecutionMode mode,Budget& budget,
    const Preflight* preflight=nullptr){
    auto& stats=budget.s;
    Clock::time_point start;
    if constexpr(Profile)start=Clock::now();
    auto record_preprocessing=[&](){
        if constexpr(Profile)stats.pre+=elapsed(start);
    };
    if(!target){
        record_preprocessing();
        return true;
    }
    U usable_count=0,reachable=0;
    if(preflight){
        usable_count=preflight->n;
        reachable=preflight->reach;
    }
    else for(U weight:weights)if(weight && weight<=target){
        if(weight==target){
            record_preprocessing();
            return true;
        }
        ++usable_count;
        reachable+=std::min(target-reachable,weight);
    }
    if(reachable<target){
        record_preprocessing();
        return false;
    }
    Array<U> work(budget);
    work.reserve(usable_count);
    U write_index=0;
    for(U weight:weights)if(weight && weight<=target)work[write_index++]=weight;
    U* sorted_weights=work.p.get();
    if(!std::is_sorted(sorted_weights,sorted_weights+usable_count))std::sort(sorted_weights,
        sorted_weights+usable_count);
    if(mode==ExecutionMode::auto_){
        if(target>=detail::structured_target && usable_count>=16){
            int candidate=small_cardinality({sorted_weights,static_cast<std::size_t>(usable_count)},
                target,stats);
            if(candidate>=0){
                record_preprocessing();
                return candidate!=0;
            }
        }
        int certificate=congruence_peel(sorted_weights,usable_count,target,stats);
        if(certificate>=0){
            record_preprocessing();
            return certificate!=0;
        }
        certificate=force_suffix(sorted_weights,usable_count,target,stats);
        if(certificate>=0){
            record_preprocessing();
            return certificate!=0;
        }
    }
    if(mode==ExecutionMode::auto_){
        int candidate=discover_join({sorted_weights,static_cast<std::size_t>(usable_count)},target,
            budget);
        if(candidate>=0){
            record_preprocessing();
            return candidate!=0;
        }
        for(int pass=0;pass<3;++pass){
            U prior=target;
            candidate=plan_digits(sorted_weights,usable_count,target,budget);
            if(candidate>=0){
                record_preprocessing();
                return candidate!=0;
            }
            if(target>=prior)break;
        }
        if(target>=detail::wide_target){
            candidate=discover_hierarchy(sorted_weights,usable_count,target,budget);
            if(candidate>=0){
                record_preprocessing();
                return candidate!=0;
            }
        }
        if(target>=detail::coordinate_target){
            candidate=discover_coordinates(sorted_weights,usable_count,target,budget);
            if(candidate>=0){
                record_preprocessing();
                return candidate!=0;
            }
        }
    }
    Window window{sorted_weights,usable_count,target,target,stats};
    int certificate=window.reduce(mode);
    if(certificate>=0){
        record_preprocessing();
        return certificate!=0;
    }
    if(mode==ExecutionMode::auto_ && window.lo==window.hi && window.n){
        // Compose reductions only on exact targets, with strict progress.
        for(int pass=0;pass<6 && window.lo==window.hi && window.n && window.hi
            >=detail::structured_target;++pass){
            U previous_target=window.hi,previous_count=window.n;
            certificate=radix(window.a,window.n,window.hi,stats);
            if(certificate>=0){
                record_preprocessing();
                return certificate!=0;
            }
            if(window.hi==previous_target){
                certificate=affine(window.a,window.n,window.hi,stats);
                if(certificate>=0){
                    record_preprocessing();
                    return certificate!=0;
                }
            }
            if(window.hi==previous_target && window.n<=256 && window.n>=8){
                for(U mod:{U(64),U(63),U(61)}){
                    certificate=modular_peel(window.a,window.n,window.hi,stats,mod);
                    if(certificate>=0){
                        record_preprocessing();
                        return certificate!=0;
                    }
                    if(window.n!=previous_count)break;
                }
            }
            if(window.hi==previous_target && window.n==previous_count){
                certificate=gcd_propagate(window.a,window.n,window.hi,stats);
                if(certificate>=0){
                    record_preprocessing();
                    return certificate!=0;
                }
            }
            if(window.hi==previous_target && window.n==previous_count)break;
            ++stats.recursive_passes;
            window.lo=window.hi;
            certificate=window.reduce(mode);
            if(certificate>=0){
                record_preprocessing();
                return certificate!=0;
            }
        }
        if(window.lo==window.hi && window.hi>=detail::structured_target && window.n>=8){
            certificate=small_cardinality({window.a,static_cast<std::size_t>(window.n)},window.hi,
                stats);
            if(certificate>=0){
                record_preprocessing();
                return certificate!=0;
            }
        }
    }
    if(mode==ExecutionMode::auto_ && window.lo==window.hi && window.n){
        Input exact{window.a,static_cast<std::size_t>(window.n)};
        int candidate=quick_wide(exact,window.hi,stats);
        if(candidate>=0){
            record_preprocessing();
            return candidate!=0;
        }
        candidate=search_portfolio(exact,window.hi,budget);
        if(candidate>=0){
            record_preprocessing();
            return candidate!=0;
        }
    }
    if(mode==ExecutionMode::auto_)window.n=group_duplicates(window.a,window.n,window.hi,stats);
    Input reduced_weights=window.expand(sorted_weights);
    // Historical v2 empirical threshold; not a trained model.
    constexpr U legacy_dense_target_per_item=1389;
    if(mode==ExecutionMode::trained)mode=target/weights.size()<=legacy_dense_target_per_item
        ?ExecutionMode::dense:ExecutionMode::runs;
    stats.span=window.hi;
    stats.reduced=reduced_weights.size();
    record_preprocessing();
    bool automatic=mode==ExecutionMode::auto_;
    if(automatic)mode=select_backend(reduced_weights,window.hi,budget);
    if(mode==ExecutionMode::noshift || mode==ExecutionMode::basic || mode==ExecutionMode::nooffset
        || mode==ExecutionMode::noband)mode=ExecutionMode::local;
    if(!automatic)return solve<Profile>(reduced_weights,window.hi,mode,budget);
    try{
        return solve<Profile>(reduced_weights,window.hi,mode,budget);
    }
    catch(const Limit&){
    }catch(const std::bad_alloc&){
    }
    // All backend state is reclaimed before retry; retain the exact reduced
    // instance. A failed sparse representation is not a negative decision.
    ++stats.backend_retries;
    try{
        return solve<Profile>(reduced_weights,window.hi,
            mode==ExecutionMode::mitm?ExecutionMode::local:ExecutionMode::blocks,budget);
    }
    catch(const Limit&){
    }catch(const std::bad_alloc&){
    }
    if(mode!=ExecutionMode::quarter && reduced_weights.size()>=16 && reduced_weights.size()<=44){
        try{
            return quarter_mitm(reduced_weights,window.hi,budget);
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
    }
    if(window.hi>=detail::structured_target && reduced_weights.size()>=8 && reduced_weights.size()
        <=256){
        for(U mod:{U(127),U(251)}){
            int candidate=residue_bounds(reduced_weights,window.hi,mod,stats);
            if(candidate>=0)return candidate!=0;
        }
    }
    int portfolio_result=search_portfolio(reduced_weights,window.hi,budget,true);
    if(portfolio_result>=0)return portfolio_result!=0;
    if(reduced_weights.size()>=16 && reduced_weights.size()<=128){
        int candidate=residue_dag(reduced_weights,window.hi,stats,30000);
        if(candidate>=0)return candidate!=0;
    }
    int fallback=bounded_search(reduced_weights,window.hi,stats);
    if(fallback>=0)return fallback!=0;
    throw Limit{};
}
inline constexpr bool valid(ExecutionMode mode) noexcept {
    return static_cast<unsigned>(mode)<static_cast<unsigned>(ExecutionMode::invalid);
}
inline constexpr bool valid(Mode mode) noexcept {
    return valid(parse_mode(mode));
}
template<bool Profile=false>
inline Answer evaluate_impl(Input weights,U target,U cap,ExecutionMode mode,Stats& stats,
    SolverLimits limits){
    stats={};
    if(!valid(mode))return Answer::invalid;
    // Historical predict was exactly the default adaptive policy. Keep it as a documented alias.
    if(mode==ExecutionMode::predict)mode=ExecutionMode::adaptive;
    Budget budget{cap,stats,limits.work_limit};
    if(mode==ExecutionMode::bdd){
        if(!target)return Answer::yes;
        DecisionIndex index(cap,limits.symbolic);
        bool ok=index.build(weights);
        stats.peak=index.peak_heap();
        stats.limit_reason=index.limit_reason();
        return ok?index.query(target):Answer::resource;
    }
    if(mode==ExecutionMode::super){
        if(!target)return Answer::yes;
        SuperIndex index(cap,limits);
        bool ok=index.build(weights);
        stats.peak=index.peak_heap();
        stats.limit_reason=index.limit_reason();
        return ok?index.query(target):Answer::resource;
    }
    if(mode==ExecutionMode::compile){
        if(!target)return Answer::yes;
        ++stats.compiled_calls;
        CompiledIndex index(cap,limits.work_limit);
        bool ok=index.build(weights);
        stats.peak=index.peak_heap();
        stats.compiled_factors=index.factors();
        if(!ok){
            stats.limit_reason=index.limit_reason();
            return Answer::resource;
        }
        auto reachable=index.query(target);
        if(reachable!=Answer::resource)++stats.compiled_certificates;
        return reachable;
    }
    if(mode==ExecutionMode::dag){
        int certificate=residue_dag(weights,target,stats);
        return certificate<0?Answer::resource:certificate?Answer::yes:Answer::no;
    }
    try{
        try{
            if(mode==ExecutionMode::auto_){
                if(target>=detail::small_target && weights.size()>=32){
                    int certificate=small_alphabet(weights,target);
                    if(certificate>=0){
                        ++stats.count_certificates;
                        return certificate?Answer::yes:Answer::no;
                    }
                }
                if(target<64){
                    ++stats.fast_paths;
                    U d=1,goal=U(1)<<target;
                    if(d&goal)return Answer::yes;
                    for(U weight:weights)if(weight && weight<=target){
                        ++stats.steps;
                        d|=d<<weight;
                        if(d&goal)return Answer::yes;
                    }
                    return Answer::no;
                }
                // Avoid a full input scan when a short, diverse prefix can
                // already reach a small target. The exact DP continues if needed.
                if(target<detail::small_target && weights.size()>=16 && budget.fits(target/64+1,8)){
                    U reachable=0,divisor=0;
                    for(U weight:weights.first(8))if(weight && weight<=target){
                        reachable+=std::min(weight,target-reachable);
                        if(divisor!=1)divisor=std::gcd(divisor,weight);
                    }
                    if(reachable==target && divisor==1){
                        ++stats.fast_paths;
                        Bits bits(budget,target);
                        bits.init();
                        for(U weight:weights)if(weight && weight<=target){
                            ++stats.steps;
                            if(bits.step(weight))return Answer::yes;
                        }
                        return Answer::no;
                    }
                }
                Clock::time_point start;
                if constexpr(Profile)start=Clock::now();
                Preflight preflight=inspect(weights,target);
                if constexpr(Profile)stats.pre+=elapsed(start);
                if(preflight.cert>=0)return preflight.cert?Answer::yes:Answer::no;
                if(target>=detail::structured_target && preflight.n<=256 && !residue64(weights,
                    target)){
                    ++stats.residue_rejections;
                    return Answer::no;
                }
                if(preflight.n>=64 && target>=detail::wide_target && !budget.fits(preflight.n,8)){
                    int certificate=quick_wide(weights,target,stats);
                    if(certificate>=0)return certificate?Answer::yes:Answer::no;
                }
                U words=target/64+1;
                // Direct execution wins when the target is cheap and no
                // strong compression signal is visible. Preserve input order.
                if(preflight.g==1 && budget.fits(words,8) &&
                    (words<=128 || (words<=256 && preflight.small>1 && preflight.large
                        -preflight.small>=preflight.small && words/preflight.n
                        <=8))){
                    ++stats.fast_paths;
                    Bits bits(budget,target);
                    bits.init();
                    for(U weight:weights)if(weight && weight<=target){
                        ++stats.steps;
                        if(bits.step(weight))return Answer::yes;
                    }
                    return Answer::no;
                }
                // Bounded speculation only when the entire bitmap is small.
                // Skip clustered/GCD instances that favor exact reduction.
                if(preflight.g==1 && preflight.large-preflight.small>=preflight.small && words
                    <=1024 && budget.fits(words,8)){
                    // A probe cannot reach the target before its prefix sum
                    // does. Gate the probe on a short, cheap prefix bound.
                    U prefix=0,work=0;
                    for(U weight:weights.first(std::min<std::size_t>(weights.size(),
                        8)))if(weight && weight<=target){
                        work+=1+std::min(prefix,target-weight)/64;
                        prefix+=std::min(weight,target-prefix);
                        if(prefix==target)break;
                    }
                    if(prefix==target && work<=2048){
                        int hit=probe(weights,target,budget);
                        if(hit>=0){
                            ++stats.fast_paths;
                            return hit?Answer::yes:Answer::no;
                        }
                    }
                }
                return reduced_solve<Profile>(weights,target,mode,budget,
                    &preflight)?Answer::yes:Answer::no;
            }
            return reduced_solve<Profile>(weights,target,mode,budget)?Answer::yes:Answer::no;
        }
        catch(const Limit& e){
            if(e.reason!=LimitReason::unspecified)stats.limit_reason=e.reason;
        }catch(const std::bad_alloc&){
            stats.limit_reason=LimitReason::memory;
        }
        // Reclaim the sort buffer and use the exact original path.
        ++stats.retries;
        ExecutionMode retry=(mode==ExecutionMode::ntt || mode==ExecutionMode::dense || mode
            ==ExecutionMode::runs || mode==ExecutionMode::sparse || mode==ExecutionMode::blocks
            || mode==ExecutionMode::grow
            || mode==ExecutionMode::mitm || mode==ExecutionMode::quarter)
                ?mode:ExecutionMode::threshold;
        try{
            return solve<Profile>(weights,target,retry,budget)?Answer::yes:Answer::no;
        }
        catch(const Limit& e){
            if(e.reason!=LimitReason::unspecified)stats.limit_reason=e.reason;
        }catch(const std::bad_alloc&){
            stats.limit_reason=LimitReason::memory;
        }
        // If even the original representation does not fit, attempt weights
        // bounded exact search without dynamic storage, only in auto mode.
        if(mode==ExecutionMode::auto_){
            if(target>=detail::structured_target && weights.size()>=8 && weights.size()<=256){
                for(U mod:{U(127),U(251)}){
                    int certificate=residue_bounds(weights,target,mod,stats);
                    if(certificate>=0)return certificate?Answer::yes:Answer::no;
                }
            }
            int certificate=bounded_search(weights,target,stats);
            if(certificate>=0)return certificate?Answer::yes:Answer::no;
            certificate=search_portfolio(weights,target,budget,true);
            if(certificate>=0)return certificate?Answer::yes:Answer::no;
            if(weights.size()>=16 && target>=detail::structured_target)for(U mod:{U(509),U(1021),
                U(4093)}){
                certificate=wide_residue(weights,target,mod,stats);
                if(certificate>=0)return certificate?Answer::yes:Answer::no;
            }
        }
        if(mode==ExecutionMode::auto_ && weights.size()>=16 && weights.size()<=128){
            int certificate=residue_dag(weights,target,stats,30000);
            if(certificate>=0)return certificate?Answer::yes:Answer::no;
        }
        if(mode==ExecutionMode::auto_ && weights.size()>=16 && target>=detail::coordinate_target){
            ++stats.compiled_calls;
            FactorIndex index(cap);
            bool ok=index.build(weights,nullptr,limits.work_limit);
            stats.peak=std::max(stats.peak,index.peak_heap());
            if(ok){
                ++stats.compiled_certificates;
                stats.compiled_factors=index.factors();
                return index.query(target);
            }
        }
        return Answer::resource;
    }catch(const Limit& e){
        if(e.reason!=LimitReason::unspecified)stats.limit_reason=e.reason;
        return Answer::resource;
    }
    catch(const std::bad_alloc&){
        stats.limit_reason=LimitReason::memory;
        return Answer::resource;
    }
}
template<bool Profile=false>
inline Answer evaluate(Input a,U t,U cap,ExecutionMode m,Stats& z,SolverLimits limits){
    auto result=evaluate_impl<Profile>(a,t,cap,m,z,limits);
    if(result!=Answer::resource)z.limit_reason=LimitReason::none;
    else if(z.limit_reason==LimitReason::none)z.limit_reason=LimitReason::unspecified;
    return result;
}
template<bool Profile=false>
inline Answer evaluate(Input a,U t,U cap,ExecutionMode m,Stats& z){
    return evaluate<Profile>(a,t,cap,m,z,SolverLimits{});
}
// Source-compatible string entry points parse once; internal dispatch is typed.
template<bool Profile=false>
inline Answer evaluate_impl(Input weights,U target,U cap,Mode mode,Stats& stats,
    SolverLimits limits){
    return evaluate_impl<Profile>(weights,target,cap,parse_mode(mode),stats,limits);
}
template<bool Profile=false>
inline Answer evaluate(Input weights,U target,U cap,Mode mode,Stats& stats,SolverLimits limits){
    return evaluate<Profile>(weights,target,cap,parse_mode(mode),stats,limits);
}
template<bool Profile=false>
inline Answer evaluate(Input weights,U target,U cap,Mode mode,Stats& stats){
    return evaluate<Profile>(weights,target,cap,parse_mode(mode),stats);
}
template<bool Profile=false>
inline bool reduced_solve(Input weights,U target,Mode mode,Budget& budget,
    const Preflight* preflight=nullptr){
    return reduced_solve<Profile>(weights,target,parse_mode(mode),budget,preflight);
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
inline Answer decide(Input a,U t,U cap,ExecutionMode m,SolverLimits limits){
    Stats stats;
    return evaluate(a,t,cap,m,stats,limits);
}
inline Answer decide(Input a,U t,U cap,ExecutionMode m){
    Stats stats;
    return evaluate(a,t,cap,m,stats);
}
inline Answer decide(Input weights,U target,U cap,Mode mode,SolverLimits limits){
    return decide(weights,target,cap,parse_mode(mode),limits);
}
inline Answer decide(Input weights,U target,U cap=64ULL<<20,Mode mode="auto"){
    return decide(weights,target,cap,parse_mode(mode));
}
}
