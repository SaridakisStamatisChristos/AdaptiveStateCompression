#pragma once
#include <numeric>
#include <initializer_list>
#include <array>
#include <bit>
#include <algorithm>
#include <new>
#include <utility>
#include <type_traits>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <span>
#include <stdexcept>
#include <chrono>
#include <string_view>
#include <limits>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <system_error>
namespace asc {
// ASC v15.0: exact, budgeted adaptive subset sum. C++20.
using Word=std::uint64_t;
using U=Word; // compatibility alias used by the original implementation
using Input=std::span<const U>;
// Legacy spelling retained for source compatibility; new code uses ExecutionMode.
using Mode=std::string_view;
enum class ExecutionMode : std::uint8_t {
    auto_, trained, noshift, threshold, dense, runs, sparse, local,
    direct, static_, basic, nooffset, noband, full, credit, free,
    nomargin, predict, mitm, blocks, grow, quarter, ntt, dag,
    bdd, compile, super, adaptive, schedule,
    invalid
};
// One canonical mapping for every historical mode; unknown text stays invalid.
inline constexpr ExecutionMode parse_mode(Mode name) noexcept {
    if(name=="auto")return ExecutionMode::auto_;
    if(name=="trained")return ExecutionMode::trained;
    if(name=="noshift")return ExecutionMode::noshift;
    if(name=="threshold")return ExecutionMode::threshold;
    if(name=="dense")return ExecutionMode::dense;
    if(name=="runs")return ExecutionMode::runs;
    if(name=="sparse")return ExecutionMode::sparse;
    if(name=="local")return ExecutionMode::local;
    if(name=="direct")return ExecutionMode::direct;
    if(name=="static")return ExecutionMode::static_;
    if(name=="basic")return ExecutionMode::basic;
    if(name=="nooffset")return ExecutionMode::nooffset;
    if(name=="noband")return ExecutionMode::noband;
    if(name=="full")return ExecutionMode::full;
    if(name=="credit")return ExecutionMode::credit;
    if(name=="free")return ExecutionMode::free;
    if(name=="nomargin")return ExecutionMode::nomargin;
    if(name=="predict")return ExecutionMode::predict;
    if(name=="mitm")return ExecutionMode::mitm;
    if(name=="blocks")return ExecutionMode::blocks;
    if(name=="grow")return ExecutionMode::grow;
    if(name=="quarter")return ExecutionMode::quarter;
    if(name=="ntt")return ExecutionMode::ntt;
    if(name=="dag")return ExecutionMode::dag;
    if(name=="bdd")return ExecutionMode::bdd;
    if(name=="compile")return ExecutionMode::compile;
    if(name=="super")return ExecutionMode::super;
    if(name=="adaptive")return ExecutionMode::adaptive;
    if(name=="schedule")return ExecutionMode::schedule;
    return ExecutionMode::invalid;
}
inline constexpr Mode mode_name(ExecutionMode mode) noexcept {
    switch(mode){
    case ExecutionMode::auto_:return "auto";
    case ExecutionMode::trained:return "trained";
    case ExecutionMode::noshift:return "noshift";
    case ExecutionMode::threshold:return "threshold";
    case ExecutionMode::dense:return "dense";
    case ExecutionMode::runs:return "runs";
    case ExecutionMode::sparse:return "sparse";
    case ExecutionMode::local:return "local";
    case ExecutionMode::direct:return "direct";
    case ExecutionMode::static_:return "static";
    case ExecutionMode::basic:return "basic";
    case ExecutionMode::nooffset:return "nooffset";
    case ExecutionMode::noband:return "noband";
    case ExecutionMode::full:return "full";
    case ExecutionMode::credit:return "credit";
    case ExecutionMode::free:return "free";
    case ExecutionMode::nomargin:return "nomargin";
    case ExecutionMode::predict:return "predict";
    case ExecutionMode::mitm:return "mitm";
    case ExecutionMode::blocks:return "blocks";
    case ExecutionMode::grow:return "grow";
    case ExecutionMode::quarter:return "quarter";
    case ExecutionMode::ntt:return "ntt";
    case ExecutionMode::dag:return "dag";
    case ExecutionMode::bdd:return "bdd";
    case ExecutionMode::compile:return "compile";
    case ExecutionMode::super:return "super";
    case ExecutionMode::adaptive:return "adaptive";
    case ExecutionMode::schedule:return "schedule";
    default:return {};
    }
}
namespace detail {
    // Historical profitability gates, not mathematical correctness conditions.
    // These values intentionally preserve v15 dispatch and work budgets.
    inline constexpr U small_target=8192;       // cheap bitmap/prefix regime
    inline constexpr U structured_target=U(1)<<20; // try arithmetic reductions
    inline constexpr U wide_target=U(1)<<30;    // expensive hierarchical analysis
    inline constexpr U coordinate_target=U(1)<<36; // deepest coordinate discovery
    inline constexpr U minimum_scale=65536;     // avoid low-payoff scale candidates
    inline constexpr U triple_scan_limit=4097;  // bounded three-count enumeration
    inline constexpr U count_scan_limit=8192;   // bounded multi-count enumeration
    inline constexpr U quotient_span_limit=U(1)<<20; // quotient DP storage gate
}
inline constexpr std::string_view version="15.0.0";
enum class Answer { no, yes, resource, invalid };
struct Run { U lo,hi; };
enum class LimitReason {
    none, memory, fuel, item_limit, work_limit, node_limit, unspecified
};
inline constexpr LimitReason failure_reason(LimitReason r) noexcept {
    return r==LimitReason::none?LimitReason::unspecified:r;
}
struct Limit {
    LimitReason reason=LimitReason::unspecified;
};
inline constexpr U default_work_limit=4000000;
// Pair memo keys reserve up to 27 bits per ID; actual capacity is budgeted.
inline constexpr U max_symbolic_nodes=U(1)<<27;
struct SymbolicLimits {
    U max_items=4096, max_nodes=262144;
    constexpr U effective_max_nodes()const noexcept{
        return std::min(max_nodes,max_symbolic_nodes);
    }
    constexpr bool node_limit_clamped()const noexcept{
        return max_nodes>max_symbolic_nodes;
    }
};
struct SolverLimits {
    U work_limit=default_work_limit;
    SymbolicLimits symbolic{};
};
struct Stats {
    U live=0, peak=0, steps=0, switches=0, controller=0, conversion=0;
    U pre=0, absorbed=0, offsets=0, span=0, reduced=0, retries=0;
    U count_certificates=0, congruence_peels=0, congruence_rejections=0, radix_compressions=0,
        radix_rejections=0, duplicate_items=0, forced_items=0, residue_rejections=0, sorted_mitm=0;
    U affine_compressions=0, affine_rejections=0, modular_forced=0, modular_rejections=0,
        cardinality_certificates=0, recursive_passes=0, bounded_nodes=0, bounded_certificates=0;
    U quarter_calls=0, quarter_pops=0, join_certificates=0, join_steps=0;
    U digit_plans=0, digit_transforms=0, digit_certificates=0, digit_steps=0, digit_rejections=0,
        residue_bound_certificates=0, residue_bound_steps=0, gcd_choice_forced=0,
        gcd_choice_rejections=0;
    U group_calls=0, group_nodes=0, group_memo_hits=0, group_band_hits=0, group_certificates=0,
        wide_residue_steps=0, wide_residue_certificates=0, portfolio_attempts=0, ntt_calls=0,
        ntt_merges=0, ntt_work=0;
    U hierarchy_plans=0,hierarchy_transforms=0,hierarchy_certificates=0,hierarchy_rejections=0,
        hierarchy_steps=0;
    U coordinate_plans=0,coordinate_transforms=0,coordinate_certificates=0,coordinate_rejections=0,
        coordinate_steps=0;
    U compiled_calls=0,compiled_certificates=0,compiled_factors=0;
    U dag_calls=0,dag_nodes=0,dag_hits=0,dag_cuts=0,dag_certificates=0;
    LimitReason limit_reason=LimitReason::none;
    U fast_paths=0, speculative_steps=0, mitm_calls=0, block_steps=0, growths=0, backend_retries=0;
    // Grouped reporting snapshots; no additional stored counters or layout changes.
    struct ExecutionMetrics {
        U live;
        U peak;
        U steps;
        U switches;
        U controller;
        U conversion;
        U fast_paths;
        U speculative_steps;
        U mitm_calls;
        U block_steps;
        U growths;
        U backend_retries;
    };
    constexpr ExecutionMetrics execution_metrics() const noexcept {
        return {
            live, peak, steps, switches, controller, conversion, fast_paths, speculative_steps,
            mitm_calls, block_steps, growths, backend_retries
        };
    }
    struct ReductionMetrics {
        U pre;
        U absorbed;
        U offsets;
        U span;
        U reduced;
        U retries;
        U count_certificates;
        U congruence_peels;
        U congruence_rejections;
        U radix_compressions;
        U radix_rejections;
        U duplicate_items;
        U forced_items;
        U residue_rejections;
        U sorted_mitm;
        U affine_compressions;
        U affine_rejections;
        U modular_forced;
        U modular_rejections;
        U cardinality_certificates;
        U recursive_passes;
        U bounded_nodes;
        U bounded_certificates;
    };
    constexpr ReductionMetrics reduction_metrics() const noexcept {
        return {
            pre, absorbed, offsets, span, reduced, retries, count_certificates,
            congruence_peels, congruence_rejections, radix_compressions, radix_rejections,
            duplicate_items, forced_items, residue_rejections, sorted_mitm, affine_compressions,
            affine_rejections, modular_forced, modular_rejections, cardinality_certificates,
            recursive_passes, bounded_nodes, bounded_certificates
        };
    }
    struct PlanningMetrics {
        U quarter_calls;
        U quarter_pops;
        U join_certificates;
        U join_steps;
        U digit_plans;
        U digit_transforms;
        U digit_certificates;
        U digit_steps;
        U digit_rejections;
        U residue_bound_certificates;
        U residue_bound_steps;
        U gcd_choice_forced;
        U gcd_choice_rejections;
        U hierarchy_plans;
        U hierarchy_transforms;
        U hierarchy_certificates;
        U hierarchy_rejections;
        U hierarchy_steps;
        U coordinate_plans;
        U coordinate_transforms;
        U coordinate_certificates;
        U coordinate_rejections;
        U coordinate_steps;
    };
    constexpr PlanningMetrics planning_metrics() const noexcept {
        return {
            quarter_calls, quarter_pops, join_certificates, join_steps, digit_plans,
            digit_transforms, digit_certificates, digit_steps, digit_rejections,
            residue_bound_certificates, residue_bound_steps, gcd_choice_forced,
            gcd_choice_rejections, hierarchy_plans, hierarchy_transforms,
            hierarchy_certificates, hierarchy_rejections, hierarchy_steps, coordinate_plans,
            coordinate_transforms, coordinate_certificates, coordinate_rejections,
            coordinate_steps
        };
    }
    struct SearchMetrics {
        U group_calls;
        U group_nodes;
        U group_memo_hits;
        U group_band_hits;
        U group_certificates;
        U wide_residue_steps;
        U wide_residue_certificates;
        U portfolio_attempts;
        U ntt_calls;
        U ntt_merges;
        U ntt_work;
        U compiled_calls;
        U compiled_certificates;
        U compiled_factors;
        U dag_calls;
        U dag_nodes;
        U dag_hits;
        U dag_cuts;
        U dag_certificates;
    };
    constexpr SearchMetrics search_metrics() const noexcept {
        return {
            group_calls, group_nodes, group_memo_hits, group_band_hits, group_certificates,
            wide_residue_steps, wide_residue_certificates, portfolio_attempts, ntt_calls,
            ntt_merges, ntt_work, compiled_calls, compiled_certificates, compiled_factors,
            dag_calls, dag_nodes, dag_hits, dag_cuts, dag_certificates
        };
    }
};
struct Budget {
    U cap;
    Stats& s;
    U work_limit=default_work_limit;
    bool fits(U n,U stride) const {
        return stride!=0 && s.live<=cap && n<=(cap-s.live)/stride && n
            <=std::numeric_limits<std::ptrdiff_t>::max()/stride;
    }
};
template<class T> struct Array {
    Budget& b;
    std::unique_ptr<T[]> p;
    U capacity=0;
    explicit Array(Budget& budget):b(budget){
    }
    void clear(){
        p.reset();
        b.s.live-=capacity*sizeof(T);
        capacity=0;
    }
    ~Array(){
        clear();
    }
    void reserve(U n){
        if(capacity>=n) return;
        clear();
        // discardable scratch only
        if(!b.fits(n,sizeof(T))) {
            b.s.limit_reason=LimitReason::memory;
            throw Limit{LimitReason::memory};
        }
        try {
            p.reset(new T[n]);
        } catch(const std::bad_alloc&) {
            b.s.limit_reason=LimitReason::memory;
            throw;
        }
        capacity=n;
        b.s.live+=n*sizeof(T);
        b.s.peak=std::max(b.s.peak,b.s.live);
    }
    T& operator[](U i){
        return p[i];
    }
    void swap(Array& q){
        p.swap(q.p);
        std::swap(capacity,q.capacity);
    }
};
// Small buffers avoid allocation overhead on ordinary workloads, but large
// inputs use budgeted heap rather than a fixed 32 KiB stack array.
struct SortedScratch {
    std::array<U,64> small{};
    Array<U> large;
    U* data_=nullptr;
    SortedScratch(Budget& budget,U n):large(budget){
        if(n<=small.size())data_=small.data();
        else {
            large.reserve(n);
            data_=large.p.get();
        }
    }
    U* data()const{
        return data_;
    }
    U& operator[](U i){
        return data_[i];
    }
};
struct Bits {
    Array<U> d;
    U t,hi=0;
    bool growing=false;
    Bits(Budget& b,U target,bool grow=false):d(b),t(target),growing(grow){
    }
    void init(){
        d.reserve(growing?1:t/64+1);
        std::fill_n(d.p.get(),d.capacity,0);
        d[0]=1;
    }
    void grow_to(U words){
        if(words<=d.capacity)return;
        U want=std::min(t/64+1,std::max(words,2*d.capacity));
        if(!d.b.fits(want,sizeof(U)))want=words;
        Array<U> next(d.b);
        next.reserve(want);
        std::copy_n(d.p.get(),d.capacity,next.p.get());
        std::fill(next.p.get()+d.capacity,next.p.get()+want,0);
        d.swap(next);
        ++d.b.s.growths;
    }
    bool step(U x){
        U newhi=hi+std::min(x,t-hi);
        if(growing)grow_to(newhi/64+1);
        U q=x/64,r=x%64,last=std::min(hi,t-x)/64;
        for(U j=last+1;j--;){
            U v=d[j];
            if(r && j+q+1<d.capacity) d[j+q+1]|=v>>(64-r);
            d[j+q]|=v<<r;
        }
        hi=newhi;
        if(hi<t)return false;
        d[t/64]&=~U(0)>>(63-t%64);
        return (d[t/64]>>(t%64))&1;
    }
};
inline U left(U a){
    return a;
}
inline U right(U a){
    return a;
}
inline U left(Run a){
    return a.lo;
}
inline U right(Run a){
    return a.hi;
}
template<class T> struct List {
    Array<T> a,tmp;
    U n=1,t;
    List(Budget& b,U target):a(b),tmp(b),t(target){
        a.reserve(1);
        a[0]=T{};
    }
    // If a merge cannot allocate, decide directly when this hit is
    // sufficient or when all subsequent items are identities.
    bool finish(Input tail) {
        U key=t-tail.front();
        auto end=a.p.get()+n;
        auto it=std::lower_bound(a.p.get(),end,key,
            [](T v,U k){
            return right(v)<k;
        });
        if(it!=end && left(*it)<=key) return true;
        for(U x:tail.subspan(1)) if(x && x<=t) throw Limit{};
        return false;
    }
    bool advance(U x,Input tail){
        try {
            return step(x);
        }
        catch(Limit&){
            return finish(tail);
        }
        catch(std::bad_alloc&){
            return finish(tail);
        }
    }
    bool step(U x){
        if constexpr(std::is_same_v<T,Run>){
            if(n==1 && x<=a[0].hi+1){
                if(x>=t-a[0].hi) return true;
                a[0].hi+=x;
                return false;
            }
        }
        tmp.reserve(2*n);
        U i=0,j=0,m=0;
        while(i<n || (j<n && left(a[j])<=t-x)){
            bool shift=i==n || (j<n && left(a[j])<=t-x && left(a[j])+x<left(a[i]));
            T v=shift?a[j++]:a[i++];
            U l=left(v),h=right(v);
            if(shift){
                l+=x;
                h=std::min(h,t-x)+x;
            }
            if(h==t) return true;
            if constexpr(std::is_same_v<T,U>){
                if(!m || tmp[m-1]!=l) tmp[m++]=l;
            }
            else {
                if(m && l<=tmp[m-1].hi+1) tmp[m-1].hi=std::max(tmp[m-1].hi,h);
                else tmp[m++]={l,h};
            }
        }
        a.swap(tmp);
        n=m;
        return false;
    }
};
// Word-sparse representation: each block stores exactly 64 reachable states.
// Three monotone streams (original, shifted low, shifted high) are OR-merged.
struct Block {
    U index=0, mask=0;
};
struct Blocks {
    Array<Block> a,tmp;
    U n=1,t;
    Blocks(Budget& b,U target):a(b),tmp(b),t(target){
        a.reserve(1);
        a[0]={0,1};
    }
    bool contains(U x){
        auto end=a.p.get()+n;
        auto it=std::lower_bound(a.p.get(),end,x/64,[](Block v,U k){
            return v.index<k;
        });
        return it!=end && it->index==x/64 && ((it->mask>>(x%64))&1);
    }
    bool step(U x){
        if(contains(t-x))return true;
        U maxword=t/64,q=x/64,r=x%64;
        tmp.reserve(std::min(maxword+1,n*(r?3:2)));
        U i=0,j=0,k=r?0:n,m=0;
        constexpr U end=~U(0);
        for(;;){
            U u=i<n?a[i].index:end;
            U v=j<n?a[j].index+q:end;
            U w=k<n?a[k].index+q+1:end;
            U id=std::min({u,v,w});
            if(id>maxword)break;
            U mask=0;
            if(u==id)mask|=a[i++].mask;
            if(v==id)mask|=a[j++].mask<<r;
            if(w==id)mask|=a[k++].mask>>(64-r);
            if(id==maxword)mask&=~U(0)>>(63-t%64);
            if(mask)tmp[m++]={id,mask};
        }
        a.swap(tmp);
        n=m;
        ++a.b.s.block_steps;
        return false;
    }
};
// Meet-in-the-middle: one half stored, other half streamed. All sums are
// clipped before addition, so no unsigned wraparound. n <= 42 by contract.
inline bool mitm(Input in,U t,Budget& b){
    std::array<U,42> a{};
    U n=0;
    for(U x:in)if(x && x<=t){
        if(x==t)return true;
        if(n==a.size())throw Limit{LimitReason::item_limit};
        a[n++]=x;
    }
    U k=n/2, count=1;
    Array<U> sums(b);
    sums.reserve(U(1)<<k);
    sums[0]=0;
    ++b.s.mitm_calls;
    for(U i=0;i<k;++i){
        U old=count;
        for(U j=0;j<old;++j)if(a[i]<=t-sums[j])sums[count++]=sums[j]+a[i];
    }
    std::sort(sums.p.get(),sums.p.get()+count);
    auto visit=[&](auto&& self,U i,U rem)->bool{
        if(!rem)return true;
        if(i==n)return std::binary_search(sums.p.get(),sums.p.get()+count,rem);
        return (a[i]<=rem && self(self,i+1,rem-a[i])) || self(self,i+1,rem);
    };
    return visit(visit,k,t);
}
// Sorted half-sums by linear merges, deduplicated and clipped. The
// two sorted halves can be joined in linear time rather than binary searching.
inline bool mitm_sorted(Input in,U t,Budget& b){
    std::array<U,42> a{};
    U n=0;
    for(U x:in)if(x && x<=t){
        if(x==t)return true;
        if(n==a.size())throw Limit{LimitReason::item_limit};
        a[n++]=x;
    }
    U k=n/2, l=n-k, leftcap=U(1)<<k,rightcap=U(1)<<l;
    if(n<12 || !b.fits(leftcap+2*rightcap,8))return mitm(in,t,b);
    Array<U> left(b),right(b),scratch(b);
    left.reserve(leftcap);
    right.reserve(rightcap);
    scratch.reserve(rightcap);
    auto generate=[&](Array<U>& out,U from,U to){
        U count=1;
        out[0]=0;
        for(U i=from;i<to;++i){
            U x=a[i],j=0,k0=0,m=0;
            while(j<count || (k0<count && out[k0]<=t-x)){
                bool shifted=j==count || (k0<count && out[k0]<=t-x && out[k0]+x<out[j]);
                U v=shifted?out[k0++]+x:out[j++];
                if(!m || scratch[m-1]!=v)scratch[m++]=v;
            }
            // Scratch and output may have unequal capacities: copy only when
            // swapping would leave scratch too small for the other half.
            std::copy_n(scratch.p.get(),m,out.p.get());
            count=m;
        }
        return count;
    };
    ++b.s.mitm_calls;
    ++b.s.sorted_mitm;
    U nl=generate(left,0,k),nr=generate(right,k,n),i=0,j=nr;
    while(i<nl && j){
        U need=t-left[i],v=right[j-1];
        if(v==need)return true;
        if(v>need)--j;
        else ++i;
    }
    return false;
}
// Four-list MITM: monotone Cartesian-product rows merged lazily.
inline bool quarter_mitm(Input in,U t,Budget& b,U limit){
    if(!t)return true;
    std::array<U,48> a{};
    U n=0;
    for(U x:in)if(x && x<=t){
        if(x==t)return true;
        if(n==a.size())throw Limit{LimitReason::item_limit};
        a[n++]=x;
    }
    std::array<U,5> cut{0,n/4,n/2,3*n/4,n};
    Array<U> A(b),B(b),C(b),D(b);
    auto generate=[&](Array<U>& out,U from,U to){
        out.reserve(U(1)<<(to-from));
        U count=1;
        out[0]=0;
        for(U i=from;i<to;++i){
            U old=count;
            for(U j=0;j<old;++j)if(a[i]<=t-out[j])out[count++]=out[j]+a[i];
        }
        std::sort(out.p.get(),out.p.get()+count);
        return U(std::unique(out.p.get(),out.p.get()+count)-out.p.get());
    };
    U na=generate(A,cut[0],cut[1]),nb=generate(B,cut[1],cut[2]);
    U nc=generate(C,cut[2],cut[3]),nd=generate(D,cut[3],cut[4]);
    struct Node{
        U sum;
        std::uint32_t row,col;
    };
    Array<Node> low(b),high(b);
    low.reserve(na);
    high.reserve(nc);
    auto mincmp=[](const Node& x,const Node& y){
        return x.sum>y.sum;
    };
    auto maxcmp=[](const Node& x,const Node& y){
        return x.sum<y.sum;
    };
    U nl=0,nh=0;
    for(U i=0;i<na;++i)low[nl++]={A[i]+B[0],static_cast<std::uint32_t>(i),0};
    for(U i=0;i<nc;++i){
        U j=U(std::upper_bound(D.p.get(),D.p.get()+nd,t-C[i])-D.p.get());
        if(j)high[nh++]={C[i]+D[j-1],static_cast<std::uint32_t>(i),static_cast<std::uint32_t>(j-1)};
    }
    std::make_heap(low.p.get(),low.p.get()+nl,mincmp);
    std::make_heap(high.p.get(),high.p.get()+nh,maxcmp);
    // The replacement root only moves down, so a single sift is enough.
    auto replace_root=[](Array<Node>& h,U& size,Node v,bool keep,auto cmp){
        if(!keep){
            --size;
            if(!size)return;
            v=h[size];
        }
        U i=0;
        while(2*i+1<size){
            U j=2*i+1;
            if(j+1<size && cmp(h[j],h[j+1]))++j;
            if(!cmp(v,h[j]))break;
            h[i]=h[j];
            i=j;
        }
        h[i]=v;
    };
    ++b.s.quarter_calls;
    while(nl && nh){
        U x=low[0].sum,y=high[0].sum;
        if(x==t-y)return true;
        if(!limit)throw Limit{LimitReason::work_limit};
        --limit;
        ++b.s.quarter_pops;
        if(x<t-y){
            Node v=low[0];
            bool keep=++v.col<nb && B[v.col]<=t-A[v.row];
            if(keep)v.sum=A[v.row]+B[v.col];
            replace_root(low,nl,v,keep,mincmp);
        }else{
            Node v=high[0];
            bool keep=v.col!=0;
            if(keep){
                --v.col;
                v.sum=C[v.row]+D[v.col];
            }
            replace_root(high,nh,v,keep,maxcmp);
        }
    }
    return false;
}
inline bool quarter_mitm(Input in,U t,Budget& b){
    return quarter_mitm(in,t,b,b.work_limit);
}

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
struct Window {
    U* a;
    U n,lo,hi;
    Stats& stats;
    void trim(){
        while(n && !*a){
            ++a;
            --n;
        }
        while(n && a[n-1]>hi)--n;
    }
    // Return 1 or 0 for a certificate, -1 if more work is needed.
    int offset(bool shift){
        U k=0,small=0;
        while(k<n && a[k]<=hi-small)small+=a[k++];
        if(small>=lo)return 1;
        if(!k || k==n)return 0;
        U large=0;
        for(U j=1;j<k;++j){
            if(a[n-j]>=lo-large)return -1;
            // count may not be unique
            large+=a[n-j];
        }
        if(a[n-k]<lo-large)return 0;
        U d=std::min({a[0],lo-large-1,a[k]-(hi-small)-1});
        if(d && shift){
            for(U i=0;i<n;++i)a[i]-=d;
            // k*d <= small < lo, so the product and subtraction fit.
            lo-=k*d;
            hi-=k*d;
            ++stats.offsets;
        }
        return -1;
    }
    int reduce(ExecutionMode m){
        U total=0;
        bool overflow=false;
        for(U i=0;i<n;++i){
            if(a[i]>~U(0)-total){
                overflow=true;
                break;
            }
            total+=a[i];
        }
        if(!overflow){
            if(total<hi)return 0;
            lo=hi=std::min(hi,total-hi);
        }
        if(!hi)return 1;
        for(int pass=0;pass<4;++pass){
            trim();
            if(!n)return 0;
            if(m!=ExecutionMode::basic && m!=ExecutionMode::noband){
                while(n && *a<=hi-lo+1){
                    if(*a>=lo)return 1;
                    lo-=*a++;
                    --n;
                    ++stats.absorbed;
                }
                if(!n)return 0;
            }
            U g=a[0];
            for(U i=1;i<n && g>1;++i)g=std::gcd(g,a[i]);
            if(g>1){
                lo=1+(lo-1)/g;
                hi/=g;
                if(lo>hi)return 0;
                for(U i=0;i<n;++i)a[i]/=g;
            }
            if(m==ExecutionMode::basic)break;
            U prior=stats.offsets;
            if(m!=ExecutionMode::nooffset){
                int result=offset(m!=ExecutionMode::noshift);
                if(result>=0)return result;
            }
            if(prior==stats.offsets && g==1)break;
        }
        trim();
        if(!n)return 0;
        return -1;
    }
    int reduce(Mode mode){return reduce(parse_mode(mode));}
    Input expand(U* start){
        U* suffix=a;
        U width=hi-lo,covered=0;
        while(covered<width){
            U x=std::min(covered+1,width-covered);
            if(a==start)throw Limit{};
            *--a=x;
            ++n;
            covered+=x;
        }
        std::reverse(a,suffix);
        return {a,static_cast<std::size_t>(n)};
    }
};
// Auto preflight: no sorting, copying, or heap allocation. GCD work stops
// as soon as the divisor becomes one. Sum is saturated at the target.
struct Preflight {
    U n=0,reach=0,small=~U(0),large=0,g=0;
    int cert=-1;
};
inline Preflight inspect(Input a,U t){
    Preflight p;
    if(!t){
        p.cert=1;
        return p;
    }
    for(U x:a)if(x && x<=t){
        if(x==t){
            p.cert=1;
            return p;
        }
        ++p.n;
        p.reach+=std::min(x,t-p.reach);
        p.small=std::min(p.small,x);
        p.large=std::max(p.large,x);
        if(p.g!=1)p.g=std::gcd(p.g,x);
    }
    if(p.reach<t || (p.g && t%p.g))p.cert=0;
    return p;
}
// Finite work probe. A non-hit is never a negative certificate unless all
// usable items have been processed. The original input remains untouched.
inline int probe(Input a,U t,Budget& b,U limit=2048){
    Bits bits(b,t);
    bits.init();
    for(U x:a)if(x && x<=t){
        U cost=1+std::min(bits.hi,t-x)/64;
        if(cost>limit)return -1;
        limit-=cost;
        ++b.s.steps;
        ++b.s.speculative_steps;
        if(bits.step(x))return 1;
    }
    return 0;
}
inline ExecutionMode select_backend(Input a,U t,Budget& b){
    U words=t/64+1,n=a.size();
    if(n<=42 && n>=2 && b.fits(U(1)<<(n/2),8) &&
        (!b.fits(words,8) || static_cast<double>(words)*static_cast<double>(n)>16.0*static_cast<
            double>(U(1)<<((n+1)/2))))return ExecutionMode::mitm;
    if(n>=16 && n<=44 && !b.fits(words,8) && (n>42 || !b.fits(U(1)<<(n/2),
        8)) && b.fits(U(1)<<((n+3)/4),64))return ExecutionMode::quarter;
    if(b.fits(words,8) && words<=128)return ExecutionMode::dense;
    // Runs preserve contiguous ranges more compactly than blocks. Use local
    // run-to-dense switching by default; blocks remain an explicit backend.
    return ExecutionMode::local;
}
inline Mode backend(Input weights,U target,Budget& budget){
    return mode_name(select_backend(weights,target,budget));
}
// Portable modular product, with an optional native double-width fast path.
inline U mulmod(U a,U b,U m){
#if defined(__SIZEOF_INT128__) && !defined(ASC_NO_INT128)
    __extension__ typedef unsigned __int128 W;
    return U((W(a)*b)%m);
#else
    if(!a || !b)return 0;
    if(a<=~U(0)/b)return (a*b)%m;
    U r=0;
    a%=m;
    auto add=[m](U x,U y){
        return x>=m-y?x-(m-y):x+y;
    };
    while(b){
        if(b&1)r=add(r,a);
        b>>=1;
        if(b)a=add(a,a);
    }
    return r;
#endif
}
inline U invmod(U a,U m){
    // gcd(a,m)==1, m>1
    U r=m,v=a%m,x=0,y=1;
    while(v){
        U q=r/v,w=r%v,z=mulmod(q,y,m);
        U next=x>=z?x-z:m-(z-x);
        r=v;
        v=w;
        x=y;
        y=next;
    }
    return x;
}
struct TwoCounts {
    U A,B,g,cx,cy,inv;
    TwoCounts(U x,U y,U i,U j):A(x),B(y),g(std::gcd(x,y)),cx(i),cy(j),inv(0){
        A/=g;
        B/=g;
        if(B>1)inv=invmod(A,B);
    }
    bool hit(U t)const{
        if(t%g)return false;
        U T=t/g,hi=std::min(cx,T/A),lo=0;
        if(cy<=T/B){
            U diff=T-B*cy;
            if(diff)lo=1+(diff-1)/A;
        }
        if(lo>hi)return false;
        if(B==1)return true;
        U i0=mulmod(T%B,inv,B);
        if(i0>=lo)return i0<=hi;
        U rem=(lo-i0)%B,gap=rem?B-rem:0;
        return gap<=hi-lo;
    }
};
// A few distinct values: solve the bounded Diophantine equation directly,
// or enumerate one bounded count and solve the remaining two exactly.
inline int small_alphabet(Input a,U t){
    if(!t)return 1;
    std::array<U,6> v{},c{};
    U n=0;
    for(U x:a)if(x && x<=t){
        if(x==t)return 1;
        U i=0;
        while(i<n && v[i]!=x)++i;
        if(i==n){
            if(n==v.size())return -1;
            v[n++]=x;
        }
        ++c[i];
    }
    if(!n)return 0;
    if(n==1)return t%v[0]==0 && t/v[0]<=c[0];
    if(n==2)return TwoCounts(v[0],v[1],c[0],c[1]).hit(t);
    for(U i=0;i<n;++i)c[i]=std::min(c[i],t/v[i]);
    for(U i=0;i<n;++i)for(U j=i+1;j<n;++j)if(c[j]<c[i]){
        std::swap(c[i],c[j]);
        std::swap(v[i],v[j]);
    }
    U work=1,limit=n==3?detail::triple_scan_limit:detail::count_scan_limit;
    for(U i=0;i<n-2;++i){
        if(c[i]>=limit || c[i]+1>limit/work)return -1;
        work*=c[i]+1;
    }
    TwoCounts two(v[n-2],v[n-1],c[n-2],c[n-1]);
    auto visit=[&](auto&& self,U i,U rem)->bool{
        if(i==n-2)return two.hit(rem);
        U k=std::min(c[i],rem/v[i]);
        for(U j=0;;++j){
            if(self(self,i+1,rem))return true;
            if(j==k)break;
            rem-=v[i];
        }
        return false;
    };
    return visit(visit,0,t);

}
// Bounded grouped search. Only proven-negative subproblems are cached.
inline int grouped_search(Input in,U t,Budget& b,U limit=100000){
    if(!t)return 1;
    if(in.size()>4096 || !std::is_sorted(in.begin(),in.end()))return -1;
    std::array<U,129> v{},c{},sum{},g{};
    std::array<bool,129> complete{};
    U n=0;
    for(U x:in)if(x && x<=t){
        if(x==t)return 1;
        if(n && v[n]==x){
            ++c[n];
            continue;
        }
        if(n==128)return -1;
        v[++n]=x;
        c[n]=1;
    }
    if(!n)return 0;
    for(U i=1;i<=n;++i){
        U x=v[i];
        c[i]=std::min(c[i],t/x);
        U add=x*c[i];
        sum[i]=sum[i-1]+std::min(add,t-sum[i-1]);
        g[i]=std::gcd(g[i-1],x);
        complete[i]=i==1 || (complete[i-1] && g[i]==g[i-1] && (x<=sum[i-1] || x-sum[i-1]<=g[i]));
    }
    struct Entry{
        U rem=0,level=0;
    };
    std::array<Entry,256> local{};
    Array<Entry> cache(b);
    Entry* table=local.data();
    U slots=local.size();
    if(limit>4000 && n>8 && !complete[n] && sum[n]>=t && t%g[n]==0 && b.fits(4096,sizeof(Entry))){
        try{
            cache.reserve(4096);
            table=cache.p.get();
            slots=4096;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
    }
    ++b.s.group_calls;
    auto visit=[&](auto&& self,U i,U rem)->int{
        if(!rem)return 1;
        if(!i || rem>sum[i] || rem%g[i])return 0;
        if(complete[i]){
            ++b.s.group_band_hits;
            return 1;
        }
        if(i==2)return TwoCounts(v[1],v[2],c[1],c[2]).hit(rem);
        if(!limit)return -1;
        --limit;
        ++b.s.group_nodes;
        U h=(rem^(rem>>31))*0x9e3779b97f4a7c15ULL ^ i*0xbf58476d1ce4e5b9ULL;
        Entry& e=table[h&(slots-1)];
        if(e.level==i && e.rem==rem){
            ++b.s.group_memo_hits;
            return 0;
        }
        U x=v[i],lo=rem>sum[i-1]?1+(rem-sum[i-1]-1)/x:0,hi=std::min(c[i],rem/x);
        U d=std::gcd(x,g[i-1]),period=g[i-1]/d;
        if(lo<=hi && rem%d==0){
            U first=lo;
            if(period>1){
                U r=mulmod((rem/d)%period,invmod(x/d,period),period),lr=lo%period;
                U gap=r>=lr?r-lr:period-(lr-r);
                if(gap>hi-lo){
                    e={rem,i};
                    return 0;
                }
                first+=gap;
            }
            U k=first+((hi-first)/period)*period;
            for(;;){
                int result=self(self,i-1,rem-k*x);
                if(result!=0)return result;
                if(k==first)break;
                if(!limit)return -1;
                --limit;
                ++b.s.group_nodes;
                k-=period;
            }
        }
        e={rem,i};
        return 0;
    };
    int r=visit(visit,n,t);
    if(r>=0)++b.s.group_certificates;
    return r;
}
// Larger cyclic exact reachability filter; missing residue is a proof.
inline int wide_residue(Input a,U t,U mod,Stats& z){
    if(mod<2 || mod>4096 || a.size()>4096)return -1;
    if(!t)return 1;
    U words=(mod+63)/64,goal=t%mod;
    if(!goal)return -1;
    std::array<U,64> bits{},next{};
    bits[0]=1;
    auto shift=[&](U s,bool left){
        U q=s/64,r=s%64;
        for(U j=0;j<words;++j){
            U x=bits[j];
            if(!x)continue;
            if(left){
                if(j+q<words)next[j+q]|=x<<r;
                if(r && j+q+1<words)next[j+q+1]|=x>>(64-r);
            }
            else {
                if(j>=q)next[j-q]|=x>>r;
                if(r && j>q)next[j-q-1]|=x<<(64-r);
            }
        }
    };
    for(U x:a)if(x && x<=t){
        if(x==t)return 1;
        U r=x%mod;
        if(!r)continue;
        next=bits;
        shift(r,true);
        shift(mod-r,false);
        if(mod%64)next[words-1]&=(U(1)<<(mod%64))-1;
        bits=next;
        ++z.wide_residue_steps;
        if((bits[goal/64]>>(goal%64))&1)return -1;
    }
    ++z.wide_residue_certificates;
    return 0;
}
// Only run an early wide sieve when sampled weights exhibit a narrow
// residue distribution. The full cyclic scan, never the sample, certifies.
inline int quick_wide(Input a,U t,Stats& z){
    if(a.size()<64 || a.size()>4096 || t<detail::wide_target)return -1;
    for(U m:{U(509),U(1021),U(4093)}){
        bool promising=true;
        for(U i:{U(0),U(1),U(2),U(a.size()/2),U(a.size()-1)}){
            U r=a[i]%m;
            if(std::min(r,m-r)>m/16){
                promising=false;
                break;
            }
        }
        if(promising){
            int c=wide_residue(a,t,m,z);
            if(c>=0)return c;
        }
    }
    return -1;
}
inline int search_portfolio(Input a,U t,Budget& b,bool late=false){
    if(a.size()<16 || a.size()>4096 || t<detail::structured_target || !std::is_sorted(a.begin(),
        a.end()))return -1;
    U n=a.size(),distinct=1,total=0;
    bool gap=false;
    if(!late && n<43 && a.front() && a.back()/a.front()<16)return -1;
    for(U i=0;i<n;++i){
        U x=a[i];
        if(i){
            distinct+=x!=a[i-1];
            gap|=i>=8 && x>total;
        }
        total+=std::min(x,t-total);
    }
    if(late){
        for(U m:{U(509),U(1021),U(4093)}){
            ++b.s.portfolio_attempts;
            int c=wide_residue(a,t,m,b.s);
            if(c>=0)return c;
        }
    }
    if(distinct<=128 && (late || gap || b.s.hierarchy_transforms || (n>=64 && distinct<=n/3))){
        ++b.s.portfolio_attempts;
        int c=grouped_search(a,t,b,late?50000:4000);
        if(c>=0)return c;
    }
    return -1;
}

// A small exceptional set outside a common modulus can be eliminated
// if exactly one subset of it is compatible with the target residue.
// A candidate modulus is only a hint; the full divisibility scan is proof.
inline int congruence_peel(U* a,U& n,U& t,Stats& z){
    if(n<8 || t<detail::structured_target)return -1;
    for(int pass=0;pass<4 && n>=8;++pass){
        U g1=a[0],g2=a[n-1];
        for(U i=1;i<4;++i){
            g1=std::gcd(g1,a[i]);
            g2=std::gcd(g2,a[n-1-i]);
        }
        bool changed=false;
        for(U g:{g1,g2}){
            if(g<=1)continue;
            std::array<U,8> ix{};
            U k=0;
            for(U i=0;i<n;++i)if(a[i]%g){
                if(k==ix.size()){
                    ++k;
                    break;
                }
                ix[k++]=i;
            }
            if(!k || k>ix.size())continue;
            U r=t%g,match=0,hits=0;
            if(k==1){
                U x=a[ix[0]];
                if(!r)hits=1;
                else if(r==x%g && x<=t){
                    hits=1;
                    match=x;
                }
            }
            else {
                auto visit=[&](auto&& self,U i,U sum)->void{
                    if(hits>1)return;
                    if(i==k){
                        if(sum%g==r){
                            ++hits;
                            match=sum;
                        }
                        return;
                    }
                    self(self,i+1,sum);
                    U x=a[ix[i]];
                    if(x<=t-sum)self(self,i+1,sum+x);
                };
                visit(visit,0,0);
            }
            if(!hits){
                ++z.congruence_rejections;
                return 0;
            }
            if(hits>1)continue;
            // Exactly one compatible subset: subtract its sum, discard all
            // exceptional items (both chosen and excluded), retain multiples.
            t-=match;
            U out=0;
            for(U i=0;i<n;++i)if(a[i]%g==0)a[out++]=a[i];
            n=out;
            z.congruence_peels+=k;
            changed=true;
            break;
        }
        if(!t)return 1;
        if(!changed)break;
    }
    return -1;
}
// Signed carry-free radix transform. Write x=qB+r with balanced
// residues. If total positive P plus total negative magnitude N < B,
// every subset's residual is in [-N,P], a unique representative mod B.
// Replacing B by P+N+1 is injective on the relevant residual interval.
// Arithmetic below uses the unsigned floor quotient to avoid overflow.
inline int radix(U* a,U n,U& t,Stats& z){
    if(n<3 || t<detail::wide_target || a[0]<256)return -1;
    U min=a[0],pow2=std::bit_floor(min),pow10=1;
    while(pow10<=min/10)pow10*=10;
    std::array<U,6> bases{min,pow2,pow10,pow2/2,
    pow2<=~U(0)/2?pow2*2:0,pow10<=~U(0)/10?pow10*10:0};
    U best=0,stride=0,bestt=t;
    for(U B:bases){
        if(B<256)continue;
        U P=0,N=0;
        bool valid=true;
        for(U i=0;i<n;++i){
            U r=a[i]%B;
            bool neg=r>B/2;
            U mag=neg?B-r:r;
            if(mag>=B-P-N){
                valid=false;
                break;
            }
            if(neg)N+=mag;
            else P+=mag;
        }
        if(!valid)continue;
        U rem=t%B,S=P+N+1,nt=0;
        if(rem<=P)nt=(t/B)*S+rem;
        else if(B-rem<=N)nt=(t/B)*S+(S-(B-rem));
        else {
            ++z.radix_rejections;
            return 0;
        }
        if(nt<bestt/2){
            best=B;
            stride=S;
            bestt=nt;
        }
    }
    if(best){
        for(U i=0;i<n;++i){
            U q=a[i]/best,r=a[i]%best;
            a[i]=q*stride+(r>best/2?stride-(best-r):r);
        }
        t=bestt;
        ++z.radix_compressions;
    }
    return -1;
}
// Greedy forced suffix: if all smaller items together cannot reach t,
// the current largest item is mandatory. Exact for nonnegative weights.
inline int force_suffix(U* a,U& n,U& t,Stats& z){
    U sum=0;
    for(U i=0;i<n;++i){
        if(a[i]>~U(0)-sum)return -1;
        sum+=a[i];
    }
    if(sum<t)return 0;
    while(n && t){
        U x=a[n-1];
        if(x>t){
            sum-=x;
            --n;
        }else if(sum-x<t){
            t-=x;
            sum-=x;
            --n;
            ++z.forced_items;
        }else break;
    }
    if(!t)return 1;
    if(sum<t || !n)return 0;
    return -1;
}
// Binary multiplicity grouping preserves every count in [0,c]. Counts
// above floor(t/x) cannot participate in a solution. Operates in place.
inline U group_duplicates(U* a,U n,U t,Stats& z){
    if(n<64)return n;
    U runs=1;
    for(U i=1;i<n;++i)runs+=a[i]!=a[i-1];
    if(runs>n/2)return n;
    U out=0;
    for(U i=0;i<n;){
        U x=a[i],j=i+1;
        while(j<n && a[j]==x)++j;
        if(x && x<=t){
            U c=std::min(j-i,t/x),k=1;
            while(c){
                U q=std::min(c,k);
                a[out++]=q*x;
                c-=q;
                if(c)k=std::min(k*2,c);
            }
        }
        i=j;
    }
    z.duplicate_items+=n-out;
    return out;
}
// A cyclic 64-bit reachability filter is a necessary (not sufficient)
// condition. Reaching the target residue is never a positive certificate.
inline bool residue64(Input a,U t){
    U d=1,bit=U(1)<<(t%64);
    if(d&bit)return true;
    for(U x:a)if(x && x<=t){
        d|=std::rotl(d,int(x%64));
        if(d&bit)return true;
    }
    return false;
}
// Exact low-cardinality certificate, sorted positive weights.
inline int small_cardinality(Input a,U t,Stats& z){
    if(!t)return 1;
    U k=0,sum=0;
    while(k<a.size() && k<4 && a[k]<=t-sum)sum+=a[k++];
    if(k>=4 || (k==3 && a.size()>1024))return -1;
    auto pair=[&](U i,U rem){
        if(i>=a.size())return false;
        U j=a.size()-1;
        while(i<j){
            if(a[j]>rem){
                --j;
                continue;
            }
            U need=rem-a[j];
            if(a[i]==need)return true;
            if(a[i]<need)++i;
            else --j;
        }
        return false;
    };
    bool hit=std::binary_search(a.begin(),a.end(),t);
    if(!hit && k>=2)hit=pair(0,t);
    if(!hit && k==3)for(U i=0;i+2<a.size() && a[i]<=t;++i){
        if(i && a[i]==a[i-1])continue;
        if(pair(i+1,t-a[i])){
            hit=true;
            break;
        }
    }
    ++z.cardinality_certificates;
    return hit;
}
// All x = base + g*q. Cardinality k is constrained modulo g/gcd(base,g).
// If unique, preserve quotient sum and cardinality in a smaller radix.
inline int affine(U* a,U n,U& t,Stats& z){
    if(n<3 || !t || a[0]==0 || a[n-1]>t)return -1;
    U base=a[0],g=0;
    for(U i=1;i<n && g!=1;++i)g=std::gcd(g,a[i]-base);
    if(!g)return t%base==0 && t/base<=n;
    if(g==1)return -1;
    U d=std::gcd(base,g);
    if(t%d){
        ++z.affine_rejections;
        return 0;
    }
    U period=g/d,lo=1+(t-1)/a[n-1],hi=std::min(n,t/base);
    if(lo>hi){
        ++z.affine_rejections;
        return 0;
    }
    U k=lo;
    if(period>1){
        U r=mulmod((t/d)%period,invmod(base/d,period),period),lr=lo%period;
        U delta=r>=lr?r-lr:period-(lr-r);
        if(delta>hi-lo){
            ++z.affine_rejections;
            return 0;
        }
        k+=delta;
    }
    if(period<=hi-k)return -1;
    if(k==n){
        U rem=t;
        for(U i=0;i<n;++i){
            if(a[i]>rem)return 0;
            rem-=a[i];
        }
        return rem==0;
    }
    U q=(t-k*base)/g;
    if(n==~U(0))return -1;
    U stride=n+1;
    if(q>(t-k)/stride)return -1;
    U nt=q*stride+k;
    if(nt>=t/2)return -1;
    if((a[n-1]-base)/g>(~U(0)-1)/stride)return -1;
    for(U i=0;i<n;++i)a[i]=((a[i]-base)/g)*stride+1;
    t=nt;
    ++z.affine_compressions;
    return -1;
}
inline U rotate_mod(U bits,U r,U mod){
    U mask=~U(0)>>(64-mod);
    r%=mod;
    return r?((bits<<r)|(bits>>(mod-r)))&mask:bits;
}
// Prefix/suffix modular reachability; impossible choices are fixed.
// Fixed stack scratch, saturated filters skip.
inline int modular_peel(U* a,U& n,U& t,Stats& z,U mod){
    if(n>256 || n<3 || !t || mod<2 || mod>64)return -1;
    std::array<U,257> pre{},neg{};
    U full=~U(0)>>(64-mod),goal=t%mod;
    pre[0]=1;
    for(U i=0;i<n;++i){
        pre[i+1]=pre[i]|rotate_mod(pre[i],a[i]%mod,mod);
        if(pre[i+1]==full)return -1;
    }
    if(!(pre[n]&(U(1)<<goal))){
        ++z.modular_rejections;
        return 0;
    }
    neg[n]=1;
    for(U i=n;i--;){
        neg[i]=neg[i+1]|rotate_mod(neg[i+1],(mod-a[i]%mod)%mod,mod);
    }
    U out=0,rem=t;
    for(U i=0;i<n;++i){
        U x=a[i],r=x%mod;
        bool exclude=bool(pre[i]&rotate_mod(neg[i+1],goal,mod));
        bool include=bool(pre[i]&rotate_mod(neg[i+1],(goal+mod-r)%mod,mod));
        if(!exclude && !include){
            ++z.modular_rejections;
            return 0;
        }
        if(!exclude){
            if(x>rem){
                ++z.modular_rejections;
                return 0;
            }
            rem-=x;
            ++z.modular_forced;
        }
        else if(!include){
            ++z.modular_forced;
        }
        else a[out++]=x;
    }
    n=out;
    t=rem;
    return t? -1:1;
}
// Bounded DFS with prefix sum and GCD. Exhaustion is inconclusive.
inline int bounded_search(Input a,U t,Stats& z,U limit=100000){
    if(a.size()>128)return -1;
    std::array<U,129> sum{},g{};
    U n=a.size();
    for(U i=0;i<n;++i){
        sum[i+1]=sum[i]+std::min(a[i],t-sum[i]);
        g[i+1]=std::gcd(g[i],a[i]);
    }
    auto visit=[&](auto&& self,U i,U rem)->int{
        if(!rem)return 1;
        if(!i || rem>sum[i] || (g[i] && rem%g[i]))return 0;
        if(!limit)return -1;
        --limit;
        ++z.bounded_nodes;
        U x=a[i-1];
        if(x<=rem){
            int r=self(self,i-1,rem-x);
            if(r!=0)return r;
        }
        return self(self,i-1,rem);
    };
    int r=visit(visit,n,t);
    if(r>=0)++z.bounded_certificates;
    return r;
}
// Modular decomposition. Solve the divisible core once; query all
// compatible exceptional subsets in quotient space.
inline int residue_join(Input a,U t,Budget& b,U g){
    if(g<16 || t/g>detail::quotient_span_limit || t<g)return -1;
    std::array<U,16> out{};
    U k=0,core=0,reach=0,q=t/g;
    for(U x:a)if(x && x<=t){
        if(x%g){
            if(k==out.size())return -1;
            out[k++]=x;
        }else{
            ++core;
            reach+=std::min(q-reach,x/g);
        }
    }
    if(!k || core<8 || core<2*k)return -1;
    U cap=reach;
    U candidates=0,maxquery=0;
    bool hit=false;
    auto visit=[&](auto&& self,U i,U sum,auto&& query)->void{
        if(hit)return;
        if(i==k){
            U rem=t-sum;
            if(rem%g==0 && rem/g<=cap){
                ++candidates;
                if(query(rem/g))hit=true;
            }
            return;
        }
        self(self,i+1,sum,query);
        if(out[i]<=t-sum)self(self,i+1,sum+out[i],query);
    };
    visit(visit,0,0,[&](U v){
        maxquery=std::max(maxquery,v);
        return v==0;
    });
    if(hit){
        ++b.s.join_certificates;
        return 1;
    }
    if(!candidates){
        ++b.s.join_certificates;
        return 0;
    }
    cap=maxquery;
    if(!b.fits(cap/64+1,8) || core>b.work_limit/(cap/64+1))return -1;
    Bits bits(b,cap);
    bits.init();
    for(U x:a)if(x && x<=t && x%g==0 && x/g<=cap){
        bits.step(x/g);
        ++b.s.join_steps;
    }
    candidates=0;
    visit(visit,0,0,[&](U v){
        return (bits.d[v/64]>>(v%64))&1;
    });
    ++b.s.join_certificates;
    return hit?1:0;
}
// A plan encodes x=B*q+D*r as x'=S*q+r, S=1+sum(r_i).
// Every possible subset has residual < S, so the two coordinates are
// recoverable. All compatible target pairs are queried (not just one).
struct DigitPlan {
    U base=0,scale=0,stride=0,first=0,last=0,period=0,span=0;
    bool active=false;
    U encode(U x)const{
        return (x/base)*stride+(x%base)/scale;
    }
    U target(U t,U r)const{
        return ((t-scale*r)/base)*stride+r;
    }
};
// Return 0 for exact rejection, -1 otherwise. A populated plan is usable.
inline int digit_plan(Input a,U t,U base,DigitPlan& plan){
    plan={};
    if(base<16 || base>t || !t)return -1;
    U d=0;
    for(U x:a)if(x && x<=t){
        d=std::gcd(d,x%base);
        if(d==1)break;
    }
    if(!d)return -1;
    // ordinary gcd reduction owns this case
    U R=0;
    for(U x:a)if(x && x<=t){
        U r=(x%base)/d;
        if(r>=base-1-R)return -1;
        // strict stride < base, overflow-free
        R+=r;
    }
    U g=std::gcd(base,d);
    if(t%g)return 0;
    U period=base/g,hi=std::min(R,t/d);
    U first=period==1?0:mulmod((t/g)%period,invmod(d/g,period),period);
    if(first>hi)return 0;
    U last=first+((hi-first)/period)*period;
    DigitPlan p{base,d,R+1,first,last,period,0,true};
    p.span=std::max(p.target(t,first),p.target(t,last));
    if(p.span>=t/2)return -1;
    plan=p;
    return -1;
}
// Boolean generating function product: multiply by (1+z^encoded_weight)
// for each element, truncate at largest target coefficient. Test all valid
// coordinate pairs. Work/space limits are not negative certificates.
inline int digit_execute(Input a,U t,const DigitPlan& p,Budget& b){
    if(!p.active)return -1;
    U words=p.span/64+1;
    if(!b.fits(words,8) || a.size()>b.work_limit/words || (p.last-p.first)/p.period>=1000000)return
        -1;
    Bits bits(b,p.span);
    bits.init();
    for(U x:a)if(x && x<=t){
        U y=p.encode(x);
        if(y && y<=p.span){
            bits.step(y);
            ++b.s.digit_steps;
        }
    }
    ++b.s.digit_certificates;
    for(U r=p.first;;r+=p.period){
        U y=p.target(t,r);
        if((bits.d[y/64]>>(y%64))&1)return 1;
        if(r==p.last)break;
    }
    return 0;
}
// Bounded min-plus residue generating function. For each residue retain the
// smallest reachable sum <= target. Minimum dominance is exact for future
// nonnegative additions. Missing target residue => no; equality => yes.
inline int min_residue(Input a,U t,U mod,Stats& z){
    if(mod<2 || mod>257 || a.size()>512)return -1;
    if(!t)return 1;
    std::array<U,257> v{},next{};
    std::array<bool,257> seen{},ns{};
    seen[0]=true;
    U goal=t%mod;
    for(U x:a)if(x && x<=t){
        U r=x%mod;
        if(!r && x!=t)continue;
        if(x==t){
            ++z.residue_bound_certificates;
            return 1;
        }
        next=v;
        ns=seen;
        for(U j=0;j<mod;++j)if(seen[j] && x<=t-v[j]){
            U k=j+r;
            if(k>=mod)k-=mod;
            U sum=v[j]+x;
            if(!ns[k] || sum<next[k]){
                ns[k]=true;
                next[k]=sum;
            }
        }
        v=next;
        seen=ns;
        ++z.residue_bound_steps;
        // A minimum equal to target is already an exact subset witness.
        if(seen[goal] && v[goal]==t){
            ++z.residue_bound_certificates;
            return 1;
        }
        // If every residue has a witness <= target, minima can only shrink.
        // This filter can no longer reject, but could still accept via a
        // first exact minimum; the above check already tests that case.
        if(seen[goal] && v[goal]<t)return -1;
    }
    if(!seen[goal]){
        ++z.residue_bound_certificates;
        return 0;
    }
    return -1;
}
// Bidirectional min-residue bounds using the complement when the total fits.
inline int residue_bounds(Input a,U t,U mod,Stats& z){
    int c=min_residue(a,t,mod,z);
    if(c>=0)return c;
    U total=0;
    for(U x:a){
        if(x>~U(0)-total)return -1;
        total+=x;
    }
    if(total<t)return 0;
    if(total-t==t)return -1;
    return min_residue(a,total-t,mod,z);
}
// GCD of all other items yields exact necessary include/exclude constraints.
// Prefix/suffix gcd avoids O(n^2) rescans. Only remove globally forced items.
inline int gcd_propagate(U* a,U& n,U& t,Stats& z){
    if(n<4 || n>256 || !t)return -1;
    if(std::gcd(a[0],a[1])==1 && std::gcd(a[n-2],a[n-1])==1)return -1;
    std::array<U,257> prefix{},suffix{};
    for(U i=0;i<n;++i)prefix[i+1]=std::gcd(prefix[i],a[i]);
    for(U i=n;i--;)suffix[i]=std::gcd(suffix[i+1],a[i]);
    U out=0,rem=t;
    for(U i=0;i<n;++i){
        U x=a[i],g=std::gcd(prefix[i],suffix[i+1]);
        bool exclude=g?t%g==0:t==0;
        bool include=x<=t && (g?(t-x)%g==0:t==x);
        if(!exclude && !include){
            ++z.gcd_choice_rejections;
            return 0;
        }
        if(!exclude){
            if(x>rem){
                ++z.gcd_choice_rejections;
                return 0;
            }
            rem-=x;
            ++z.gcd_choice_forced;
        }
        else if(!include){
            ++z.gcd_choice_forced;
        }
        else a[out++]=x;
    }
    n=out;
    t=rem;
    if(!t)return 1;
    if(!n)return 0;
    return -1;
}

inline int discover_join(Input a,U t,Budget& b){
    U n=a.size();
    if(n<24 || t<detail::structured_target)return -1;
    std::array<U,3> starts{0,n/2,n-4},seen{};
    U count=0;
    for(U start:starts){
        U g=a[start];
        for(U j=1;j<4 && g>=16;++j)g=std::gcd(g,a[start+j]);
        if(g<16 || std::find(seen.begin(),seen.begin()+count,g)!=seen.begin()+count)continue;
        seen[count++]=g;
        int c=residue_join(a,t,b,g);
        if(c>=0)return c;
        if(g>=65 && g<=257 && n<=256){
            c=residue_bounds(a,t,g,b.s);
            if(c>=0)return c;
        }
    }
    return -1;
}

// Candidate generation from dominant divisors and local affine gaps.
// Plan selection is deterministic and cost-aware; failure never rejects.
inline int plan_digits(U* a,U& n,U& t,Budget& b){
    while(n && a[n-1]>t)--n;
    if(n<24 || n>4096 || t<detail::wide_target)return -1;
    Input in{a,static_cast<std::size_t>(n)};
    std::array<U,6> candidates{};
    U count=0;
    for(U start:{U(0),n/2,n-4}){
        U g=a[start];
        for(U j=1;j<4 && g>=16;++j)g=std::gcd(g,a[start+j]);
        if(g>=detail::minimum_scale)candidates[count++]=g;
        U h=0;
        for(U j=1;j<4;++j)h=std::gcd(h,a[start+j]-a[start]);
        if(h>=detail::minimum_scale)candidates[count++]=h;
    }
    DigitPlan best{};
    for(U i=0;i<count;++i){
        U g=candidates[i];
        if(std::find(candidates.begin(),candidates.begin()+i,g)!=candidates.begin()+i)continue;
        // Uniform nonzero sampled residues favor the existing affine solver.
        U r=a[0]%g;
        if(r && a[n/2]%g==r && a[n-1]%g==r)continue;
        DigitPlan p;
        int c=digit_plan(in,t,g,p);
        ++b.s.digit_plans;
        if(c==0){
            ++b.s.digit_rejections;
            return 0;
        }
        if(!p.active)continue;
        U words=p.span/64+1;
        if(p.first!=p.last && (!b.fits(words,8) || n>b.work_limit/words))continue;
        if(!best.active || p.span<best.span)best=p;
    }
    if(!best.active)return -1;
    if(best.first!=best.last)return digit_execute(in,t,best,b);
    for(U i=0;i<n;++i)a[i]=best.encode(a[i]);
    t=best.span;
    // Every remainder is less than the stride, so order is preserved.
    ++b.s.digit_transforms;
    return -1;
}
// Three-coordinate plan: x = B*q + C*r + D*s, where q=floor(x/B),
// r=floor((x%B)/C), s=(x%B%C)/D. All coordinates nonnegative.
// Targets are exhaustively enumerated by the bounded low coordinate and
// the linear congruence C*r == T-D*s (mod B). Packed coordinates are injective.
struct HierarchyPlan {
    U B=0,C=0,D=0,rs=0,qs=0,span=0,count=0;
    std::array<U,256> goals{};
    U encode(U x)const{
        return (x/B)*qs+((x%B)/C)*rs+(x%B%C)/D;
    }
};
inline int hierarchy_plan(Input a,U t,U B,U C,HierarchyPlan& p){
    p={};
    if(!t || C<16 || B<=C || B>t || a.size()>4096)return -1;
    U D=0,R=0,S=0;
    for(U x:a)if(x && x<=t){
        D=std::gcd(D,x%B%C);
        U r=x%B/C;
        if(r>4096-R)return -1;
        R+=r;
    }
    if(!D || !R)return -1;
    for(U x:a)if(x && x<=t){
        U s=(x%B%C)/D;
        if(s>4096-S)return -1;
        S+=s;
    }
    if(!S || S+1>C || (R+1)*(S+1)>B)return -1;
    p.B=B;
    p.C=C;
    p.D=D;
    p.rs=S+1;
    p.qs=(R+1)*p.rs;
    U g=std::gcd(C,B),period=B/g,inv=period>1?invmod(C/g,period):0;
    U g0=std::gcd(g,D);
    if(t%g0)return 0;
    U maxs=std::min(S,t/D),step=g/g0;
    U s=step==1?0:mulmod((t/g0)%step,invmod(D/g0,step),step);
    if(s>maxs)return 0;
    for(;;){
        U rem=t-s*D,hi=std::min(R,rem/C),r=period==1?0:mulmod((rem/g)%period,inv,period);
        if(r<=hi)for(;;){
            if(p.count==p.goals.size()){
                p.count=0;
                return -1;
            }
            U q=(rem-C*r)/B,y=q*p.qs+r*p.rs+s;
            p.goals[p.count++]=y;
            p.span=std::max(p.span,y);
            if(period>hi-r)break;
            r+=period;
        }
        if(step>maxs-s)break;
        s+=step;
    }
    if(!p.count)return 0;
    if(p.span>=t/2){
        p.count=0;
        return -1;
    }
    return -1;
}
inline int hierarchy_execute(Input a,U t,const HierarchyPlan& p,Budget& b){
    if(!p.count)return -1;
    U words=p.span/64+1;
    if(!b.fits(words,8) || a.size()>b.work_limit/words)return -1;
    Bits bits(b,p.span);
    bits.init();
    for(U x:a)if(x && x<=t){
        U y=p.encode(x);
        if(y && y<=p.span){
            bits.step(y);
            ++b.s.hierarchy_steps;
        }
    }
    ++b.s.hierarchy_certificates;
    for(U i=0;i<p.count;++i){
        U y=p.goals[i];
        if((bits.d[y/64]>>(y%64))&1)return 1;
    }
    return 0;
}
// Infer nested bases from exact local divisibility and residual differences.
// A heuristic candidate cannot reject without a complete mathematical scan.
inline int discover_hierarchy(U* a,U& n,U& t,Budget& b){
    while(n && a[n-1]>t)--n;
    if(n<24 || n>4096 || t<detail::wide_target)return -1;
    Input in{a,static_cast<std::size_t>(n)};
    std::array<U,6> bases{};
    U nb=0;
    auto add=[](auto& arr,U& sz,U x){
        if(x>=16 && sz<arr.size() && std::find(arr.begin(),arr.begin()+sz,
            x)==arr.begin()+sz)arr[sz++]=x;
    };
    for(U start:{U(0),n/2,n-4}){
        U g=a[start],d=0;
        for(U j=1;j<4;++j){
            g=std::gcd(g,a[start+j]);
            d=std::gcd(d,a[start+j]-a[start]);
        }
        if(g>=detail::minimum_scale)add(bases,nb,g);
        if(d>=detail::minimum_scale)add(bases,nb,d);
    }
    HierarchyPlan best{};
    for(U k=0;k<nb;++k){
        U B=bases[k];
        if(B>t)continue;
        U r0=a[0]%B;
        if(r0 && a[n/2]%B==r0 && a[n-1]%B==r0)continue;
        std::array<U,48> rem{};
        U nr=0;
        for(U x:in)if(x<=t && x%B){
            rem[nr++]=x%B;
            if(nr==rem.size())break;
        }
        if(nr<4)continue;
        std::array<U,12> cs{};
        U nc=0;
        auto sample=[&](){
            for(U start:{U(0),nr/2,nr-4}){
                if(start+4>nr)continue;
                U g=rem[start],d=0;
                for(U j=1;j<4;++j){
                    g=std::gcd(g,rem[start+j]);
                    U x=rem[start+j];
                    d=std::gcd(d,x>=rem[start]?x-rem[start]:rem[start]-x);
                }
                add(cs,nc,g);
                add(cs,nc,d);
            }
        };
        sample();
        std::sort(rem.begin(),rem.begin()+nr);
        sample();
        for(U j=0;j<nc;++j){
            HierarchyPlan p;
            int c=hierarchy_plan(in,t,B,cs[j],p);
            ++b.s.hierarchy_plans;
            if(c==0){
                ++b.s.hierarchy_rejections;
                return 0;
            }
            if(!p.count)continue;
            U words=p.span/64+1;
            if(p.count>1 && (!b.fits(words,8) || n>b.work_limit/words))continue;
            if(!best.count || p.span<best.span)best=p;
        }
    }
    if(!best.count)return -1;
    if(best.count>1)return hierarchy_execute(in,t,best,b);
    for(U i=0;i<n;++i)a[i]=best.encode(a[i]);
    std::sort(a,a+n);
    t=best.span;
    ++b.s.hierarchy_transforms;
    return -1;
}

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

// Canonical LSB-first ROBDD for exact uint64 subset-sum membership.
// Terminals 0/1 reject/accept all remaining bit assignments. Shift is a
// ripple-carry transducer; overflow is rejected at bit 64, never wrapped.
enum class SetOp {
    unite, intersect, difference, minkowski
};
namespace detail {
    inline constexpr bool valid_set_op(SetOp op) noexcept {
        return op==SetOp::unite||op==SetOp::intersect||op==SetOp::difference||op==SetOp::minkowski;
    }
    inline U symbolic_hash(U x) noexcept {
        x^=x>>30;
        x*=0xbf58476d1ce4e5b9ULL;
        x^=x>>27;
        x*=0x94d049bb133111ebULL;
        return x^(x>>31);
    }
    // 0..45: legacy pair encoding. Bit 62 selects the extended encoding.
    // Bit 63 is reserved for Minkowski memo entries (Boolean apply has neither).
    // The domains are disjoint, and the level/carry fit in the low eight bits.
    inline constexpr U pair_state_key(U a,U b,unsigned lev,unsigned carry) noexcept {
        U state=(U(lev)<<1)|carry;
        if((a|b)<(U(1)<<19))return (a<<27)|(b<<8)|state;
        return (U(1)<<62)|(a<<35)|(b<<8)|state;
    }
    // Fixed-order Boolean kernel. Owners supply identical node/epoch semantics;
    // memory allocation, interning and lifetime policy remain owner-specific.
    struct SymbolicKernel {
        template<class G> static typename G::Id apply(G& graph,typename G::Id lhs,
            typename G::Id rhs,
            SetOp op) {
            using Id=typename G::Id;
            graph.spend();
            if(op==SetOp::unite){
                if(lhs==1||rhs==1)return 1;
                if(!lhs||lhs==rhs)return rhs;
                if(!rhs)return lhs;
            }
            else if(op==SetOp::intersect){
                if(!lhs||!rhs)return 0;
                if(lhs==1||lhs==rhs)return rhs;
                if(rhs==1)return lhs;
            }
            else {
                if(!lhs||rhs==1||lhs==rhs)return 0;
                if(!rhs)return lhs;
            }
            if(op!=SetOp::difference&&lhs>rhs)std::swap(lhs,rhs);
            U key=(U(lhs)<<32)|rhs,slot=graph.hash(key)&(graph.memo_.capacity-1);
            if(graph.memo_[slot].epoch==graph.epoch_&&graph.memo_[slot].key
                ==key)return graph.memo_[slot].value;
            unsigned level=std::min(graph.level(lhs),graph.level(rhs));
            Id low=apply(graph,graph.child(lhs,0,level),graph.child(rhs,0,level),op),
                high=apply(graph,graph.child(lhs,1,level),
                graph.child(rhs,1,level),op);
            Id result=graph.intern(level,low,high);
            graph.memo_[slot]={key,result,graph.epoch_};
            return result;
        }
        template<class G> static typename G::Id sum(G& graph,typename G::Id lhs,typename G::Id rhs,
            unsigned level,unsigned carry) {
            using Id=typename G::Id;
            graph.spend();
            if(!lhs||!rhs)return 0;
            if(level==64)return carry?0:1;
            if(lhs>rhs)std::swap(lhs,rhs);
            U key=(U(1)<<63)|pair_state_key(lhs,rhs,level,carry);
            U slot=graph.hash(key)&(graph.memo_.capacity-1);
            if(graph.memo_[slot].epoch==graph.epoch_&&graph.memo_[slot].key
                ==key)return graph.memo_[slot].value;
            Id children[2]={0,0};
            for(unsigned lhs_bit=0;lhs_bit<2;++lhs_bit)for(unsigned rhs_bit=0;rhs_bit<2;++rhs_bit){
                unsigned sum_bits=lhs_bit+rhs_bit+carry;
                Id result=sum(graph,graph.child(lhs,lhs_bit,level),graph.child(rhs,rhs_bit,level),
                    level+1,sum_bits>>1);
                children[sum_bits&1]=apply(graph,children[sum_bits&1],result,SetOp::unite);
            }
            Id result=graph.intern(level,children[0],children[1]);
            graph.memo_[slot]={key,result,graph.epoch_};
            return result;
        }
        template<class G> static typename G::Id shift(G& graph,typename G::Id id,unsigned level,
            unsigned carry,U weight) {
            using Id=typename G::Id;
            graph.spend();
            if(!id)return 0;
            if(level==64)return carry?0:id;
            U key=(U(id)<<7)|(U(level)<<1)|carry,slot=graph.hash(key)&(graph.memo_.capacity-1);
            if(graph.memo_[slot].epoch==graph.epoch_&&graph.memo_[slot].key
                ==key)return graph.memo_[slot].value;
            unsigned weight_bit=unsigned((weight>>level)&1),input_zero=weight_bit^carry,
                input_one=input_zero^1;
            Id low=shift(graph,graph.child(id,input_zero,level),level+1,
                (input_zero+weight_bit+carry)>>1,weight);
            Id high=shift(graph,graph.child(id,input_one,level),level+1,
                (input_one+weight_bit+carry)>>1,weight);
            Id result=graph.intern(level,low,high);
            graph.memo_[slot]={key,result,graph.epoch_};
            return result;
        }
    };
}
// namespace detail

class DecisionIndex {
    friend struct detail::SymbolicKernel;
    friend class KnowledgeStore;
    friend class OrderedDecisionIndex;
    friend class AdaptiveSet;
    using Id=std::uint32_t;
    struct Node {
        Id lo,hi;
        unsigned level;
    };
    struct Memo {
        U key;
        Id value,epoch;
    };
    Stats st_{};
    SymbolicLimits limits_;
    Budget budget_;
    Array<Node> nodes_;
    Array<Id> unique_;
    Array<Memo> memo_;
    Id used_=0,root_=0,epoch_=0;
    U fuel_=0,collections_=0,bundles_=0;
    bool ready_=false;
    static U hash(U x){
        return detail::symbolic_hash(x);
    }
    void spend(){
        if(!fuel_){
            st_.limit_reason=LimitReason::fuel;
            throw Limit{LimitReason::fuel};
        }
        --fuel_;
    }
    unsigned level(Id i)const{
        return i<2?64:nodes_.p[i].level;
    }
    Id child(Id i,unsigned bit,unsigned lev)const{
        return level(i)==lev?(bit?nodes_.p[i].hi:nodes_.p[i].lo):i;
    }
    Id intern(unsigned lev,Id lo,Id hi){
        if(lo==hi)return lo;
        U j=hash((U(lo)<<32)^hi^U(lev)*0x9e3779b97f4a7c15ULL)&(unique_.capacity-1);
        while(unique_[j]){
            spend();
            Id id=unique_[j];
            const auto& n=nodes_[id];
            if(n.level==lev&&n.lo==lo&&n.hi==hi)return id;
            j=(j+1)&(unique_.capacity-1);
        }
        if(used_==nodes_.capacity){
            st_.limit_reason=LimitReason::node_limit;
            throw Limit{LimitReason::node_limit};
        }
        Id id=used_++;
        nodes_[id]={lo,hi,lev};
        unique_[j]=id;
        return id;
    }
    void next_epoch(){
        if(++epoch_==0){
            std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
            epoch_=1;
        }
    }
    Id shifted(Id id,unsigned lev,unsigned carry,U x){
        return detail::SymbolicKernel::shift(*this,id,lev,carry,x);
    }
    Id unite(Id a,Id b){
        return detail::SymbolicKernel::apply(*this,a,b,SetOp::unite);
    }
    Id sum_graph(Id a,Id b,unsigned lev,unsigned carry){
        return detail::SymbolicKernel::sum(*this,a,b,lev,carry);
    }
    Id apply_graph(Id a,Id b,SetOp op){
        return detail::SymbolicKernel::apply(*this,a,b,op);
    }
    Id import_graph(const DecisionIndex& src){
        Array<Id> map(budget_);
        map.reserve(src.used_);
        map[0]=0;
        map[1]=1;
        for(Id i=2;i<src.used_;++i){
            spend();
            const auto& n=src.nodes_.p[i];
            map[i]=intern(n.level,map[n.lo],map[n.hi]);
        }
        return map[src.root_];
    }
    void discard(){
        ready_=false;
        nodes_.clear();
        unique_.clear();
        memo_.clear();
        used_=root_=epoch_=0;
    }
    // All nonterminal edges point to older IDs. Collect only between
    // complete transitions, when root_ is the sole live root.
    void rebuild_unique(){
        std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
        for(Id id=2;id<used_;++id){
            const Node& n=nodes_[id];
            spend();
            U j=hash((U(n.lo)<<32)^n.hi^U(n.level)*0x9e3779b97f4a7c15ULL)&(unique_.capacity-1);
            while(unique_[j]){
                spend();
                j=(j+1)&(unique_.capacity-1);
            }
            unique_[j]=id;
        }
    }
    void collect(){
        ++collections_;
        std::fill_n(unique_.p.get(),used_,Id(0));
        auto mark=[&](auto&& self,Id i)->void{
            if(i<2||unique_[i])return;
            spend();
            unique_[i]=1;
            self(self,nodes_[i].lo);
            self(self,nodes_[i].hi);
        };
        mark(mark,root_);
        unique_[1]=1;
        Id next=2;
        for(Id i=2;i<used_;++i){
            spend();
            if(unique_[i]){
                Node n=nodes_[i];
                nodes_[next]={unique_[n.lo],unique_[n.hi],n.level};
                unique_[i]=next++;
            }
        }
        root_=unique_[root_];
        used_=next;
        rebuild_unique();
        next_epoch();
    }
    void transition(U x){
        if(!x||root_==1)return;
        if(used_>=nodes_.capacity/2)collect();
        next_epoch();
        Id shift=shifted(root_,0,0,x);
        next_epoch();
        root_=unite(root_,shift);
        ++bundles_;
    }
    // Binary multiplicity bundles preserve all attainable counts 0..m.
    // Restrict m to the maximum count representable in uint64.
    void process(Input a){
        if(a.size()<64){
            for(U x:a)transition(x);
            return;
        }
        Array<U> sorted(budget_);
        sorted.reserve(a.size());
        std::copy(a.begin(),a.end(),sorted.p.get());
        std::sort(sorted.p.get(),sorted.p.get()+a.size());
        for(U i=0;i<a.size()&&root_!=1;){
            U x=sorted[i],j=i+1;
            while(j<a.size()&&sorted[j]==x)++j;
            if(x){
                U left=std::min(j-i,~U(0)/x),k=1;
                while(left){
                    U take=std::min(k,left);
                    transition(x*take);
                    left-=take;
                    k*=2;
                }
            }
            i=j;
        }
    }
    void compact(){
        // Canonical low-before-high postorder; independent of build order.
        memo_.clear();
        std::fill_n(unique_.p.get(),used_,Id(0));
        U count=2;
        auto mark=[&](auto&& self,Id i)->void{
            if(i<2||unique_[i])return;
            unique_[i]=1;
            ++count;
            self(self,nodes_[i].lo);
            self(self,nodes_[i].hi);
        };
        mark(mark,root_);
        std::fill_n(unique_.p.get(),used_,Id(0));
        Array<Node> dst(budget_);
        dst.reserve(count);
        Id next=2;
        dst[0]={0,0,64};
        dst[1]={1,1,64};
        auto copy=[&](auto&& self,Id i)->Id{
            if(i<2)return i;
            if(unique_[i])return unique_[i];
            Node n=nodes_[i];
            Id lo=self(self,n.lo),hi=self(self,n.hi);
            Id v=next++;
            dst[v]={lo,hi,n.level};
            unique_[i]=v;
            return v;
        };
        root_=copy(copy,root_);
        nodes_.swap(dst);
        used_=next;
        unique_.clear();
    }
    static U get(std::span<const std::byte> in,U pos){
        U x=0;
        for(U j=0;j<8;++j)x|=U(std::to_integer<unsigned>(in[pos+j]))<<(8*j);
        return x;
    }
    public:
    explicit DecisionIndex(U cap=64ULL<<20,SymbolicLimits limits={}):limits_(limits),budget_{cap,
        st_},nodes_(budget_),unique_(budget_),memo_(budget_) {
    }
    DecisionIndex(const DecisionIndex&)=delete;
    DecisionIndex& operator=(const DecisionIndex&)=delete;
    void clear(){
        discard();
        st_={};
        collections_=bundles_=0;
    }
    bool build(Input a,U fuel=12000000){
        clear();
        if(a.size()>limits_.max_items){
            st_.limit_reason=LimitReason::item_limit;
            return false;
        }
        fuel_=fuel;
        // Reserve room for nodes, unique table, memo and final canonical copy.
        constexpr U stride=2*sizeof(Node)+2*sizeof(Id)+sizeof(Memo);
        U limit=std::bit_floor(std::min<U>(limits_.effective_max_nodes(),budget_.cap/stride));
        if(limit<128){
            st_.limit_reason=limits_.effective_max_nodes()<128
                ?LimitReason::node_limit:LimitReason::memory;
            return false;
        }
        for(U capacity=std::min<U>(1024,limit);;capacity=std::min(limit,capacity*4)){
            try{
                nodes_.reserve(capacity);
                unique_.reserve(2*capacity);
                memo_.reserve(capacity);
                std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
                std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
                used_=2;
                root_=1;
                epoch_=0;
                for(unsigned i=64;i--;)root_=intern(i,root_,0);
                process(a);
                compact();
                ready_=true;
                st_.limit_reason=LimitReason::none;
                return true;
            }catch(const Limit&){
            }catch(const std::bad_alloc&){
            }
            discard();
            if(capacity==limit||!fuel_){
                if(st_.limit_reason==LimitReason::node_limit
                    &&limit<std::bit_floor(limits_.effective_max_nodes()))st_.limit_reason
                        =LimitReason::memory;
                return false;
            }
        }
    }
    // Transactional extension: retain the original compact graph until commit.
    // On exhaustion, the old reachability function remains valid.
    bool append(Input a,U fuel=12000000){
        st_.limit_reason=LimitReason::none;
        if(!ready_){
            st_.limit_reason=LimitReason::unspecified;
            return false;
        }
        if(a.size()>limits_.max_items){
            st_.limit_reason=LimitReason::item_limit;
            return false;
        }
        if(root_<2||std::none_of(a.begin(),a.end(),[](U x){
            return x!=0;
        }))return true;
        Id old_used=used_,old_root=root_;
        U old_collections=collections_,old_bundles=bundles_;
        Array<Node> old(budget_);
        nodes_.swap(old);
        ready_=false;
        fuel_=fuel;
        constexpr U stride=2*sizeof(Node)+2*sizeof(Id)+sizeof(Memo);
        U limit=std::bit_floor(std::min<U>(limits_.effective_max_nodes(),
            (budget_.cap-st_.live)/stride));
        if(limit>=128&&old_used<=limit){
            for(U capacity=std::max<U>(std::min<U>(1024,limit),std::bit_ceil(U(old_used)));;
                capacity=std::min(limit,capacity*4)){
                try{
                    nodes_.reserve(capacity);
                    unique_.reserve(2*capacity);
                    memo_.reserve(capacity);
                    std::copy_n(old.p.get(),old_used,nodes_.p.get());
                    used_=old_used;
                    root_=old_root;
                    epoch_=0;
                    std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
                    rebuild_unique();
                    process(a);
                    compact();
                    ready_=true;
                    st_.limit_reason=LimitReason::none;
                    return true;
                }catch(const Limit&){
                }catch(const std::bad_alloc&){
                }
                discard();
                if(capacity==limit||!fuel_)break;
            }
        }
        nodes_.swap(old);
        used_=old_used;
        root_=old_root;
        ready_=true;
        collections_=old_collections;
        bundles_=old_bundles;
        if(st_.limit_reason==LimitReason::node_limit&&limit<std::bit_floor(limits_.
            effective_max_nodes()))
            st_.limit_reason=LimitReason::memory;
        if(st_.limit_reason==LimitReason::none)st_.limit_reason=LimitReason::memory;
        return false;
    }
    // Compose two immutable functions; inputs may alias each other but not
    // the destination. On non-alias failure the destination is invalidated.
    // All allocations of the destination are budgeted; source storage is external.
    bool compose(const DecisionIndex& a,const DecisionIndex& b,SetOp op,U fuel=12000000){
        if(this==&a||this==&b)return false;
        clear();
        if(!a.ready_||!b.ready_|| !detail::valid_set_op(op))return false;
        fuel_=fuel;
        constexpr U stride=2*sizeof(Node)+2*sizeof(Id)+sizeof(Memo);
        U limit=std::bit_floor(std::min<U>(limits_.effective_max_nodes(),budget_.cap/stride));
        if(limit<128){
            st_.limit_reason=limits_.effective_max_nodes()<128
                ?LimitReason::node_limit:LimitReason::memory;
            return false;
        }
        for(U capacity=std::min<U>(1024,limit);;capacity=std::min(limit,capacity*4)){
            try{
                nodes_.reserve(capacity);
                unique_.reserve(2*capacity);
                memo_.reserve(capacity);
                std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
                std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
                used_=2;
                epoch_=0;
                Id x=import_graph(a),y=(&a==&b)?x:import_graph(b);
                next_epoch();
                if(op==SetOp::unite)root_=unite(x,y);
                else if(op==SetOp::minkowski)root_=sum_graph(x,y,0,0);
                else root_=apply_graph(x,y,op);
                compact();
                ready_=true;
                st_.limit_reason=LimitReason::none;
                return true;
            }catch(const Limit&){
            }catch(const std::bad_alloc&){
            }
            discard();
            if(capacity==limit||!fuel_){
                if(st_.limit_reason==LimitReason::node_limit
                    &&limit<std::bit_floor(limits_.effective_max_nodes()))st_.limit_reason
                        =LimitReason::memory;
                return false;
            }
        }
    }
    // Solve a+b=target over two compiled sets without building their sum.
    // Direct-mapped negative memo is fixed stack storage; collisions only
    // forget certificates. Failure/exhaustion does not mutate either graph.
    static Answer split_sum(const DecisionIndex& lhs,const DecisionIndex& rhs,U target,U& left,
        U& right,
        U fuel,LimitReason* reason){
        if(reason)*reason=LimitReason::none;
        left=right=0;
        if(&left==&right)return Answer::invalid;
        if(!lhs.ready_||!rhs.ready_){
            if(reason)*reason=LimitReason::unspecified;
            return Answer::resource;
        }
        std::array<U,1024> negative{};
        auto walk=[&](auto&& self,Id lhs_node,Id rhs_node,unsigned level,unsigned carry)->bool{
            if(!fuel)throw Limit{LimitReason::fuel};
            --fuel;
            if(!lhs_node||!rhs_node)return false;
            if(level==64)return carry==0;
            U key=detail::pair_state_key(lhs_node,rhs_node,level,carry);
            ++key;
            U slot=hash(key)&(negative.size()-1);
            if(negative[slot]==key)return false;
            unsigned target_bit=unsigned((target>>level)&1);
            for(unsigned lhs_bit=0;lhs_bit<2;++lhs_bit){
                unsigned rhs_bit=target_bit^lhs_bit^carry;
                if(self(self,lhs.child(lhs_node,lhs_bit,level),rhs.child(rhs_node,rhs_bit,level),
                    level+1,(lhs_bit+rhs_bit+carry)>>1)){
                    left|=U(lhs_bit)<<level;
                    right|=U(rhs_bit)<<level;
                    return true;
                }
            }
            negative[slot]=key;
            return false;
        };
        try{
            return walk(walk,lhs.root_,rhs.root_,0,0)?Answer::yes:Answer::no;
        }catch(const Limit& e){
            if(reason)*reason=e.reason;
            left=right=0;
            return Answer::resource;
        }
    }
    static Answer split_sum(const DecisionIndex& a,const DecisionIndex& b,U target,U& left,U& right,
        U fuel=1000000){
        return split_sum(a,b,target,left,right,fuel,nullptr);
    }
    U collections()const{
        return collections_;
    }
    U transitions()const{
        return bundles_;
    }
    // Count distinct representable uint64 sums; full denotes exactly 2^64.
    // Temporary DP space is charged to the same budget as the graph.
    bool cardinality(U& value,bool& full){
        value=0;
        full=false;
        st_.limit_reason=LimitReason::none;
        if(!ready_){st_.limit_reason=LimitReason::unspecified;return false;}
        if(root_==1){
            full=true;
            return true;
        }
        if(root_==0)return true;
        try{
            Array<U> counts(budget_);
            counts.reserve(used_);
            counts[0]=counts[1]=0;
            auto extended=[&](Id id,unsigned start)->U{
                if(!id)return 0;
                if(id==1)return U(1)<<(64-start);
                // start >= 1
                return counts[id]<<(level(id)-start);
            };
            for(Id i=2;i<used_;++i){
                const Node& n=nodes_[i];
                counts[i]=extended(n.lo,n.level+1)+extended(n.hi,n.level+1);
            }
            value=counts[root_]<<level(root_);
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        return false;
    }
    Answer query(U target)const{
        if(!ready_)return Answer::resource;
        Id node_id=root_;
        while(node_id>=2){
            const auto& node=nodes_.p[node_id];
            node_id=((target>>node.level)&1)?node.hi:node.lo;
        }
        return node_id?Answer::yes:Answer::no;
    }
    SymbolicLimits symbolic_limits()const noexcept{
        return limits_;
    }
    LimitReason limit_reason()const{
        return st_.limit_reason;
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
    // Canonical function equivalence, not identity of the input multisets.
    Answer equivalent(const DecisionIndex& other)const{
        if(!ready_||!other.ready_)return Answer::resource;
        if(used_!=other.used_||root_!=other.root_)return Answer::no;
        for(Id i=2;i<used_;++i){
            const auto& a=nodes_.p[i];
            const auto& b=other.nodes_.p[i];
            if(a.level!=b.level||a.lo!=b.lo||a.hi!=b.hi)return Answer::no;
        }
        return Answer::yes;
    }
    // Canonical snapshot. Verification rebuilds from the original weights:
    // a structurally valid but semantically forged diagram cannot be trusted.
    U snapshot_size()const{
        return ready_?24+24*U(used_-2):0;
    }
    bool write(std::span<std::byte> out)const{
        if(!ready_||out.size()!=snapshot_size())return false;
        auto put=[&](U pos,U x){
            for(U j=0;j<8;++j)out[pos+j]=std::byte((x>>(8*j))&255);
        };
        put(0,query(0)==Answer::yes?0x31444442435341ULL:0x32444442435341ULL);
        put(8,used_);
        put(16,root_);
        for(U i=2;i<used_;++i){
            U p=24+24*(i-2);
            const auto& n=nodes_.p[i];
            put(p,n.level);
            put(p+8,n.lo);
            put(p+16,n.hi);
        }
        return true;
    }
    // Build an arbitrary union of lattice intervals by symbolic binary
    // multiplicity bundles. All q*stride products are validated first.
    bool build_lattice_ranges(std::span<const Run> ranges,U stride,U fuel=12000000){
        clear();
        if(!stride)return false;
        U bound=~U(0)/stride;
        for(auto r:ranges)if(r.lo>r.hi||r.hi>bound)return false;
        fuel_=fuel;
        constexpr U unit=2*sizeof(Node)+2*sizeof(Id)+sizeof(Memo);
        U limit=std::bit_floor(std::min<U>(limits_.effective_max_nodes(),budget_.cap/unit));
        if(limit<128){
            st_.limit_reason=limits_.effective_max_nodes()<128
                ?LimitReason::node_limit:LimitReason::memory;
            return false;
        }
        for(U capacity=std::min<U>(1024,limit);;capacity=std::min(limit,capacity*4)){
            try{
                nodes_.reserve(capacity);
                unique_.reserve(2*capacity);
                memo_.reserve(capacity);
                std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
                std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
                used_=2;
                epoch_=0;
                Id zero=1;
                for(unsigned i=64;i--;)zero=intern(i,zero,0);
                Id acc=0;
                for(auto r:ranges){
                    spend();
                    if(r.lo==0&&r.hi==~U(0)&&stride==1){
                        acc=1;
                        break;
                    }
                    Id band=zero;
                    U left=r.hi-r.lo,k=1;
                    while(left){
                        U take=std::min(k,left);
                        next_epoch();
                        Id shift=shifted(band,0,0,take*stride);
                        next_epoch();
                        band=unite(band,shift);
                        left-=take;
                        if(left)k=std::min(k,~U(0)/2)*2;
                    }
                    if(r.lo){
                        next_epoch();
                        band=shifted(band,0,0,r.lo*stride);
                    }
                    next_epoch();
                    acc=unite(acc,band);
                    if(acc==1)break;
                }
                root_=acc;
                compact();
                ready_=true;
                st_.limit_reason=LimitReason::none;
                return true;
            }catch(const Limit&){
            }catch(const std::bad_alloc&){
            }
            discard();
            if(capacity==limit||!fuel_){
                if(st_.limit_reason==LimitReason::node_limit
                    &&limit<std::bit_floor(limits_.effective_max_nodes()))st_.limit_reason
                        =LimitReason::memory;
                return false;
            }
        }
    }
    bool copy_graph(const DecisionIndex& src,U fuel=12000000){
        if(this==&src)return false;
        clear();
        if(!src.ready_)return false;
        if(src.used_>limits_.effective_max_nodes()){
            st_.limit_reason=LimitReason::node_limit;
            return false;
        }
        if(src.used_>fuel){
            st_.limit_reason=LimitReason::fuel;
            return false;
        }
        try{
            nodes_.reserve(src.used_);
            std::copy_n(src.nodes_.p.get(),src.used_,nodes_.p.get());
            used_=src.used_;
            root_=src.root_;
            ready_=true;
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        return false;
    }
    // Fast restoration of a TRUSTED snapshot. Structural validation is not
    // authentication or proof that this graph represents specific weights.
    // Use verify_snapshot(weights, bytes) for untrusted provenance.
    bool restore_trusted_snapshot(std::span<const std::byte> in,U fuel=12000000){
        clear();
        fuel_=fuel;
        if(in.size()<24)return false;
        U tag=get(in,0);
        if(tag!=0x31444442435341ULL&&tag!=0x32444442435341ULL)return false;
        U n=get(in,8),r=get(in,16);
        if(n>limits_.effective_max_nodes()){
            st_.limit_reason=LimitReason::node_limit;
            return false;
        }
        if(n<2||in.size()!=24+24*(n-2)||r>=n)return false;
        try{
            nodes_.reserve(n);
            unique_.reserve(2*std::bit_ceil(n));
            std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
            used_=2;
            nodes_[0]={0,0,64};
            nodes_[1]={1,1,64};
            for(U i=2;i<n;++i){
                U p=24+24*(i-2),lev=get(in,p),lo=get(in,p+8),hi=get(in,p+16);
                spend();
                if(lev>=64||lo>=i||hi>=i||lo==hi||level(Id(lo))<=lev||level(Id(hi))
                    <=lev)throw Limit{};
                if(intern(unsigned(lev),Id(lo),Id(hi))!=i)throw Limit{};
            }
            root_=Id(r);
            std::fill_n(unique_.p.get(),used_,Id(0));
            Id next=2;
            auto check=[&](auto&& self,Id i)->void{
                if(i<2||unique_[i])return;
                spend();
                unique_[i]=1;
                self(self,nodes_[i].lo);
                self(self,nodes_[i].hi);
                if(i!=next++)throw Limit{};
            };
            check(check,root_);
            if(next!=used_)throw Limit{};
            unique_.clear();
            ready_=true;
            if((query(0)==Answer::yes)!=(tag==0x31444442435341ULL))throw Limit{};
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        discard();
        return false;
    }
    bool verify_snapshot(Input a,std::span<const std::byte> in,U fuel=12000000){
        clear();
        if(in.size()<24||get(in,0)!=0x31444442435341ULL)return false;
        U n=get(in,8);
        if(n>limits_.effective_max_nodes()){
            st_.limit_reason=LimitReason::node_limit;
            return false;
        }
        if(n<2||in.size()!=24+24*(n-2)||get(in,16)>=n)return false;
        if(!build(a,fuel))return false;
        bool ok=n==used_&&get(in,16)==root_;
        for(U i=2;ok&&i<n;++i){
            U p=24+24*(i-2);
            const auto& v=nodes_.p[i];
            ok=get(in,p)==v.level&&get(in,p+8)==v.lo&&get(in,p+16)==v.hi;
        }
        if(!ok){
            U peak=st_.peak;
            clear();
            st_.peak=peak;
        }
        return ok;
    }
};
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
// A bounded, process-local knowledge store. Canonical roots are semantic
// identities inside one store; handles are valid only during its lifetime.
// Snapshots use DecisionIndex's portable canonical format. No hash match is
// ever accepted without exact key equality. Single-threaded by contract.
class KnowledgeStore {
    friend struct detail::SymbolicKernel;
    friend class ManagedKnowledgeStore;
    using Id=std::uint32_t;
    struct Node {
        Id lo,hi;
        unsigned level;
    };
    struct Memo {
        U key;
        Id value,epoch;
    };
    struct Key {
        U hash,offset,length;
        Id root;
        bool occupied;
    };
    struct OpEntry {
        Id a,b,result;
        SetOp op;
        bool occupied;
    };
    public:
    class Handle {
        friend class KnowledgeStore;
        friend class ManagedKnowledgeStore;
        const KnowledgeStore* owner_=nullptr;
        Id id_=0;
        Handle(const KnowledgeStore* owner,Id id):owner_(owner),id_(id){
        }
        public: Handle()=default;
    };
    struct Config {
        U nodes=16384,keys=16384,entries=256,memo=4096,operations=512;
        SymbolicLimits symbolic{};
    };
    struct Metrics {
        U builds=0,weight_hits=0,operation_hits=0,intern_hits=0,imports=0,rollbacks=0,
            discarded_nodes=0,extension_hits=0,extension_steps=0,planned_merges=0,scratch_retries=0;
    };
    private:
    Stats st_{};
    SymbolicLimits limits_;
    Budget budget_;
    Array<Node> nodes_;
    Array<Id> unique_,slots_,scratch_;
    Array<Memo> memo_;
    Array<U> keys_;
    Array<Key> entries_;
    Array<OpEntry> ops_;
    Id used_=2,epoch_=0;
    U key_used_=0,fuel_=0;
    bool ready_=false;
    Metrics metrics_{};
    static U hash(U x){
        return DecisionIndex::hash(x);
    }
    bool valid(Handle h)const{
        return ready_&&h.owner_==this&&h.id_<used_;
    }
    void spend(){
        if(!fuel_){
            st_.limit_reason=LimitReason::fuel;
            throw Limit{LimitReason::fuel};
        }
        --fuel_;
    }
    unsigned level(Id i)const{
        return i<2?64:nodes_.p[i].level;
    }
    Id child(Id i,unsigned bit,unsigned lev)const{
        return level(i)==lev?(bit?nodes_.p[i].hi:nodes_.p[i].lo):i;
    }
    U slot_for(unsigned lev,Id lo,Id hi)const{
        return hash((U(lo)<<32)^hi^U(lev)*0x9e3779b97f4a7c15ULL)&(unique_.capacity-1);
    }
    Id intern(unsigned lev,Id lo,Id hi){
        if(lo==hi)return lo;
        U j=slot_for(lev,lo,hi);
        while(unique_[j]){
            spend();
            Id id=unique_[j];
            const auto& n=nodes_[id];
            if(n.level==lev&&n.lo==lo&&n.hi==hi){
                ++metrics_.intern_hits;
                return id;
            }
            j=(j+1)&(unique_.capacity-1);
        }
        if(used_==nodes_.capacity){
            st_.limit_reason=LimitReason::node_limit;
            throw Limit{LimitReason::node_limit};
        }
        Id id=used_++;
        nodes_[id]={lo,hi,lev};
        unique_[j]=id;
        slots_[id]=Id(j);
        return id;
    }
    void next_epoch(){
        if(++epoch_==0){
            std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
            epoch_=1;
        }
    }
    void rollback(Id start){
        while(used_>start){
            --used_;
            unique_[slots_[used_]]=0;
        }
        next_epoch();
        ++metrics_.rollbacks;
    }
    // Reclaim only transient nodes from this operation. Existing IDs and
    // all published handles remain unchanged. Reverse deletion preserves
    // the open-addressing probe invariant for every pre-transaction node.
    Id commit(Id start,Id root){
        std::fill(scratch_.p.get()+start,scratch_.p.get()+used_,Id(0));
        auto mark=[&](auto&& self,Id i)->void{
            if(i<start||scratch_[i])return;
            scratch_[i]=1;
            self(self,nodes_[i].lo);
            self(self,nodes_[i].hi);
        };
        mark(mark,root);
        Id end=used_;
        for(Id i=end;i>start;)unique_[slots_[--i]]=0;
        Id next=start;
        auto remap=[&](Id i){
            return i<start?i:scratch_[i];
        };
        for(Id i=start;i<end;++i)if(scratch_[i]){
            auto n=nodes_[i];
            n.lo=remap(n.lo);
            n.hi=remap(n.hi);
            U j=slot_for(n.level,n.lo,n.hi);
            while(unique_[j])j=(j+1)&(unique_.capacity-1);
            nodes_[next]=n;
            slots_[next]=Id(j);
            unique_[j]=next;
            scratch_[i]=next++;
        }
        root=remap(root);
        used_=next;
        metrics_.discarded_nodes+=end-next;
        next_epoch();
        return root;
    }
    Id apply(Id a,Id b,SetOp op){
        return detail::SymbolicKernel::apply(*this,a,b,op);
    }
    Id sum(Id a,Id b,unsigned lev,unsigned carry){
        return detail::SymbolicKernel::sum(*this,a,b,lev,carry);
    }
    Id shifted(Id id,unsigned lev,unsigned carry,U x){
        return detail::SymbolicKernel::shift(*this,id,lev,carry,x);
    }
    Handle extend_cached(Id root,Input missing,U fuel){
        Id start=used_;
        fuel_=fuel;
        U steps=0;
        try{
            for(U x:missing){
                if(!x||root==1)continue;
                next_epoch();
                Id shift=shifted(root,0,0,x);
                next_epoch();
                root=apply(root,shift,SetOp::unite);
                ++steps;
            }
            root=commit(start,root);
            ++metrics_.extension_hits;
            metrics_.extension_steps+=steps;
            return Handle(this,root);
        }catch(const Limit&){
            rollback(start);
            return {};
        }
    }
    U operation_slot(Id x,Id y,SetOp op)const{
        return hash((U(x)<<32)^y^U(op)*0x9e3779b97f4a7c15ULL)&(ops_.capacity-1);
    }
    bool cached_operation(Id x,Id y,SetOp op)const{
        if(op!=SetOp::difference&&x>y)std::swap(x,y);
        const auto& e=ops_.p[operation_slot(x,y,op)];
        return e.occupied&&e.a==x&&e.b==y&&e.op==op;
    }
    U node_count(Id root){
        std::fill_n(scratch_.p.get(),used_,Id(0));
        U n=0;
        auto walk=[&](auto&& self,Id i)->void{
            if(i<2||scratch_[i])return;
            scratch_[i]=1;
            ++n;
            self(self,nodes_[i].lo);
            self(self,nodes_[i].hi);
        };
        walk(walk,root);
        return n;
    }
    void observe(const DecisionIndex& d){
        st_.peak=std::max(st_.peak,st_.live+d.peak_heap());
    }
    void release(){
        nodes_.clear();
        unique_.clear();
        slots_.clear();
        scratch_.clear();
        memo_.clear();
        keys_.clear();
        entries_.clear();
        ops_.clear();
        ready_=false;
    }
    void remember_verified(Input a,Handle result){
        if(!valid(result)||a.size()>limits_.max_items)return;
        try{
            SortedScratch sorted(budget_,a.size());
            U n=0,h=0x9e3779b97f4a7c15ULL;
            for(U x:a)if(x)sorted[n++]=x;
            std::sort(sorted.data(),sorted.data()+n);
            for(U i=0;i<n;++i)h=hash(h^sorted[i]);
            U slot=hash(h^n)&(entries_.capacity-1);
            for(U j=0;j<entries_.capacity;++j){
                auto& e=entries_[slot];
                if(!e.occupied){
                    if(n<=keys_.capacity-key_used_){
                        if(n)std::copy_n(sorted.data(),n,keys_.p.get()+key_used_);
                        e={h,key_used_,n,result.id_,true};
                        key_used_+=n;
                    }
                    return;
                }
                if(e.hash==h&&e.length==n&&(!n||std::equal(sorted.data(),sorted.data()+n,
                    keys_.p.get()+e.offset)))return;
                slot=(slot+1)&(entries_.capacity-1);
            }
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
    }
    static bool valid_op(SetOp op){
        return detail::valid_set_op(op);
    }
    public:
    static constexpr Config compact_config(){
        return {512,1024,64,512,64};
    }
    explicit KnowledgeStore(U cap=64ULL<<20):KnowledgeStore(cap,cap>=(1ULL<<20)?Config{}
        :compact_config()){
    }
    KnowledgeStore(U cap,Config c):limits_(c.symbolic),budget_{cap,st_},nodes_(budget_),
        unique_(budget_),slots_(budget_),scratch_(budget_),memo_(budget_),keys_(budget_),
        entries_(budget_),ops_(budget_){
        if(c.nodes<2||c.nodes>max_symbolic_nodes){
            st_.limit_reason=LimitReason::node_limit;
            return;
        }
        if(!c.memo||!std::has_single_bit(c.memo)||!c.entries||!std::has_single_bit(c.entries)
            ||!c.operations||!std::has_single_bit(c.operations)){
            st_.limit_reason=LimitReason::unspecified;
            return;
        }
        try{
            nodes_.reserve(c.nodes);
            unique_.reserve(2*std::bit_ceil(c.nodes));
            slots_.reserve(c.nodes);
            scratch_.reserve(c.nodes);
            memo_.reserve(c.memo);
            keys_.reserve(c.keys);
            entries_.reserve(c.entries);
            ops_.reserve(c.operations);
            std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
            std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
            std::fill_n(entries_.p.get(),entries_.capacity,Key{});
            std::fill_n(ops_.p.get(),ops_.capacity,OpEntry{});
            ready_=true;
        }catch(const Limit&){
            release();
        }catch(const std::bad_alloc&){
            release();
        }
    }
    KnowledgeStore(const KnowledgeStore&)=delete;
    KnowledgeStore& operator=(const KnowledgeStore&)=delete;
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
    U nodes()const{
        return ready_?used_-2:0;
    }
    const Metrics& metrics()const{
        return metrics_;
    }
    bool contains(Handle h)const{
        return valid(h);
    }
    Answer query(Handle h,U t)const{
        if(!valid(h))return Answer::resource;
        Id i=h.id_;
        while(i>=2){
            const auto& n=nodes_.p[i];
            i=((t>>n.level)&1)?n.hi:n.lo;
        }
        return i?Answer::yes:Answer::no;
    }
    Answer equivalent(Handle a,Handle b)const{
        return !valid(a)||!valid(b)?Answer::resource:(a.id_==b.id_?Answer::yes:Answer::no);
    }
    // Existing graph is caller-owned; its memory is excluded from store cap.
    Handle import_graph(const DecisionIndex& src,U fuel=12000000){
        if(!ready_)return {};
        st_.limit_reason=LimitReason::none;
        if(!src.ready_){st_.limit_reason=LimitReason::unspecified;return {};}
        if(src.used_>nodes_.capacity){st_.limit_reason=LimitReason::node_limit;return {};}
        Id start=used_;
        fuel_=fuel;
        try{
            scratch_[0]=0;
            scratch_[1]=1;
            for(Id i=2;i<src.used_;++i){
                spend();
                const auto& n=src.nodes_.p[i];
                scratch_[i]=intern(n.level,scratch_[n.lo],scratch_[n.hi]);
            }
            ++metrics_.imports;
            return Handle(this,scratch_[src.root_]);
        }
        catch(const Limit&){
            rollback(start);
            return {};
        }
    }
    // Exact canonical multiset cache. Zero weights have no effect. Hashes
    // accelerate lookup only; full sorted keys are compared on every hit.
    Handle compile(Input a,U fuel=12000000){
        if(!ready_)return {};
        st_.limit_reason=LimitReason::none;
        if(a.size()>limits_.max_items){st_.limit_reason=LimitReason::item_limit;return {};}
        try{
            SortedScratch sorted(budget_,a.size());
            U n=0,h=0x9e3779b97f4a7c15ULL;
            for(U x:a)if(x)sorted[n++]=x;
            std::sort(sorted.data(),sorted.data()+n);
            for(U i=0;i<n;++i)h=hash(h^sorted[i]);
            U slot=hash(h^n)&(entries_.capacity-1),free=entries_.capacity;
            for(U j=0;j<entries_.capacity;++j){
                const auto& e=entries_[slot];
                if(!e.occupied){
                    free=slot;
                    break;
                }
                if(e.hash==h&&e.length==n&&(!n||std::equal(sorted.data(),sorted.data()+n,
                    keys_.p.get()+e.offset))){
                    ++metrics_.weight_hits;
                    return Handle(this,e.root);
                }
                slot=(slot+1)&(entries_.capacity-1);
            }
            Handle result;
            // Bounded exact submultiset reuse: only try near matches, with at
            // most eight missing weights. Candidate selection cannot affect truth.
            if(n>=16){
                const Key* best=nullptr;
                U best_n=n>8?n-9:0;
                for(U j=0;j<std::min<U>(entries_.capacity,256);++j){
                    const auto& e=entries_[j];
                    if(!e.occupied||e.length<=best_n||e.length>=n)continue;
                    U i=0,k=0;
                    while(i<n&&k<e.length){
                        U x=keys_.p[e.offset+k];
                        if(sorted[i]<x)++i;
                        else if(sorted[i]==x){
                            ++i;
                            ++k;
                        }else break;
                    }
                    if(k==e.length){
                        best=&e;
                        best_n=e.length;
                        if(best_n==n-1)break;
                    }
                }
                if(best){
                    std::array<U,8> missing{};
                    U k=0,m=0;
                    for(U i=0;i<n;++i){
                        if(k<best->length&&sorted[i]==keys_.p[best->offset+k])++k;
                        else missing[m++]=sorted[i];
                    }
                    result=extend_cached(best->root,{
                        missing.data(),std::size_t(m)
                    },fuel);
                }
            }
            if(!valid(result)){
                ++metrics_.builds;
                DecisionIndex d(budget_.cap-st_.live,limits_);
                bool ok=d.build({sorted.data(),std::size_t(n)},fuel);
                observe(d);
                if(!ok){st_.limit_reason=failure_reason(d.limit_reason());return {};}
                result=import_graph(d,fuel);
            }
            if(valid(result)&&free<entries_.capacity&&n<=keys_.capacity-key_used_){
                if(n)std::copy_n(sorted.data(),n,keys_.p.get()+key_used_);
                entries_[free]={h,key_used_,n,result.id_,true};
                key_used_+=n;
            }
            if(valid(result))st_.limit_reason=LimitReason::none;
            return result;
        }catch(const Limit&){
            return {};
        }catch(const std::bad_alloc&){
            return {};
        }
    }
    // Shared-pool algebra. Result cache keys contain exact canonical roots.
    // On failure, old handles and committed nodes survive unchanged.
    Handle compose(Handle a,Handle b,SetOp op,U fuel=12000000){
        if(!ready_)return {};
        st_.limit_reason=LimitReason::none;
        if(!valid(a)||!valid(b)||!valid_op(op)){
            st_.limit_reason=LimitReason::unspecified;
            return {};
        }
        Id x=a.id_,y=b.id_;
        if(op!=SetOp::difference&&x>y)std::swap(x,y);
        U slot=operation_slot(x,y,op);
        auto& e=ops_[slot];
        if(e.occupied&&e.a==x&&e.b==y&&e.op==op){
            ++metrics_.operation_hits;
            return Handle(this,e.result);
        }
        Id start=used_;
        fuel_=fuel;
        next_epoch();
        try{
            Id r=op==SetOp::minkowski?sum(x,y,0,0):apply(x,y,op);
            r=commit(start,r);
            e={x,y,r,op,true};
            return Handle(this,r);
        }
        catch(const Limit& failure){
            rollback(start);
            if(op!=SetOp::minkowski || failure.reason!=LimitReason::node_limit || !fuel_)return {};
            // Scratch graphs share the remaining cap. Use remaining fuel, not a fresh
            // allowance. Only the canonical result is imported into the store.
            const U remaining=fuel_;
            const U available=budget_.cap-st_.live;
            DecisionIndex left(available,limits_);
            if(!export_graph(Handle(this,x),left)){
                observe(left);
                st_.limit_reason=failure_reason(left.limit_reason());
                return {};
            }
            observe(left);
            DecisionIndex right(available-left.live_heap(),limits_);
            bool ok=export_graph(Handle(this,y),right);
            st_.peak=std::max(st_.peak,st_.live+left.live_heap()+right.peak_heap());
            if(!ok){st_.limit_reason=failure_reason(right.limit_reason());return {};}
            DecisionIndex result(available-left.live_heap()-right.live_heap(),limits_);
            ok=result.compose(left,right,op,remaining);
            st_.peak=std::max(st_.peak,st_.live+left.live_heap()+right.live_heap()
                +result.peak_heap());
            if(!ok){st_.limit_reason=failure_reason(result.limit_reason());return {};}
            left.clear();
            right.clear();
            auto h=import_graph(result,result.fuel_);
            if(valid(h)){
                e={x,y,h.id_,op,true};
                ++metrics_.scratch_retries;
            }
            return h;
        }
    }
    // Bounded greedy execution graph: cached operations first, then the
    // smallest graph-size product (sum for Boolean set operations). This is
    // a heuristic, not a globally optimal planner. Successful intermediate
    // results remain in the store if a later merge exhausts resources.
    Handle compose_many(std::span<const Handle> operands,SetOp op,U fuel_per_merge=12000000){
        if(!ready_)return {};
        st_.limit_reason=LimitReason::none;
        if(operands.empty()||!valid_op(op)||op==SetOp::difference){
            st_.limit_reason=LimitReason::unspecified;
            return {};
        }
        if(operands.size()>64){st_.limit_reason=LimitReason::item_limit;return {};}
        std::array<Handle,64> work;
        std::array<U,64> size;
        U n=operands.size();
        for(U i=0;i<n;++i){
            if(!valid(operands[i])){st_.limit_reason=LimitReason::unspecified;return {};}
            work[i]=operands[i];
            size[i]=node_count(work[i].id_)+1;
        }
        while(n>1){
            U bi=0,bj=1,best=~U(0);
            bool hit=false;
            for(U i=0;i<n;++i)for(U j=i+1;j<n;++j){
                bool cached=cached_operation(work[i].id_,work[j].id_,op);
                U cost=op==SetOp::minkowski?size[i]*size[j]:size[i]+size[j];
                if((cached&&!hit)||(cached==hit&&cost<best)){
                    bi=i;
                    bj=j;
                    best=cost;
                    hit=cached;
                }
            }
            auto result=compose(work[bi],work[bj],op,fuel_per_merge);
            if(!valid(result))return {};
            ++metrics_.planned_merges;
            work[bi]=result;
            size[bi]=node_count(result.id_)+1;
            --n;
            if(bj!=n){
                work[bj]=work[n];
                size[bj]=size[n];
            }
        }
        return work[0];
    }
    // Export only the reachable nodes, in canonical low-before-high order.
    // All export scratch and result allocations belong to destination cap.
    bool export_graph(Handle h,DecisionIndex& dst)const{
        dst.clear();
        if(!valid(h)){dst.st_.limit_reason=LimitReason::unspecified;return false;}
        try{
            Array<Id> map(dst.budget_);
            map.reserve(used_);
            std::fill_n(map.p.get(),used_,Id(0));
            U count=2;
            auto mark=[&](auto&& self,Id i)->void{
                if(i<2||map[i])return;
                map[i]=1;
                ++count;
                self(self,nodes_.p[i].lo);
                self(self,nodes_.p[i].hi);
            };
            mark(mark,h.id_);
            std::fill_n(map.p.get(),used_,Id(0));
            if(count>dst.limits_.effective_max_nodes()){
                dst.st_.limit_reason=LimitReason::node_limit;
                return false;
            }
            dst.nodes_.reserve(count);
            dst.nodes_[0]={0,0,64};
            dst.nodes_[1]={1,1,64};
            Id next=2;
            auto copy=[&](auto&& self,Id i)->Id{
                if(i<2)return i;
                if(map[i])return map[i];
                const auto& n=nodes_.p[i];
                Id lo=self(self,n.lo),hi=self(self,n.hi),v=next++;
                dst.nodes_[v]={lo,hi,n.level};
                map[i]=v;
                return v;
            };
            dst.root_=copy(copy,h.id_);
            dst.used_=next;
            dst.ready_=true;
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        dst.discard();
        return false;
    }
    // Trusted means provenance is established externally; format validation
    // is not proof of the weights. Verified import reconstructs semantics.
    Handle restore_trusted(std::span<const std::byte> bytes,U fuel=12000000){
        if(!ready_)return {};
        DecisionIndex d(budget_.cap-st_.live,limits_);
        bool ok=d.restore_trusted_snapshot(bytes,fuel);
        observe(d);
        if(!ok){st_.limit_reason=failure_reason(d.limit_reason());return {};}
        return import_graph(d,fuel);
    }
    Handle restore_verified(Input weights,std::span<const std::byte> bytes,U fuel=12000000){
        if(!ready_)return {};
        DecisionIndex d(budget_.cap-st_.live,limits_);
        bool ok=d.verify_snapshot(weights,bytes,fuel);
        observe(d);
        if(!ok){st_.limit_reason=failure_reason(d.limit_reason());return {};}
        auto h=import_graph(d,fuel);
        d.clear();
        remember_verified(weights,h);
        if(valid(h))st_.limit_reason=LimitReason::none;
        return h;
    }
};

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

// SHA-256 of portable checkpoint payloads. Integrity/content identity only;
// no authentication or assertion of the original weight provenance.
inline std::array<std::byte,32> checkpoint_sha256(std::span<const std::byte> bytes){
    constexpr std::array<std::uint32_t,64> k={
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    std::array<std::uint32_t,8> h={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,
        0x9b05688c,0x1f83d9ab,0x5be0cd19};
    auto block=[&](const std::byte* p){
        std::array<std::uint32_t,64> w{};
        for(unsigned i=0;i<16;++i)for(unsigned j=0;j<4;
            ++j)w[i]=(w[i]<<8)|std::to_integer<unsigned>(p[4*i+j]);
        for(unsigned i=16;i<64;++i){
            auto x=w[i-15],y=w[i-2];
            w[i]=w[i-16]+(std::rotr(x,7)^std::rotr(x,18)^(x>>3))+w[i-7]+(std::rotr(y,
                17)^std::rotr(y,19)^(y>>10));
        }
        auto a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],z=h[7];
        for(unsigned i=0;i<64;++i){
            auto t=z+(std::rotr(e,6)^std::rotr(e,11)^std::rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i];
            auto v=(std::rotr(a,2)^std::rotr(a,13)^std::rotr(a,22))+((a&b)^(a&c)^(b&c));
            z=g;
            g=f;
            f=e;
            e=d+t;
            d=c;
            c=b;
            b=a;
            a=t+v;
        }
        h[0]+=a;
        h[1]+=b;
        h[2]+=c;
        h[3]+=d;
        h[4]+=e;
        h[5]+=f;
        h[6]+=g;
        h[7]+=z;
    };
    std::size_t pos=0;
    while(bytes.size()-pos>=64){
        block(bytes.data()+pos);
        pos+=64;
    }
    std::array<std::byte,128> tail{};
    auto rem=bytes.size()-pos;
    if(rem)std::copy_n(bytes.data()+pos,rem,tail.data());
    tail[rem]=std::byte{0x80};
    unsigned length=rem<56?64:128;
    U bits=U(bytes.size())*8;
    for(unsigned i=0;i<8;++i)tail[length-1-i]=std::byte((bits>>(8*i))&255);
    block(tail.data());
    if(length==128)block(tail.data()+64);
    std::array<std::byte,32> out{};
    for(unsigned i=0;i<8;++i)for(unsigned j=0;j<4;++j)out[i*4+j]=std::byte((h[i]>>(24-8*j))&255);
    return out;
}

// Managed lifetime layer. All published handles are leases; copies refer
// to the same lease. release() invalidates all its copies. The store must
// outlive its handles. All methods synchronize; immutable queries may run
// concurrently, while mutations and checkpoint generation are exclusive.
// Heap cap covers the underlying store; fixed lease table, mutex, stack,
// caller-owned buffers and caller-owned exported graphs are excluded.
class ManagedKnowledgeStore {
    using Id=std::uint32_t;
    public:
    static constexpr unsigned max_leases=256;
    class Handle {
        friend class ManagedKnowledgeStore;
        const ManagedKnowledgeStore* owner_=nullptr;
        unsigned slot_=0;
        U generation_=0;
        Handle(const ManagedKnowledgeStore* o,unsigned s,U g):owner_(o),slot_(s),generation_(g){
        }
        public:Handle()=default;
    };
    struct Metrics {
        U collections=0,reclaimed_nodes=0,pressure_retries=0,releases=0,checkpoint_writes=0,
            checkpoint_restores=0;
    };
    private:
    struct Lease {
        Id root=0;
        U generation=0;
    };
    KnowledgeStore store_;
    mutable std::shared_mutex mutex_;
    std::array<Lease,max_leases> leases_{};
    U serial_=0,last_collected_release_=0;
    Metrics metrics_{};
    static constexpr U magic=0x31504b43435341ULL;
    bool valid(Handle h)const{
        return store_.ready_&&h.owner_==this&&h.slot_<max_leases&&h.generation_
            &&leases_[h.slot_].generation==h.generation_;
    }
    unsigned free_slot()const{
        if(serial_==~U(0))return max_leases;
        for(unsigned i=0;i<max_leases;++i)if(!leases_[i].generation)return i;
        return max_leases;
    }
    KnowledgeStore::Handle raw(Handle h)const{
        return KnowledgeStore::Handle(&store_,leases_[h.slot_].root);
    }
    Handle publish(unsigned slot,Id root){
        leases_[slot]={root,++serial_};
        return Handle(this,slot,serial_);
    }
    Handle publish(unsigned slot,KnowledgeStore::Handle h){
        return store_.valid(h)?publish(slot,h.id_):Handle{};
    }
    // All cached but unleased roots are weak. At pressure, trace every
    // live lease, compact in topological order, retain a bounded set of
    // still-live cache associations, then remap leases and unique table.
    // No heap allocations or fuel required.
    U collect_locked(){
        if(!store_.ready_)return 0;
        auto& s=store_;
        Id old=s.used_;
        std::fill_n(s.scratch_.p.get(),old,Id(0));
        s.scratch_[1]=1;
        auto mark=[&](auto&& self,Id i)->void{
            if(i<2||s.scratch_[i])return;
            s.scratch_[i]=1;
            self(self,s.nodes_[i].lo);
            self(self,s.nodes_[i].hi);
        };
        for(const auto& l:leases_)if(l.generation)mark(mark,l.root);
        Id next=2;
        for(Id i=2;i<old;++i)if(s.scratch_[i]){
            auto n=s.nodes_[i];
            n.lo=s.scratch_[n.lo];
            n.hi=s.scratch_[n.hi];
            s.nodes_[next]=n;
            s.scratch_[i]=next++;
        }
        for(auto& l:leases_)if(l.generation)l.root=s.scratch_[l.root];
        s.used_=next;
        std::fill_n(s.unique_.p.get(),s.unique_.capacity,Id(0));
        for(Id i=2;i<next;++i){
            auto n=s.nodes_[i];
            U j=s.slot_for(n.level,n.lo,n.hi);
            while(s.unique_[j])j=(j+1)&(s.unique_.capacity-1);
            s.unique_[j]=i;
            s.slots_[i]=Id(j);
        }
        auto retained=[&](Id i){
            return i<2||s.scratch_[i]!=0;
        };
        // Bounded stack workspace; larger configurations may discard extra
        // cache metadata, but never a leased mathematical function.
        std::array<KnowledgeStore::Key,256> keep{};
        U nk=0;
        for(U i=0;i<s.entries_.capacity&&nk<keep.size();++i){
            auto e=s.entries_[i];
            if(e.occupied&&retained(e.root)){
                e.root=s.scratch_[e.root];
                keep[nk++]=e;
            }
        }
        std::sort(keep.begin(),keep.begin()+nk,[](const auto& a,const auto& b){
            return a.offset<b.offset;
        });
        s.key_used_=0;
        std::fill_n(s.entries_.p.get(),s.entries_.capacity,KnowledgeStore::Key{});
        for(U i=0;i<nk;++i){
            auto e=keep[i];
            if(e.length&&e.offset!=s.key_used_)std::copy_n(s.keys_.p.get()+e.offset,e.length,
                s.keys_.p.get()+s.key_used_);
            e.offset=s.key_used_;
            s.key_used_+=e.length;
            U j=KnowledgeStore::hash(e.hash^e.length)&(s.entries_.capacity-1);
            while(s.entries_[j].occupied)j=(j+1)&(s.entries_.capacity-1);
            s.entries_[j]=e;
        }
        std::array<KnowledgeStore::OpEntry,256> ops{};
        U no=0;
        for(U i=0;i<s.ops_.capacity&&no<ops.size();++i){
            auto e=s.ops_[i];
            if(e.occupied&&retained(e.a)&&retained(e.b)&&retained(e.result)){
                e.a=s.scratch_[e.a];
                e.b=s.scratch_[e.b];
                e.result=s.scratch_[e.result];
                ops[no++]=e;
            }
        }
        std::fill_n(s.ops_.p.get(),s.ops_.capacity,KnowledgeStore::OpEntry{});
        for(U i=0;i<no;++i){
            auto e=ops[i];
            s.ops_[s.operation_slot(e.a,e.b,e.op)]=e;
        }
        s.next_epoch();
        last_collected_release_=metrics_.releases;
        ++metrics_.collections;
        metrics_.reclaimed_nodes+=old-next;
        return old-next;
    }
    template<class F>Handle attempt(unsigned slot,U fuel,F&& f){
        auto h=f();
        if(!store_.valid(h)&&fuel){
            ++metrics_.pressure_retries;
            collect_locked();
            h=f();
        }
        return publish(slot,h);
    }
    static U get(std::span<const std::byte> b,U p,unsigned n){
        U x=0;
        for(unsigned j=0;j<n;++j)x|=U(std::to_integer<unsigned>(b[p+j]))<<(8*j);
        return x;
    }
    static void put(std::span<std::byte> b,U p,U x,unsigned n){
        for(unsigned j=0;j<n;++j)b[p+j]=std::byte((x>>(8*j))&255);
    }
    static U bytes_for(U n,U roots){
        return 24+12*(n-2)+4*roots+32;
    }
    // Canonical low-before-high postorder across the explicitly ordered
    // root list. Sharing across roots is serialized once. Caller holds lock.
    Id checkpoint_map(std::span<const Handle> roots,std::span<std::byte> out){
        auto& s=store_;
        std::fill_n(s.scratch_.p.get(),s.used_,Id(0));
        s.scratch_[1]=1;
        Id next=2;
        auto visit=[&](auto&& self,Id i)->Id{
            if(i<2||s.scratch_[i])return s.scratch_[i];
            auto n=s.nodes_[i];
            Id lo=self(self,n.lo),hi=self(self,n.hi),v=next++;
            s.scratch_[i]=v;
            if(!out.empty()){
                U p=24+12*U(v-2);
                put(out,p,n.level,4);
                put(out,p+4,lo,4);
                put(out,p+8,hi,4);
            }
            return v;
        };
        for(auto h:roots)visit(visit,leases_[h.slot_].root);
        return next;
    }
    public:
    explicit ManagedKnowledgeStore(U cap=64ULL<<20):store_(cap){
    }
    ManagedKnowledgeStore(U cap,KnowledgeStore::Config cfg):store_(cap,cfg){
    }
    ManagedKnowledgeStore(const ManagedKnowledgeStore&)=delete;
    ManagedKnowledgeStore& operator=(const ManagedKnowledgeStore&)=delete;
    bool ready()const{
        std::shared_lock lock(mutex_);
        return store_.ready();
    }
    U nodes()const{
        std::shared_lock lock(mutex_);
        return store_.nodes();
    }
    U live_heap()const{
        std::shared_lock lock(mutex_);
        return store_.live_heap();
    }
    U peak_heap()const{
        std::shared_lock lock(mutex_);
        return store_.peak_heap();
    }
    Metrics metrics()const{
        std::shared_lock lock(mutex_);
        return metrics_;
    }
    KnowledgeStore::Metrics cache_metrics()const{
        std::shared_lock lock(mutex_);
        return store_.metrics();
    }
    bool contains(Handle h)const{
        std::shared_lock lock(mutex_);
        return valid(h);
    }
    Answer query(Handle h,U target)const{
        std::shared_lock lock(mutex_);
        return valid(h)?store_.query(raw(h),target):Answer::resource;
    }
    Answer equivalent(Handle a,Handle b)const{
        std::shared_lock lock(mutex_);
        return valid(a)&&valid(b)?store_.equivalent(raw(a),raw(b)):Answer::resource;
    }
    bool release(Handle h){
        std::unique_lock lock(mutex_);
        if(!valid(h))return false;
        leases_[h.slot_]={};
        ++metrics_.releases;
        return true;
    }
    U collect(){
        std::unique_lock lock(mutex_);
        return collect_locked();
    }
    Handle compile(Input a,U fuel=12000000){
        std::unique_lock lock(mutex_);
        unsigned slot=free_slot();
        if(!store_.ready_||slot==max_leases||a.size()>store_.limits_.max_items)return {};
        U keys=store_.key_used_,hits=store_.metrics_.weight_hits;
        auto h=attempt(slot,fuel,[&]{
            return store_.compile(a,fuel);
        });
        // If a nonempty new key could not be cached and released leases
        // exist, make one bounded maintenance pass and remember its proof.
        if(valid(h)&&fuel&&a.size()<=store_.keys_.capacity&&metrics_.releases
            !=last_collected_release_&&store_.key_used_==keys&&store_.metrics_.weight_hits==hits
            &&std::any_of(a.begin(),a.end(),[](U x){
            return x!=0;
        })){
            collect_locked();
            store_.remember_verified(a,raw(h));
        }
        return h;
    }
    Handle compose(Handle a,Handle b,SetOp op,U fuel=12000000){
        std::unique_lock lock(mutex_);
        unsigned slot=free_slot();
        if(slot==max_leases||!valid(a)||!valid(b)||!KnowledgeStore::valid_op(op))return {};
        return attempt(slot,fuel,[&]{
            return store_.compose(raw(a),raw(b),op,fuel);
        });
    }
    Handle compose_many(std::span<const Handle> operands,SetOp op,U fuel=12000000){
        std::unique_lock lock(mutex_);
        unsigned slot=free_slot();
        if(slot==max_leases||operands.empty()||operands.size()>64||op==SetOp::difference
            ||!KnowledgeStore::valid_op(op))return {};
        for(auto h:operands)if(!valid(h))return {};
        return attempt(slot,fuel,[&]{
            std::array<KnowledgeStore::Handle,64> work;
            for(U i=0;i<operands.size();++i)work[i]=raw(operands[i]);
            return store_.compose_many({work.data(),operands.size()},op,fuel);
        });
    }
    bool export_graph(Handle h,DecisionIndex& dst)const{
        std::shared_lock lock(mutex_);
        return valid(h)&&store_.export_graph(raw(h),dst);
    }
    Handle restore_verified(Input weights,std::span<const std::byte> bytes,U fuel=12000000){
        std::unique_lock lock(mutex_);
        unsigned slot=free_slot();
        if(slot==max_leases||!store_.ready_)return {};
        return publish(slot,store_.restore_verified(weights,bytes,fuel));
    }
    U checkpoint_size(std::span<const Handle> roots){
        std::unique_lock lock(mutex_);
        if(!store_.ready_||roots.empty()||roots.size()>max_leases)return 0;
        for(auto h:roots)if(!valid(h))return 0;
        return bytes_for(checkpoint_map(roots,{}),roots.size());
    }
    bool write_checkpoint(std::span<const Handle> roots,std::span<std::byte> out){
        std::unique_lock lock(mutex_);
        if(!store_.ready_||roots.empty()||roots.size()>max_leases)return false;
        for(auto h:roots)if(!valid(h))return false;
        Id n=checkpoint_map(roots,{});
        if(out.size()!=bytes_for(n,roots.size()))return false;
        checkpoint_map(roots,out);
        put(out,0,magic,8);
        put(out,8,n,8);
        put(out,16,roots.size(),8);
        U p=24+12*U(n-2);
        for(auto h:roots){
            put(out,p,store_.scratch_[leases_[h.slot_].root],4);
            p+=4;
        }
        auto digest=checkpoint_sha256(out.first(p));
        std::copy(digest.begin(),digest.end(),out.subspan(p).begin());
        ++metrics_.checkpoint_writes;
        return true;
    }
    // Structural and SHA-256 validation, NOT proof of provenance. Roots are
    // installed atomically; on any failure existing leases and output remain
    // unchanged. No weight-cache associations are restored implicitly.
    bool restore_checkpoint_trusted(std::span<const std::byte> in,std::span<Handle> out,
        U fuel=12000000){
        std::unique_lock lock(mutex_);
        auto& s=store_;
        if(!s.ready_||in.size()<60||get(in,0,8)!=magic)return false;
        U n=get(in,8,8),nr=get(in,16,8);
        if(n<2||n>s.nodes_.capacity||!nr||nr>max_leases||out.size()!=nr||in.size()!=bytes_for(n,
            nr)||nr>~U(0)-serial_)return false;
        std::array<unsigned,max_leases> free{};
        U available=0;
        for(unsigned i=0;i<max_leases&&available<nr;++i)if(!leases_[i].generation)free[available++]
            =i;
        if(available!=nr)return false;
        U payload=in.size()-32;
        auto digest=checkpoint_sha256(in.first(payload));
        if(!std::equal(digest.begin(),digest.end(),in.subspan(payload).begin()))return false;
        auto lev=[&](U i)->U{
            return i<2?64:get(in,24+12*(i-2),4);
        };
        for(U i=2;i<n;++i){
            U p=24+12*(i-2),l=get(in,p,4),lo=get(in,p+4,4),hi=get(in,p+8,4);
            if(l>=64||lo>=i||hi>=i||lo==hi||lev(lo)<=l||lev(hi)<=l)return false;
        }
        U roots_pos=24+12*(n-2);
        std::array<Id,max_leases> roots{};
        for(U i=0;i<nr;++i){
            U r=get(in,roots_pos+4*i,4);
            if(r>=n)return false;
            roots[i]=Id(r);
        }
        // Enforce canonical postorder and exclude unreachable nodes.
        std::fill_n(s.scratch_.p.get(),n,Id(0));
        Id next=2;
        auto check=[&](auto&& self,Id i)->bool{
            if(i<2||s.scratch_[i])return true;
            s.scratch_[i]=1;
            U p=24+12*U(i-2);
            return self(self,Id(get(in,p+4,4)))&&self(self,Id(get(in,p+8,4)))&&i==next++;
        };
        for(U i=0;i<nr;++i)if(!check(check,roots[i]))return false;
        if(next!=n)return false;
        Id start=s.used_;
        s.fuel_=fuel;
        s.scratch_[0]=0;
        s.scratch_[1]=1;
        try{
            for(Id i=2;i<n;++i){
                s.spend();
                U p=24+12*U(i-2);
                s.scratch_[i]=s.intern(unsigned(get(in,p,4)),s.scratch_[get(in,p+4,4)],
                    s.scratch_[get(in,p+8,4)]);
            }
            for(U i=0;i<nr;++i)roots[i]=s.scratch_[roots[i]];
            // Canonical reduced graph cannot contain duplicate triples.
            std::sort(s.scratch_.p.get()+2,s.scratch_.p.get()+n);
            if(std::adjacent_find(s.scratch_.p.get()+2,s.scratch_.p.get()+n)!=s.scratch_.p.get()
                +n)throw Limit{};
        }catch(const Limit&){
            s.rollback(start);
            return false;
        }
        for(U i=0;i<nr;++i)out[i]=publish(free[i],roots[i]);
        ++metrics_.checkpoint_restores;
        return true;
    }
};

// Workload-aware batch entry point. The compile threshold is a bounded
// heuristic. Release retained storage before any one-shot fallback.
struct BatchStats {
    U peak_heap=0,compiled_queries=0,fallback_queries=0;
    unsigned strategy=0;
    Answer status=Answer::yes;
};
inline BatchStats decide_batch(Input a,Input targets,std::span<Answer> out,U cap=64ULL<<20){
    BatchStats report;
    if(targets.size()!=out.size()){
        std::fill(out.begin(),out.end(),Answer::invalid);
        report.status=Answer::invalid;
        return report;
    }
    SuperIndex index(cap);
    bool compiled=false;
    if(targets.size()>=8){
        compiled=index.build(a);
        report.peak_heap=index.peak_heap();
        report.strategy=index.strategy();
    }
    for(std::size_t i=0;i<targets.size();++i){
        if(compiled){
            auto r=index.query(targets[i]);
            if(r!=Answer::resource){
                out[i]=r;
                ++report.compiled_queries;
                continue;
            }
            index.clear();
            compiled=false;
        }
        Stats s;
        out[i]=evaluate(a,targets[i],cap,"auto",s);
        if(out[i]==Answer::resource)report.status=Answer::resource;
        report.peak_heap=std::max(report.peak_heap,s.peak);
        ++report.fallback_queries;
    }
    return report;
}

// Adaptive exact set algebra. A range [lo,hi] denotes every integer
// coordinate in that range, scaled by a positive lattice stride. No wrapping.
// External immutable operands and caller buffers are not charged to destination.
class AdaptiveSet {
    public:
    enum class Kind {
        unavailable, empty, arithmetic, sparse, intervals, symbolic
    };
    struct Policy {
        U max_runs=4096, max_pairs=65536, fuel=12000000;
        bool symbolic_fallback=true;
    };
    struct Metrics {
        U interval_steps=0, symbolic_attempts=0, conversions=0, pair_count=0;
    };
    private:
    U cap_;
    SymbolicLimits limits_;
    Stats st_{};
    Budget b_;
    Array<Run> runs_;
    DecisionIndex diagram_;
    U n_=0, stride_=1, peak_=0;
    Kind kind_=Kind::unavailable;
    Metrics metrics_{};
    static constexpr U M=~U(0);
    static bool touches(Run a,Run b){
        return b.lo<=a.hi || b.lo-a.hi==1;
    }
    static void emit(Array<Run>& dst,U& n,Run r){
        if(n&&touches(dst[n-1],r))dst[n-1].hi=std::max(dst[n-1].hi,r.hi);
        else dst[n++]=r;
    }
    void finish(U n,U stride){
        st_.limit_reason=LimitReason::none;
        n_=n;
        stride_=stride;
        kind_=!n?Kind::empty:n==1?Kind::arithmetic:Kind::sparse;
        for(U i=0;i<n&&kind_==Kind::sparse;++i)if(runs_[i].lo!=runs_[i].hi)kind_=Kind::intervals;
    }
    void observe(U extra=0){
        peak_=std::max({peak_,st_.peak,st_.live+extra});
    }
    void invalidate(){
        observe(diagram_.live_heap());
        runs_.clear();
        diagram_.clear();
        n_=0;
        kind_=Kind::unavailable;
        stride_=1;
    }
    bool symbolic_build(Input a,const Policy& p){
        ++metrics_.symbolic_attempts;
        diagram_.budget_.cap=cap_;
        bool ok=diagram_.build(a,p.fuel);
        observe(diagram_.peak_heap());
        if(ok){kind_=Kind::symbolic;st_.limit_reason=LimitReason::none;}
        else st_.limit_reason=failure_reason(diagram_.limit_reason());
        return ok;
    }
    bool build_runs(Input a,const Policy& p){
        if(!p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
        U g=0;
        for(U x:a)g=std::gcd(g,x);
        if(!g)g=1;
        U bound=M/g;
        SortedScratch sorted(b_,a.size());
        std::copy(a.begin(),a.end(),sorted.data());
        std::sort(sorted.data(),sorted.data()+a.size());
        runs_.reserve(1);
        runs_[0]={0,0};
        U n=1,fuel=p.fuel;
        Array<Run> tmp(b_);
        auto step=[&](U x){
            if(!x)return;
            if(!fuel)throw Limit{LimitReason::fuel};
            --fuel;
            if(n==1&&runs_[0].lo==0&&x-1<=runs_[0].hi){
                runs_[0].hi+=std::min(x,bound-runs_[0].hi);
                ++metrics_.interval_steps;
                return;
            }
            if(n>p.max_runs)throw Limit{LimitReason::work_limit};
            if(n>fuel/2)throw Limit{LimitReason::fuel};
            fuel-=2*n;
            tmp.reserve(2*n);
            U i=0,j=0,m=0;
            while(i<n||(j<n&&runs_[j].lo<=bound-x)){
                bool shifted=i==n||(j<n&&runs_[j].lo<=bound-x&&runs_[j].lo+x<runs_[i].lo);
                Run r=shifted?runs_[j++]:runs_[i++];
                if(shifted){
                    r.lo+=x;
                    r.hi=std::min(r.hi,bound-x)+x;
                }
                emit(tmp,m,r);
            }
            if(m>p.max_runs)throw Limit{LimitReason::work_limit};
            runs_.swap(tmp);
            n=m;
            ++metrics_.interval_steps;
        };
        for(U i=0;i<a.size();){
            U x=sorted[i]/g,j=i+1;
            while(j<a.size()&&sorted[j]==sorted[i])++j;
            if(x){
                U left=std::min(j-i,bound/x),k=1;
                while(left){
                    U take=std::min(k,left);
                    step(x*take);
                    left-=take;
                    k*=2;
                }
            }
            i=j;
        }
        finish(n,g);
        return true;
    }
    bool as_graph(DecisionIndex& out,U fuel)const{
        if(kind_==Kind::symbolic)return false;
        // caller can borrow diagram directly
        return ready()&&out.build_lattice_ranges({runs_.p.get(),static_cast<std::size_t>(n_)},
            stride_,fuel);
    }
    bool cross_lattice(const AdaptiveSet& a,const AdaptiveSet& b,SetOp op,const Policy& p){
        if(op==SetOp::intersect){
            U g=std::gcd(a.stride_,b.stride_),q=a.stride_/g;
            if(q>M/b.stride_){
                if(a.query(0)==Answer::yes&&b.query(0)==Answer::yes){
                    if(!p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
                    runs_.reserve(1);
                    runs_[0]={0,0};
                    finish(1,1);
                }else finish(0,1);
                return true;
            }
            U lcm=q*b.stride_,i=0,j=0,n=0;
            if(a.n_+b.n_>p.fuel){st_.limit_reason=LimitReason::fuel;return false;}
            if(a.n_&&b.n_)runs_.reserve(a.n_+b.n_);
            while(i<a.n_&&j<b.n_){
                Run x=a.runs_.p[i],y=b.runs_.p[j];
                U lo=std::max(x.lo*a.stride_,y.lo*b.stride_),hi=std::min(x.hi*a.stride_,
                    y.hi*b.stride_);
                if(lo<=hi){
                    U l=lo/lcm+(lo%lcm!=0),h=hi/lcm;
                    if(l<=h)emit(runs_,n,{l,h});
                }
                if(x.hi*a.stride_<y.hi*b.stride_)++i;
                else ++j;
            }
            if(n>p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
            finish(n,lcm);
            return true;
        }
        if(op!=SetOp::minkowski)return false;
        if(!a.n_||!b.n_){
            finish(0,1);
            return true;
        }
        if(!p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
        if(!p.fuel){st_.limit_reason=LimitReason::fuel;return false;}
        if(a.n_!=1||b.n_!=1)return false;
        const AdaptiveSet *fine=&a,*coarse=&b;
        if(fine->stride_>coarse->stride_)std::swap(fine,coarse);
        if(coarse->stride_%fine->stride_)return false;
        U ratio=coarse->stride_/fine->stride_,bound=M/fine->stride_;
        Run x=fine->runs_.p[0],y=coarse->runs_.p[0];
        if(y.lo!=y.hi&&x.hi-x.lo<ratio-1)return false;
        U low=y.lo*ratio,high=y.hi*ratio;
        if(x.lo>bound-low){
            finish(0,fine->stride_);
            return true;
        }
        runs_.reserve(1);
        runs_[0]={x.lo+low,x.hi+std::min(high,bound-x.hi)};
        finish(1,fine->stride_);
        return true;
    }
    bool algebra_runs(const AdaptiveSet& a,const AdaptiveSet& b,SetOp op,const Policy& p){
        U an=a.n_,bn=b.n_,n=0;
        const Run* x=a.runs_.p.get();
        const Run* y=b.runs_.p.get();
        if(op==SetOp::minkowski){
            if(!an||!bn){
                finish(0,a.stride_);
                return true;
            }
            if(an>p.max_pairs/bn){st_.limit_reason=LimitReason::work_limit;return false;}
            if(an*bn>p.fuel){st_.limit_reason=LimitReason::fuel;return false;}
            U bound=M/a.stride_,pairs=an*bn;
            metrics_.pair_count=pairs;
            runs_.reserve(pairs);
            for(U i=0;i<an;++i)for(U j=0;j<bn;++j)if(x[i].lo<=bound-y[j].lo){
                runs_[n++]={x[i].lo+y[j].lo,x[i].hi+std::min(y[j].hi,bound-x[i].hi)};
            }
            if(n)std::sort(runs_.p.get(),runs_.p.get()+n,[](Run l,Run r){
                return l.lo<r.lo;
            });
            U m=0;
            for(U i=0;i<n;++i){
                Run r=runs_[i];
                emit(runs_,m,r);
            }
            n=m;
        }else{
            if(an+bn>p.fuel){st_.limit_reason=LimitReason::fuel;return false;}
            if(an+bn)runs_.reserve(an+bn);
            U i=0,j=0;
            if(op==SetOp::unite){
                while(i<an||j<bn){
                    bool take=i<an&&(j==bn||x[i].lo<=y[j].lo);
                    emit(runs_,n,take?x[i++]:y[j++]);
                }
            }
            else if(op==SetOp::intersect){
                while(i<an&&j<bn){
                    U lo=std::max(x[i].lo,y[j].lo),hi=std::min(x[i].hi,y[j].hi);
                    if(lo<=hi)emit(runs_,n,{lo,hi});
                    if(x[i].hi<y[j].hi)++i;
                    else ++j;
                }
            }
            else {
                for(;i<an;++i){
                    U lo=x[i].lo,hi=x[i].hi;
                    while(j<bn&&y[j].hi<lo)++j;
                    bool done=false;
                    while(j<bn&&y[j].lo<=hi){
                        if(y[j].lo>lo)emit(runs_,n,{lo,y[j].lo-1});
                        if(y[j].hi>=hi){
                            done=true;
                            break;
                        }
                        lo=std::max(lo,y[j].hi+1);
                        ++j;
                    }
                    if(!done)emit(runs_,n,{lo,hi});
                }
            }
        }
        if(n>p.max_runs){st_.limit_reason=LimitReason::work_limit;return false;}
        finish(n,a.stride_);
        return true;
    }
    public:
    explicit AdaptiveSet(U cap=64ULL<<20,SymbolicLimits limits={}):cap_(cap),limits_(limits),b_{cap,
        st_},runs_(b_),diagram_(cap,limits){
    }
    AdaptiveSet(const AdaptiveSet&)=delete;
    AdaptiveSet& operator=(const AdaptiveSet&)=delete;
    void clear(){
        runs_.clear();
        diagram_.clear();
        st_={};
        metrics_={};
        n_=0;
        stride_=1;
        peak_=0;
        kind_=Kind::unavailable;
    }
    SymbolicLimits symbolic_limits()const noexcept{return limits_;}
    LimitReason limit_reason()const noexcept{return st_.limit_reason;}
    bool ready()const{
        return kind_!=Kind::unavailable;
    }
    Kind kind()const{
        return kind_;
    }
    U stride()const{
        return stride_;
    }
    U intervals()const{
        return n_;
    }
    U live_heap()const{
        return st_.live+diagram_.live_heap();
    }
    U peak_heap()const{
        return std::max({peak_,st_.peak,live_heap()});
    }
    Metrics metrics()const{
        return metrics_;
    }
    bool build(Input a){
        return build(a,Policy{});
    }
    bool build(Input a,const Policy& p){
        clear();
        if(a.size()>limits_.max_items){st_.limit_reason=LimitReason::item_limit;return false;}
        // Bypass an expensive interval probe for known binary bridge shapes.
        if(p.symbolic_fallback&&diagram_hint(a)&&symbolic_build(a,p))return true;
        try{
            if(build_runs(a,p))return true;
        }catch(const Limit& e){
            st_.limit_reason=e.reason;
        }catch(const std::bad_alloc&){
            st_.limit_reason=LimitReason::memory;
        }
        runs_.clear();
        n_=0;
        if(p.symbolic_fallback&&symbolic_build(a,p))return true;
        invalidate();
        st_.limit_reason=failure_reason(st_.limit_reason);
        return false;
    }
    // Import explicit normalized maximal disjoint intervals. Empty is valid.
    bool from_ranges(std::span<const Run> ranges,U stride=1){
        clear();
        if(!stride){st_.limit_reason=LimitReason::unspecified;return false;}
        U bound=M/stride;
        for(U i=0;i<ranges.size();++i){
            auto r=ranges[i];
            if(r.lo>r.hi||r.hi>bound||(i&&touches(ranges[i-1],r))){
                st_.limit_reason=LimitReason::unspecified;return false;
            }
        }
        try{
            if(!ranges.empty()){
                runs_.reserve(ranges.size());
                std::copy(ranges.begin(),ranges.end(),runs_.p.get());
            }
            finish(ranges.size(),stride);
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        return false;
    }
    Answer query(U t)const{
        if(!ready())return Answer::resource;
        if(kind_==Kind::symbolic)return diagram_.query(t);
        if(!n_||t%stride_)return Answer::no;
        t/=stride_;
        const Run* a=runs_.p.get();
        auto it=std::lower_bound(a,a+n_,t,[](Run r,U k){
            return r.hi<k;
        });
        return it!=a+n_&&it->lo<=t?Answer::yes:Answer::no;
    }
    bool cardinality(U& value,bool& full){
        value=0;
        full=false;
        st_.limit_reason=LimitReason::none;
        if(!ready()){st_.limit_reason=LimitReason::unspecified;return false;}
        if(kind_==Kind::symbolic){
            bool ok=diagram_.cardinality(value,full);
            observe(diagram_.peak_heap());
            if(!ok)st_.limit_reason=failure_reason(diagram_.limit_reason());
            return ok;
        }
        for(U i=0;i<n_;++i){
            U d=runs_[i].hi-runs_[i].lo;
            if(d==M||d>=M-value){
                full=true;
                value=0;
                return true;
            }
            value+=d+1;
        }
        return true;
    }
    // Conversion is non-destructive: caller supplies a distinct destination.
    bool to_symbolic(AdaptiveSet& dst,U fuel=12000000)const{
        if(this==&dst)return false;
        dst.clear();
        if(!ready()){dst.st_.limit_reason=LimitReason::unspecified;return false;}
        bool ok=kind_==Kind::symbolic?dst.diagram_.copy_graph(diagram_,fuel):as_graph(dst.diagram_,
            fuel);
        dst.observe(dst.diagram_.peak_heap());
        if(ok){
            dst.kind_=Kind::symbolic;
            ++dst.metrics_.conversions;
        }else dst.st_.limit_reason=failure_reason(dst.diagram_.limit_reason());
        return ok;
    }
    // Bounded expansion enumerates accepted assignments, never scans holes.
    // Full-domain and empty terminals are handled without expansion.
    bool to_intervals(AdaptiveSet& dst,U max_values=65536,U fuel=12000000)const{
        if(this==&dst)return false;
        dst.clear();
        if(!ready()){dst.st_.limit_reason=LimitReason::unspecified;return false;}
        if(kind_!=Kind::symbolic)return dst.from_ranges({runs_.p.get(),static_cast<std::size_t>(n_)}
            ,stride_);
        try{
            auto& d=diagram_;
            if(d.root_<2){
                Run r{0,M};
                return dst.from_ranges({&r,d.root_?1U:0U});
            }
            // Recover complete lattice bands in O(nodes), even if the set
            // contains trillions of values. Summary holds exact minimum,
            // maximum, count and GCD of pairwise differences.
            if(d.used_<=fuel){
                Run band{};
                U stride=1;
                bool recognized=false;
                try{
                    struct Summary{
                        U count=0,lo=0,hi=0,diff=0;
                    };
                    Array<Summary> summary(dst.b_);
                    summary.reserve(d.used_);
                    auto mask=[](unsigned start,unsigned end)->U{
                        if(start==end)return 0;
                        U upper=end==64?M:(U(1)<<end)-1;
                        return upper^((U(1)<<start)-1);
                    };
                    auto extend=[&](DecisionIndex::Id id,unsigned start)->Summary{
                        if(!id)return {};
                        if(id==1){
                            if(start==64)return {1,0,0,0};
                            return {U(1)<<(64-start),0,mask(start,64),U(1)<<start};
                        }
                        Summary r=summary[id];
                        unsigned lev=d.level(id);
                        if(lev>start){
                            r.count<<=lev-start;
                            r.hi|=mask(start,lev);
                            r.diff=std::gcd(r.diff,U(1)<<start);
                        }
                        return r;
                    };
                    fuel-=d.used_;
                    for(DecisionIndex::Id id=2;id<d.used_;++id){
                        auto v=d.nodes_.p[id];
                        Summary a=extend(v.lo,v.level+1),b=extend(v.hi,v.level+1);
                        if(b.count){
                            b.lo|=U(1)<<v.level;
                            b.hi|=U(1)<<v.level;
                        }
                        if(!a.count)summary[id]=b;
                        else if(!b.count)summary[id]=a;
                        else summary[id]={a.count+b.count,std::min(a.lo,b.lo),std::max(a.hi,b.hi),
                            std::gcd(std::gcd(a.diff,b.diff),std::max(a.lo,b.lo)-std::min(a.lo,
                            b.lo))};
                    }
                    Summary r=extend(d.root_,0);
                    stride=std::gcd(r.lo,r.diff);
                    if(!stride)stride=1;
                    U width=(r.hi-r.lo)/stride;
                    if(r.count&&width!=M&&r.count==width+1){
                        band={r.lo/stride,r.hi/stride};
                        recognized=true;
                    }
                }catch(const Limit&){
                }catch(const std::bad_alloc&){
                }
                if(recognized){
                    dst.runs_.reserve(1);
                    dst.runs_[0]=band;
                    dst.finish(1,stride);
                    ++dst.metrics_.conversions;
                    return true;
                }
            }
            Array<U> vals(dst.b_);
            U limit=std::min(max_values,dst.cap_/sizeof(U));
            if(!limit){
                dst.st_.limit_reason=max_values?LimitReason::memory:LimitReason::work_limit;
                return false;
            }
            U count=0;
            auto visit=[&](auto&& self,DecisionIndex::Id id,unsigned level,U prefix)->void{
                if(!fuel)throw Limit{LimitReason::fuel};
                --fuel;
                if(!id)return;
                if(level==64){
                    if(count==limit)throw Limit{limit==max_values?LimitReason::work_limit
                        :LimitReason::memory};
                    if(count==vals.capacity){
                        Array<U> more(dst.b_);
                        more.reserve(std::min(limit,std::max<U>(1,2*vals.capacity)));
                        if(count)std::copy_n(vals.p.get(),count,more.p.get());
                        vals.swap(more);
                    }
                    vals[count++]=prefix;
                    return;
                }
                self(self,d.child(id,0,level),level+1,prefix);
                self(self,d.child(id,1,level),level+1,prefix|(U(1)<<level));
            };
            visit(visit,d.root_,0,0);
            if(count)std::sort(vals.p.get(),vals.p.get()+count);
            U g=0;
            for(U i=0;i<count;++i)g=std::gcd(g,vals[i]);
            if(!g)g=1;
            U n=0;
            if(count)dst.runs_.reserve(count);
            for(U i=0;i<count;++i)emit(dst.runs_,n,{vals[i]/g,vals[i]/g});
            dst.finish(n,g);
            ++dst.metrics_.conversions;
            return true;
        }catch(const Limit& e){
            dst.st_.limit_reason=e.reason;
        }catch(const std::bad_alloc&){
            dst.st_.limit_reason=LimitReason::memory;
        }
        dst.invalidate();
        return false;
    }
    bool compose(const AdaptiveSet& a,const AdaptiveSet& b,SetOp op){
        return compose(a,b,op,Policy{});
    }
    bool compose(const AdaptiveSet& a,const AdaptiveSet& b,SetOp op,const Policy& p){
        if(this==&a||this==&b)return false;
        clear();
        if(!a.ready()||!b.ready()||!detail::valid_set_op(op)){
            st_.limit_reason=LimitReason::unspecified;return false;
        }
        if(a.kind_!=Kind::symbolic&&b.kind_!=Kind::symbolic){
            try{
                if(a.stride_==b.stride_?algebra_runs(a,b,op,p):cross_lattice(a,b,op,p))return true;
            }catch(const Limit& e){
                st_.limit_reason=e.reason;
            }catch(const std::bad_alloc&){
                st_.limit_reason=LimitReason::memory;
            }
            runs_.clear();
            n_=0;
        }
        if(!p.symbolic_fallback){st_.limit_reason=failure_reason(st_.limit_reason);return false;}
        ++metrics_.symbolic_attempts;
        DecisionIndex x(cap_,limits_),y(cap_,limits_);
        const DecisionIndex* ax=&a.diagram_,*by=&b.diagram_;
        if(a.kind_!=Kind::symbolic){
            if(!a.as_graph(x,p.fuel)){
                observe(x.peak_heap());
                st_.limit_reason=failure_reason(x.limit_reason());
                return false;
            }
            ax=&x;
            observe(x.peak_heap());
            ++metrics_.conversions;
        }
        if(&a==&b)by=ax;
        else if(b.kind_!=Kind::symbolic){
            y.budget_.cap=cap_-x.live_heap();
            if(!b.as_graph(y,p.fuel)){
                observe(x.live_heap()+y.peak_heap());
                st_.limit_reason=failure_reason(y.limit_reason());
                return false;
            }
            by=&y;
            observe(x.live_heap()+y.peak_heap());
            ++metrics_.conversions;
        }
        U held=x.live_heap()+y.live_heap();
        diagram_.budget_.cap=cap_-held;
        bool ok=diagram_.compose(*ax,*by,op,p.fuel);
        observe(held+diagram_.peak_heap());
        diagram_.budget_.cap=cap_;
        if(ok){kind_=Kind::symbolic;st_.limit_reason=LimitReason::none;}
        else st_.limit_reason=failure_reason(diagram_.limit_reason());
        return ok;
    }
    struct ComposeJob {
        const AdaptiveSet* left;
        const AdaptiveSet* right;
        AdaptiveSet* destination;
        SetOp op;
    };
    // Distinct independent destination objects; all inputs immutable for the
    // duration. Aggregate destination payload cap includes conversion scratch.
    // Source storage, caller buffers and thread runtime overhead are external.
    static bool compose_batch(std::span<const ComposeJob> jobs,std::span<std::uint8_t> success,
        U aggregate_cap,unsigned workers=1){
        if(jobs.size()!=success.size()||jobs.size()>256)return false;
        U total=0;
        for(U i=0;i<jobs.size();++i){
            auto j=jobs[i];
            if(!j.left||!j.right||!j.destination||j.destination->cap_>aggregate_cap
                -total)return false;
            total+=j.destination->cap_;
            for(U k=0;k<jobs.size();++k)if(j.destination==jobs[k].left||j.destination==jobs[k].right
                ||(k!=i&&j.destination==jobs[k].destination))return false;
        }
        if(jobs.empty())return true;
        workers=std::min<unsigned>({8,std::max(1U,workers),static_cast<unsigned>(jobs.size())});
        std::array<std::jthread,7> threads;
        auto work=[&](unsigned i){
            for(U k=i;k<jobs.size();k+=workers){
                auto j=jobs[k];
                success[k]=j.destination->compose(*j.left,*j.right,j.op);
            }
        };
        unsigned launched=1;
        try{
            for(;launched<workers;++launched)threads[launched-1]=std::jthread(work,launched);
        }catch(const std::system_error&){
        }catch(const std::bad_alloc&){
        }
        work(0);
        for(unsigned i=launched;i<workers;++i)work(i);
        return true;
    }
    // Immutable parallel query batch, bounded to eight workers. Worker stack
    // and std::thread runtime allocations are outside tracked payload budget.
    bool query_batch(Input targets,std::span<Answer> out,unsigned workers=1)const{
        if(targets.size()!=out.size()||!ready())return false;
        workers=std::min<unsigned>(8,std::max(1U,workers));
        if(targets.size()<1024)workers=1;
        std::array<std::jthread,7> jobs;
        auto work=[&](unsigned i){
            U begin=targets.size()/workers*i+std::min<U>(i,targets.size()%workers);
            U end=begin+targets.size()/workers+(i<targets.size()%workers);
            for(U j=begin;j<end;++j)out[j]=query(targets[j]);
        };
        unsigned launched=1;
        try{
            for(;launched<workers;++launched)jobs[launched-1]=std::jthread(work,launched);
        }catch(const std::system_error&){
        }catch(const std::bad_alloc&){
        }
        work(0);
        for(unsigned i=launched;i<workers;++i)work(i);
        return true;
    }
};

}
