#pragma once
#include "engine.hpp"
#include "../r104-bank/descriptor_view.hpp"
#include "../r104-inline-cache/uniform.hpp"
#include "../r104-inline-cache/cache.hpp"
#include "cache.hpp"
#include "../r104-repair/publish_cache.hpp"
#include "../r104/lifecycle.hpp"
#if defined(_MSC_VER)
#define ASCX_R104AI_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define ASCX_R104AI_INLINE inline __attribute__((always_inline))
#else
#define ASCX_R104AI_INLINE inline
#endif
namespace ascx::r104am {
using Uniform=r104ai::Uniform;
// Separate immutable record directory from representation-specific banks.
// Result IDs stay dense; directory publication is the sole commit point.
template<bool FastSparse=false,bool FastCache=false> class Session {
    using Engine=r104layout::StrideEngine<FastSparse>;
    using View=r104ac::DescriptorViewPlan;
    using P=r8::Portfolio;
    enum class Kind:uint32_t { numeric, boolean, sum, uniform };
    struct Record {
        U low; uint32_t slot_kind,right_op_full;
        Record(Count c,uint32_t slot,Kind kind,uint32_t right=0,Op op=Op::unite) noexcept:
            low(c.low),slot_kind(slot|(uint32_t(kind)<<30)),right_op_full(right|(uint32_t(op)<<28)|(uint32_t(c.full)<<31)) {}
        Count cardinality()const noexcept{return {low,bool(right_op_full>>31)};}
        uint32_t slot()const noexcept{return slot_kind&0x3fffffffU;}
        Kind kind()const noexcept{return Kind(slot_kind>>30);}
        uint32_t right()const noexcept{return right_op_full&0x0fffffffU;}
        Op op()const noexcept{return Op((right_op_full>>28)&3);}
    };
    static_assert(sizeof(Record)==16 && std::is_trivially_copyable_v<Record>);
    static inline std::atomic<U> sequence{1};
    U owner_;uint32_t limit_,live_=0;size_t expected_;bool numeric_only_=false;
    std::vector<std::vector<U>> recipes_;
    std::vector<Record> records_;
    std::vector<Engine> numeric_;
    std::vector<View::SumBox> sums_;
    mutable std::optional<View> view_;
    std::optional<Uniform> uniform_;
    static_assert(sizeof(r104aicache::PublishCache<true>)==sizeof(r104w::PublishCache<true>));
    std::conditional_t<FastCache,r104layoutcache::PublishCache<true>,r104aicache::PublishCache<true>> cache_;
    static U issue(){U n=sequence.load(std::memory_order_relaxed);for(;;){if(n==MAX)throw AlgebraResource{};if(sequence.compare_exchange_weak(n,n+1,std::memory_order_relaxed))return n;}}
    static bool plan(const std::vector<std::vector<U>>& w){size_t n=0,large=0;for(auto& v:w){if(v.size()>64-n)return false;n+=v.size();large=std::max(large,v.size());}return large>18;}
    // Reserve the directory before constructing a new bank record. Record is
    // trivially copyable, so its insertion cannot throw with capacity reserved.
#if defined(_MSC_VER)
    __declspec(noinline)
#else
    __attribute__((noinline))
#endif
    void grow_records(){records_.reserve(std::min<size_t>(limit_,std::max<size_t>(1,2*records_.size())));}
    ASCX_R104AI_INLINE void reserve_record(){if(live_>=limit_)throw AlgebraResource{};if(records_.size()==records_.capacity())grow_records();}
    template<class T> void add_to(std::vector<T>& bank,T&& value,Kind kind){
        static_assert(std::is_nothrow_move_constructible_v<T>);
        reserve_record();auto c=value.count();uint32_t slot=uint32_t(bank.size());bank.emplace_back(std::move(value));records_.push_back({c,slot,kind});live_=uint32_t(records_.size());
    }
    void add(Engine&& x){add_to(numeric_,std::move(x),Kind::numeric);}
    void add_uniform(size_t a,size_t b,Op op){reserve_record();records_.push_back({uniform_->count(a,b,op),uint32_t(a),Kind::uniform,uint32_t(b),op});live_=uint32_t(records_.size());}
    void ensure_view() const {if(!view_)view_.emplace(recipes_);if(!view_->symbolic())throw std::logic_error("uniform certificate conversion");}
    void add_boolean(size_t a,size_t b,Op op){reserve_record();auto c=view_->descriptor(a,b,op).count();records_.push_back({c,uint32_t(a),Kind::boolean,uint32_t(b),op});live_=uint32_t(records_.size());}
    void add(View::Boolean x){add_boolean(x.a,x.b,x.op);}
    void add(View::SumBox&& x){add_to(sums_,std::move(x),Kind::sum);}
    void add(View::Result v){if(auto p=std::get_if<P>(&v.value))add(Engine::from_portfolio(std::move(*p)));else if(auto b=std::get_if<View::Boolean>(&v.value))add(std::move(*b));else add(std::move(std::get<View::SumBox>(v.value)));}
    Engine convert(const Record& r)const{if(r.kind()==Kind::numeric)return Engine::from_portfolio(numeric_[r.slot()].numeric());if(r.kind()==Kind::uniform){ensure_view();if(r.op()!=Op::minkowski){auto product=view_->descriptor(r.slot(),r.right(),r.op()).materialize();od8::Arena ar;auto root=product.graph(ar);return Engine::from_portfolio(P::restore(ar.snapshot(root)));}auto v=view_->compose(r.slot(),r.right(),r.op());if(auto p=std::get_if<P>(&v.value))return Engine::from_portfolio(std::move(*p));auto product=v.materialize();if(!product)throw std::logic_error("uniform sum conversion");od8::Arena ar;auto root=product->graph(ar);return Engine::from_portfolio(P::restore(ar.snapshot(root)));}auto product=r.kind()==Kind::boolean?view_->descriptor(r.slot(),r.right(),r.op()).materialize():sums_[r.slot()].materialize();od8::Arena ar;auto root=product.graph(ar);return Engine::from_portfolio(P::restore(ar.snapshot(root)));}
public:
    struct Handle{U owner;size_t id;};
    explicit Session(std::vector<std::vector<U>> w,size_t limit=1024,size_t expected=256):owner_(issue()),limit_(uint32_t(limit)),expected_(expected),recipes_(std::move(w)),cache_(recipes_.size(),limit){
        if(recipes_.size()>limit||limit>=(size_t(1)<<30))throw AlgebraResource{};size_t init=std::min<size_t>(limit,std::max<size_t>(8,recipes_.size()));records_.reserve(init);
        if(plan(recipes_)){uniform_=Uniform::certify(recipes_);if(!uniform_){view_.emplace(recipes_);if(!view_->symbolic())view_.reset();}}
        if(uniform_){for(size_t i=0;i<recipes_.size();++i)add_uniform(i,i,Op::intersect);}
        else if(view_){for(size_t i=0;i<recipes_.size();++i)add_boolean(i,i,Op::intersect);}
        else{numeric_only_=true;numeric_.reserve(init);for(auto& v:recipes_)add(Engine::build(v,r103d::Sparse::Mode::automatic,expected_));}
    }
    Session(const Session&)=delete;Session& operator=(const Session&)=delete;
    ASCX_R104AI_INLINE Handle operand(size_t i)const{if(i>=recipes_.size())throw std::out_of_range("operand");return {owner_,i};}
    ASCX_R104AI_INLINE const Record& get(Handle h)const{if(h.owner!=owner_||h.id>=live_)throw std::invalid_argument("foreign or invalid handle");return records_[h.id];}
    ASCX_R104AI_INLINE Handle compose(Handle a,Handle b,Op op){if constexpr(FastCache){if(((a.owner^owner_)|(b.owner^owner_)) || ((a.id>=live_) | (b.id>=live_) | (unsigned(op)>3)))throw std::invalid_argument("invalid operation or handle");}else if(a.owner!=owner_||b.owner!=owner_||a.id>=live_||b.id>=live_||unsigned(op)>3)throw std::invalid_argument("invalid operation or handle");if(a.id==b.id&&(op==Op::unite||op==Op::intersect))return a;if(auto p=cache_.probe_valid(a.id,b.id,op))return {owner_,p-1};return miss(a,b,op);}
private:
#if defined(_MSC_VER)
    __declspec(noinline)
#else
    __attribute__((noinline))
#endif
    Handle miss(Handle a,Handle b,Op op){
        if(live_>=limit_)throw AlgebraResource{};
        if(a.id<recipes_.size()&&b.id<recipes_.size()&&uniform_&&uniform_->supports(a.id,b.id,op)){
            size_t id=live_;add_uniform(a.id,b.id,op);
            cache_.publish_valid(a.id,b.id,op,id);return {owner_,id};
        }
        if(op!=Op::minkowski&&(numeric_only_||(records_[a.id].kind()==Kind::numeric&&records_[b.id].kind()==Kind::numeric)))
            return numeric_miss(a,b,op);
        return heavy_miss(a,b,op);
    }
#if defined(_MSC_VER)
    __declspec(noinline)
#else
    __attribute__((noinline))
#endif
    Handle numeric_miss(Handle a,Handle b,Op op){
        const size_t id=live_;const auto l=numeric_only_?a.id:records_[a.id].slot(),r=numeric_only_?b.id:records_[b.id].slot();
        add(Engine::compose(numeric_[l],numeric_[r],op));
        cache_.publish_valid(a.id,b.id,op,id);return {owner_,id};
    }
#if defined(_MSC_VER)
    __declspec(noinline)
#else
    __attribute__((noinline))
#endif
    Handle heavy_miss(Handle a,Handle b,Op op){
        size_t id=live_;
        bool original=a.id<recipes_.size()&&b.id<recipes_.size();
        if(original&&uniform_){ensure_view();add(view_->compose(a.id,b.id,op));}
        else if(original&&view_){if(op!=Op::minkowski)add_boolean(a.id,b.id,op);else add(view_->compose(a.id,b.id,op));}
        else {
            bool built=false;
            if(original&&op==Op::minkowski&&recipes_[a.id].size()<=4096&&recipes_[b.id].size()<=4096-recipes_[a.id].size()){
                auto& x=recipes_[a.id];auto& y=recipes_[b.id];try{if(x.size()+y.size()<=64){std::array<U,64>w;std::copy(x.begin(),x.end(),w.begin());std::copy(y.begin(),y.end(),w.begin()+x.size());add(Engine::build(std::span<const U>(w.data(),x.size()+y.size()),r103d::Sparse::Mode::automatic,expected_));}else{auto w=x;w.insert(w.end(),y.begin(),y.end());add(Engine::build(w,r103d::Sparse::Mode::automatic,expected_));}built=true;}catch(const od8::Resource&){}catch(const AlgebraResource&){} }
            if(!built){const auto l=records_[a.id],r=records_[b.id];if(l.kind()==Kind::numeric&&r.kind()==Kind::numeric)add(Engine::compose(numeric_[l.slot()],numeric_[r.slot()],op));else {auto x=convert(l),y=convert(r);add(Engine::compose(x,y,op));}}
        }
        cache_.publish_valid(a.id,b.id,op,id);return {owner_,id};
    }
public:
    ASCX_R104AI_INLINE Count count(Handle h)const{return get(h).cardinality();}
    ASCX_R104AI_INLINE bool query(Handle h,U x)const{if(numeric_only_){if(h.owner!=owner_||h.id>=live_)throw std::invalid_argument("foreign or invalid handle");return numeric_[h.id].query(x);}const auto& r=get(h);switch(r.kind()){case Kind::numeric:return numeric_[r.slot()].query(x);case Kind::boolean:return view_->descriptor(r.slot(),r.right(),r.op()).query(x);case Kind::sum:return sums_[r.slot()].query(x);case Kind::uniform:return uniform_->query(r.slot(),r.right(),r.op(),x);}throw std::logic_error("result tag");}
    std::vector<U> values(Handle h,size_t cap=262144)const{const auto& r=get(h);if(r.cardinality().full||r.cardinality().low>cap||r.cardinality().low>std::vector<U>{}.max_size())throw AlgebraResource{};switch(r.kind()){case Kind::numeric:return numeric_[r.slot()].values(cap);case Kind::boolean:return view_->descriptor(r.slot(),r.right(),r.op()).materialize().values(cap);case Kind::sum:return sums_[r.slot()].materialize().values(cap);case Kind::uniform:return uniform_->values(r.slot(),r.right(),r.op(),cap);}throw std::logic_error("result tag");}
    r104::WitnessPlan witness_plan(Handle h)const{(void)get(h);if(h.id>=recipes_.size())throw std::invalid_argument("derived handle has no recipe provenance");return r104::WitnessPlan(recipes_[h.id]);}
    r104::SplitPlan split_plan(Handle a,Handle b)const{(void)get(a);(void)get(b);if(a.id>=recipes_.size()||b.id>=recipes_.size())throw std::invalid_argument("derived handle has no recipe provenance");return r104::SplitPlan(recipes_[a.id],recipes_[b.id]);}
    Session appended(Handle h,U w)const{(void)get(h);if(h.id>=recipes_.size())throw std::invalid_argument("derived handle has no recipe provenance");auto v=recipes_[h.id];if(v.size()>=4096)throw AlgebraResource{};v.push_back(w);return Session({std::move(v)},limit_,expected_);}
    void clear_cache(){cache_.clear();}
};
}

#undef ASCX_R104AI_INLINE
