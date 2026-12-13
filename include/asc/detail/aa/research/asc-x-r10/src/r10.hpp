#pragma once
#include "view.hpp"
#include <atomic>
namespace ascx::r10 {
using P=r8::Portfolio;
// Exact sorted subset sums with two reusable buffers. The shifted prefix is
// clipped before addition; the disjoint case never needs per-value comparisons.
inline std::vector<U> sparse_build(std::span<const U> weights,size_t cap=262144){
    if(!cap)throw AlgebraResource{};
    auto w=r8::bundled_weights(weights);U total=0;bool overflow=false;
    for(U x:w){if(x>MAX-total){overflow=true;break;}total+=x;}
    std::sort(w.begin(),w.end());if(overflow)std::reverse(w.begin(),w.end());
    std::vector<U> a{0},b;
    for(U x:w){size_t n=a.size(),end=static_cast<size_t>(std::upper_bound(a.begin(),a.end(),MAX-x)-a.begin());if(!end)continue;
        if(x>a.back()){if(end>cap-n)throw AlgebraResource{};a.resize(n+end);for(size_t i=0;i<end;++i)a[n+i]=a[i]+x;continue;}
        b.clear();b.reserve(n+std::min(end,cap-n));size_t i=0,j=0;
        auto put=[&](U v){if(b.size()==cap)throw AlgebraResource{};b.push_back(v);};
        while(i<n&&j<end){U l=a[i],r=a[j]+x;if(l<=r){put(l);++i;if(l==r)++j;}else{put(r);++j;}}
        if(n-i>cap-b.size()||end-j>cap-b.size()-(n-i))throw AlgebraResource{};
        b.insert(b.end(),a.begin()+i,a.end());for(;j<end;++j)b.push_back(a[j]+x);a.swap(b);
    }return a;
}
class Sparse {
    rs::Index index_;std::vector<uint32_t> hash_;
    static U hash(U x){return od8::mix(x);}
public:
    explicit Sparse(std::vector<U> v,bool hashing=false):index_(std::move(v)){
        auto& a=index_.values();if(hashing&&a.size()>=64&&a.size()<=262144){hash_.resize(std::bit_ceil(a.size()*2));size_t mask=hash_.size()-1;for(size_t i=0;i<a.size();++i){size_t j=hash(a[i])&mask;while(hash_[j])j=(j+1)&mask;hash_[j]=static_cast<uint32_t>(i+1);}}
    }
    bool query(U x)const{if(hash_.empty())return index_.query(x);auto& a=index_.values();if(x<a.front()||x>a.back())return false;size_t mask=hash_.size()-1,j=hash(x)&mask;while(auto i=hash_[j]){if(a[i-1]==x)return true;j=(j+1)&mask;}return false;}
    Count count()const{return {static_cast<U>(index_.values().size()),false};}
    const std::vector<U>& values()const{return index_.values();}
};
class Engine {
    std::variant<P,Sparse> rep_;
    explicit Engine(P p):rep_(std::move(p)){} explicit Engine(Sparse p):rep_(std::move(p)){}
public:
    static Engine build(std::span<const U> w,bool hash=false){
        U g=0,total=0;bool overflow=false;size_t n=0;
        for(U x:w)if(x){++n;g=std::gcd(g,x);if(!overflow){if(x>MAX-total)overflow=true;else total+=x;}}
        // No speculative sparse build on unbounded cardinality. Dense and AP
        // remain R8 representations, not duplicated implementations.
        if(n<=18&&(overflow||(g&&total/g>=1048576)))return Engine(Sparse(sparse_build(w),hash));
        return Engine(P::build(w));
    }
    bool query(U x)const{return std::visit([&](auto const& r){return r.query(x);},rep_);}
    Count count()const{return std::visit([](auto const& r){return r.count();},rep_);}
    std::vector<U> values(size_t cap=262144)const{auto c=count();if(c.full||c.low>cap)throw AlgebraResource{};if(auto s=std::get_if<Sparse>(&rep_))return s->values();return std::get<P>(rep_).values(cap);}
    const char* kind()const{return std::holds_alternative<Sparse>(rep_)?"fast_sparse":std::get<P>(rep_).kind();}
    static Engine from_portfolio(P p){return Engine(std::move(p));}
    static Engine compose(const Engine& a,const Engine& b,Op op){
        auto x=std::get_if<Sparse>(&a.rep_),y=std::get_if<Sparse>(&b.rep_);
        if(x&&y){try{return Engine(Sparse(op==Op::minkowski?sumset_dispatch(x->values(),y->values()):algebra(x->values(),y->values(),op)));}catch(const AlgebraResource&){} }
        if(auto l=std::get_if<P>(&a.rep_))if(auto r=std::get_if<P>(&b.rep_))return Engine(P::compose(*l,*r,op));
        auto convert=[](const Engine& p){if(auto z=std::get_if<P>(&p.rep_))return *z;return P::from_values(std::get<Sparse>(p.rep_).values());};
        return Engine(P::compose(convert(a),convert(b),op));
    }
};
// Bounded direct-mapped cache. Collisions evict only the cache entry, not the
// result. All policy adapters use this same cache; no special-case pair IDs.
template<class T> class DirectCache {
    struct Slot{size_t a=0,b=0;unsigned op=0;std::optional<T> value;};std::vector<Slot> slots_;
    size_t index(size_t a,size_t b,unsigned op)const{return od8::mix(U(a)^od8::mix(U(b)+0x9e3779b97f4a7c15ULL)^op)&(slots_.size()-1);}
public:
    explicit DirectCache(size_t n=256):slots_(n){if(!n||!std::has_single_bit(n)||n>65536)throw std::invalid_argument("cache size");}
    template<class F>T get(size_t a,size_t b,Op op,F f){unsigned o=unsigned(op);if(o>3)throw std::invalid_argument("op");if(op!=Op::difference&&b<a)std::swap(a,b);auto& s=slots_[index(a,b,o)];if(s.value&&s.a==a&&s.b==b&&s.op==o)return *s.value;T v=f();s={a,b,o,v};return v;}
    void clear(){for(auto& s:slots_)s.value.reset();}
};
// Session-bound non-owning tokens. No raw pointer dereferencing; owner identity
// is checked before use. Tokens are invalid after session destruction.
class Session {
    using View=r9::ViewPlan;using Result=std::variant<Engine,View::Result>;
    static inline std::atomic<U> sequence{1};U owner_;size_t limit_;std::vector<Result> results_;std::optional<View> view_;size_t operands_;DirectCache<size_t> cache_;
    static U issue(){U n=sequence.load(std::memory_order_relaxed);for(;;){if(n==MAX)throw AlgebraResource{};if(sequence.compare_exchange_weak(n,n+1,std::memory_order_relaxed))return n;}}
    static bool large(const std::vector<std::vector<U>>& w){size_t n=0;for(auto& v:w){if(v.size()>18||n>64-v.size())return true;n+=v.size();}return false;}
public:
    struct Handle{U owner;size_t id;};
    explicit Session(std::vector<std::vector<U>> w,size_t limit=1024,size_t slots=256):owner_(issue()),limit_(limit),operands_(w.size()),cache_(slots){if(w.size()>limit)throw AlgebraResource{};results_.reserve(std::min<size_t>(limit,64));if(large(w)){view_.emplace(w);if(!view_->symbolic())view_.reset();}for(auto& v:w)results_.emplace_back(Engine::build(v));}
    Session(const Session&)=delete;Session& operator=(const Session&)=delete;
    Handle operand(size_t i)const{if(i>=operands_)throw std::out_of_range("operand");return {owner_,i};}
    const Result& get(Handle h)const{if(h.owner!=owner_||h.id>=results_.size())throw std::invalid_argument("foreign or invalid handle");return results_[h.id];}
    Handle compose(Handle a,Handle b,Op op){(void)get(a);(void)get(b);auto i=cache_.get(a.id,b.id,op,[&]{if(results_.size()>=limit_)throw AlgebraResource{};auto make=[&]()->Result{if(view_&&a.id<operands_&&b.id<operands_)return view_->compose(a.id,b.id,op);if(auto l=std::get_if<Engine>(&get(a)))if(auto r=std::get_if<Engine>(&get(b)))return Engine::compose(*l,*r,op);auto convert=[&](Handle h){const auto& z=get(h);if(auto p=std::get_if<Engine>(&z))return *p;const auto& v=std::get<View::Result>(z);if(auto p=std::get_if<P>(&v.value))return Engine::from_portfolio(*p);auto product=v.materialize();if(!product)throw std::logic_error("view conversion");od8::Arena arena;auto root=product->graph(arena);return Engine::from_portfolio(P::restore(arena.snapshot(root)));};return Engine::compose(convert(a),convert(b),op);};Result r=make();size_t k=results_.size();results_.push_back(std::move(r));return k;});return {owner_,i};}
    bool query(Handle h,U x)const{return std::visit([&](auto const& r){return r.query(x);},get(h));}
    Count count(Handle h)const{return std::visit([](auto const& r){return r.count();},get(h));}
    void clear_cache(){cache_.clear();}
};
}
