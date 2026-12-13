#pragma once
#include "fast.hpp"
#include <cstring>
#include <iterator>
namespace ascx::r102 {
using P=r8::Portfolio;
// In-place backward merge. Before a write k >= i+j, so while both
// prefixes are live the destination cannot destroy any unread source.
// Equal heads consume both inputs; any unused prefix is compacted once.
inline std::vector<U> build_sparse(std::span<const U> input){
    std::array<U,18> storage{};size_t n=0;for(U x:input)if(x){if(n==storage.size())throw AlgebraResource{};storage[n++]=x;}
    std::sort(storage.begin(),storage.begin()+n);size_t bundled=0;
    for(size_t i=0;i<n;){size_t j=i+1;while(j<n&&storage[j]==storage[i])++j;U value=storage[i],left=std::min<U>(j-i,MAX/value),k=1;while(left){U take=std::min(k,left);storage[bundled++]=take*value;left-=take;if(left)k=std::min(k*2,left);}i=j;}
    auto w=std::span<U>(storage).first(bundled);if(!std::is_sorted(w.begin(),w.end()))std::sort(w.begin(),w.end());U total=0;bool overflow=false;for(U x:w){if(x>MAX-total){overflow=true;break;}total+=x;}if(overflow)std::reverse(w.begin(),w.end());
    size_t cap=size_t(1)<<bundled;std::vector<U> v{0};if(bundled>5)v.reserve(overflow?std::min<size_t>(cap,64):cap);
    for(U x:w){size_t m=v.size(),end=static_cast<size_t>(std::upper_bound(v.begin(),v.end(),MAX-x)-v.begin());if(end>cap-m)throw AlgebraResource{};if(!end)continue;
        bool disjoint=x>v.back();size_t len=m+end;v.resize(len);
        if(disjoint){for(size_t j=0;j<end;++j)v[m+j]=v[j]+x;continue;}
        size_t i=m,j=end,k=len;while(i&&j){U l=v[i-1],r=v[j-1]+x;if(l>=r){v[--k]=l;--i;if(l==r)--j;}else{v[--k]=r;--j;}}
        while(j){U r=v[--j]+x;v[--k]=r;}
        if(i){k-=i;if(k)std::memmove(v.data()+k,v.data(),i*sizeof(U));}
        if(k){std::memmove(v.data(),v.data()+k,(len-k)*sizeof(U));v.resize(len-k);}
    }return v;
}
class Sparse {
    std::vector<U> values_,hash_;std::vector<uint32_t> dir_;unsigned shift_=0;
    unsigned width_bits()const{return std::bit_width(values_.back()-values_.front());}
    unsigned bucket_bits()const{return std::min({16u,width_bits(),unsigned(std::bit_width(values_.size())-2)});}
    bool skewed(size_t expected)const{size_t n=values_.size();if(n<16)return false;if(n<64)return expected>=4*n;if(expected<n/4)return false;unsigned shift=width_bits()-bucket_bits();U last=0,sq=0,run=0;for(U x:values_){U b=(x-values_.front())>>shift;if(run&&b!=last){sq+=run*run;run=0;}++run;last=b;}sq+=run*run;return sq>=8*n||(expected>=4*n&&sq>=4*n);}
    void radix(){if(values_.size()<16)return;unsigned width=width_bits(),k=bucket_bits();shift_=width-k;size_t n=size_t(1)<<k;dir_.resize(n+1);size_t pos=0;for(size_t i=0;i<n;++i){dir_[i]=uint32_t(pos);while(pos<values_.size()&&((values_[pos]-values_.front())>>shift_)==i)++pos;}dir_[n]=uint32_t(pos);}
public:
    enum class Mode{radix,hash,automatic};
    // Internal sorted-unique input contract; Engine constructs these values.
    explicit Sparse(std::vector<U> v,Mode mode=Mode::automatic,size_t expected=8192):values_(std::move(v)){
        if(values_.size()>262144)throw AlgebraResource{};
        bool use=values_.size()>=16&&(mode==Mode::hash||(mode==Mode::automatic&&skewed(expected)));
        if(use){hash_.resize(std::bit_ceil(values_.size()*2));size_t mask=hash_.size()-1;for(U x:values_){if(!x)continue;size_t j=od8::mix(x)&mask;unsigned probes=0;while(hash_[j]&&probes<64){j=(j+1)&mask;++probes;}if(probes==64){hash_.clear();break;}hash_[j]=x;}if(!hash_.empty())return;}
        radix();
    }
    bool query(U x)const{if(values_.empty()||x<values_.front()||x>values_.back())return false;if(!hash_.empty()){if(!x)return values_.front()==0;size_t mask=hash_.size()-1,j=od8::mix(x)&mask;while(U y=hash_[j]){if(y==x)return true;j=(j+1)&mask;}return false;}if(dir_.empty())return std::binary_search(values_.begin(),values_.end(),x);size_t b=(x-values_.front())>>shift_;auto l=dir_[b],h=dir_[b+1];if(h-l<=8){bool found=false;for(auto i=l;i<h;++i)found|=values_[i]==x;return found;}return std::binary_search(values_.begin()+l,values_.begin()+h,x);}
    Count count()const{return {static_cast<U>(values_.size()),false};}const std::vector<U>& values()const{return values_;}bool hashed()const{return !hash_.empty();}
};
inline std::vector<U> boolean_sorted(const std::vector<U>& a,const std::vector<U>& b,Op op){
    size_t bound=op==Op::unite?a.size()+b.size():op==Op::intersect?std::min(a.size(),b.size()):a.size();if(bound>262144)return algebra(a,b,op);
    std::vector<U> z;z.reserve(bound);auto out=std::back_inserter(z);if(op==Op::unite)std::set_union(a.begin(),a.end(),b.begin(),b.end(),out);else if(op==Op::intersect)std::set_intersection(a.begin(),a.end(),b.begin(),b.end(),out);else if(op==Op::difference)std::set_difference(a.begin(),a.end(),b.begin(),b.end(),out);else throw std::invalid_argument("Boolean op");return z;
}
class Engine {
    using Rep=std::variant<r8::AP,r8::Dense,Sparse,P>;Rep rep_;
    explicit Engine(Rep r):rep_(std::move(r)){}
public:
    static Engine build(std::span<const U> w,Sparse::Mode mode=Sparse::Mode::automatic,size_t expected=8192){
        if(w.size()>4096)throw AlgebraResource{};U g=0,total=0;bool overflow=false;size_t n=0;for(U x:w)if(x){++n;if(g!=1)g=std::gcd(g,x);if(!overflow){if(x>MAX-total)overflow=true;else total+=x;}}
        if(!n)return Engine(r8::AP{});U span=overflow?MAX:total/g;bool dense=span<1048576&&(n>18||span/64+1<=(U(1)<<n)/2);if(dense){if(auto a=r8::complete(w))return Engine(*a);return Engine(r8::Dense::build(w,g,span));}
        if(n<=18)return Engine(Sparse(build_sparse(w),mode,expected));return Engine(P::build(w));
    }
    bool query(U x)const{return std::visit([&](auto const& r){return r.query(x);},rep_);}Count count()const{return std::visit([](auto const& r){return r.count();},rep_);}
    const char* kind()const{if(auto s=std::get_if<Sparse>(&rep_))return s->hashed()?"direct_hash":"fast_radix";if(std::holds_alternative<r8::Dense>(rep_))return "dense";if(std::holds_alternative<r8::AP>(rep_))return "ap";return std::get<P>(rep_).kind();}
    static Engine from_portfolio(P p){return Engine(std::move(p));}
    P numeric()const{if(auto p=std::get_if<P>(&rep_))return *p;if(auto s=std::get_if<Sparse>(&rep_))return P::from_values(s->values());if(auto a=std::get_if<r8::AP>(&rep_)){std::vector<uint8_t> v{'A','S','C','X','A','P','0','1'};for(U x:{a->step,a->first,a->last})for(unsigned i=0;i<8;++i)v.push_back(static_cast<uint8_t>(x>>(8*i)));return P::restore(v);}const auto& d=std::get<r8::Dense>(rep_);std::vector<U> v;for(size_t i=0;i<d.bits.size();++i){U z=d.bits[i];while(z){unsigned b=std::countr_zero(z);z&=z-1;v.push_back((U(i)*64+b)*d.step);}}return P::from_values(std::move(v));}
    static Engine compose(const Engine& a,const Engine& b,Op op){
        if(unsigned(op)>3)throw std::invalid_argument("op");
        if(auto l=std::get_if<r8::Dense>(&a.rep_))if(auto r=std::get_if<r8::Dense>(&b.rep_))if(l->step==r->step&&op!=Op::minkowski){size_t n=op==Op::unite?std::max(l->bits.size(),r->bits.size()):op==Op::intersect?std::min(l->bits.size(),r->bits.size()):l->bits.size();r8::Dense z{l->step,std::vector<U>(n),0};for(size_t i=0;i<n;++i){U x=i<l->bits.size()?l->bits[i]:0,y=i<r->bits.size()?r->bits[i]:0;z.bits[i]=op==Op::unite?x|y:op==Op::intersect?x&y:x&~y;z.count_+=std::popcount(z.bits[i]);}return Engine(std::move(z));}
        if(auto l=std::get_if<Sparse>(&a.rep_))if(auto r=std::get_if<Sparse>(&b.rep_))try{return Engine(Sparse(op==Op::minkowski?sumset_dispatch(l->values(),r->values()):boolean_sorted(l->values(),r->values(),op),Sparse::Mode::automatic,256));}catch(const AlgebraResource&){}
        if(auto l=std::get_if<P>(&a.rep_))if(auto r=std::get_if<P>(&b.rep_))return Engine(P::compose(*l,*r,op));return Engine(P::compose(a.numeric(),b.numeric(),op));
    }
};
using PackedCache=r101::PackedCache;
class Session {
    using View=r9::ViewPlan;using Result=std::variant<Engine,View::Result>;static inline std::atomic<U> sequence{1};U owner_;size_t limit_,expected_;std::vector<std::vector<U>> recipes_;std::vector<Result> results_;std::optional<View> view_;PackedCache cache_;
    static U issue(){U n=sequence.load(std::memory_order_relaxed);for(;;){if(n==MAX)throw AlgebraResource{};if(sequence.compare_exchange_weak(n,n+1,std::memory_order_relaxed))return n;}}
    static bool plan(const std::vector<std::vector<U>>& w){size_t n=0,large=0;for(auto& v:w){if(v.size()>64-n)return false;n+=v.size();large=std::max(large,v.size());}return large>18;}
public:
    struct Handle{U owner;size_t id;};
    explicit Session(std::vector<std::vector<U>> w,size_t limit=1024,size_t expected=256):owner_(issue()),limit_(limit),expected_(expected),recipes_(std::move(w)){if(recipes_.size()>limit||limit>=(size_t(1)<<30))throw AlgebraResource{};results_.reserve(std::min<size_t>(limit,64));if(plan(recipes_)){view_.emplace(recipes_);if(!view_->symbolic())view_.reset();}for(size_t i=0;i<recipes_.size();++i){if(view_)results_.emplace_back(view_->compose(i,i,Op::intersect));else results_.emplace_back(Engine::build(recipes_[i],Sparse::Mode::automatic,expected_));}}
    Session(const Session&)=delete;Session& operator=(const Session&)=delete;
    Handle operand(size_t i)const{if(i>=recipes_.size())throw std::out_of_range("operand");return {owner_,i};}
    const Result& get(Handle h)const{if(h.owner!=owner_||h.id>=results_.size())throw std::invalid_argument("foreign or invalid handle");return results_[h.id];}
    Handle compose(Handle a,Handle b,Op op){(void)get(a);(void)get(b);if(unsigned(op)>3)throw std::invalid_argument("op");if(a.id==b.id&&(op==Op::unite||op==Op::intersect))return a;auto i=cache_.get(a.id,b.id,op,[&]{if(results_.size()>=limit_)throw AlgebraResource{};
        auto make=[&]()->Result{bool recipes=a.id<recipes_.size()&&b.id<recipes_.size();if(recipes&&view_)return view_->compose(a.id,b.id,op);
            // Every pair of subset sums corresponds to a subset of the concatenated
            // recipe and conversely. Nonnegative weights make overflow clipping exact.
            if(recipes&&op==Op::minkowski&&recipes_[a.id].size()<=4096&&recipes_[b.id].size()<=4096-recipes_[a.id].size()){auto w=recipes_[a.id];w.insert(w.end(),recipes_[b.id].begin(),recipes_[b.id].end());try{return Engine::build(w,Sparse::Mode::automatic,expected_);}catch(const od8::Resource&){}catch(const AlgebraResource&){} }
            if(auto l=std::get_if<Engine>(&get(a)))if(auto r=std::get_if<Engine>(&get(b)))return Engine::compose(*l,*r,op);
            auto convert=[&](Handle h){const auto& z=get(h);if(auto p=std::get_if<Engine>(&z))return p->numeric();const auto& v=std::get<View::Result>(z);if(auto p=std::get_if<P>(&v.value))return *p;auto product=v.materialize();if(!product)throw std::logic_error("view conversion");od8::Arena ar;auto root=product->graph(ar);return P::restore(ar.snapshot(root));};return Engine::from_portfolio(P::compose(convert(a),convert(b),op));};auto r=make();size_t k=results_.size();results_.push_back(std::move(r));return k;});return {owner_,i};}
    bool query(Handle h,U x)const{return std::visit([&](auto const& r){return r.query(x);},get(h));}Count count(Handle h)const{return std::visit([](auto const& r){return r.count();},get(h));}void clear_cache(){cache_.clear();}
};
}
