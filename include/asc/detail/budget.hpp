#pragma once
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
}
