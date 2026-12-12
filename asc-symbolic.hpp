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

}
