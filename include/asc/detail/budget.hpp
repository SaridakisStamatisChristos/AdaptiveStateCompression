#pragma once
namespace asc {
// ASC v15.0: exact, budgeted adaptive subset sum. C++20.
using U=std::uint64_t;
using Input=std::span<const U>;
using Mode=std::string_view;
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
