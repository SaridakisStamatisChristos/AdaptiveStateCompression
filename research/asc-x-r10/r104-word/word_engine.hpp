#pragma once
#include "../r103/lattice.hpp"
#include "word_grid.hpp"
namespace ascx::r104x {
using r103d::Sparse;using r103d::P;using r103d::build_sparse;using r103d::boolean_sorted;
struct TinySet {
    std::array<U,8> data{};size_t n=0;
    bool query(U x)const noexcept {for(size_t i=0;i<n;++i)if(data[i]==x)return true;return false;}
    Count count()const noexcept{return {U(n),false};}
};
struct TinyBitmap {
    U step=1, count_=0;size_t words=1;std::array<U,16> bits{};
    bool query(U x)const noexcept {if(step!=1){if(x%step)return false;x/=step;}return x/64<words&&((bits[x/64]>>(x%64))&1);}
    Count count()const noexcept{return {count_,false};}
    static TinyBitmap build(std::span<const U> w,U g,U span){TinyBitmap d;d.step=g;d.words=size_t(span/64+1);d.bits[0]=1;U high=0;for(U x:w){x/=g;if(!x)continue;U q=x/64,r=x%64;high+=x;for(U i=high/64+1;i-->q;){U add=d.bits[i-q]<<r;if(r&&i>q)add|=d.bits[i-q-1]>>(64-r);d.bits[i]|=add;}}for(size_t i=0;i<d.words;++i)d.count_+=std::popcount(d.bits[i]);return d;}
};
class WordEngine {
    using Rep=std::variant<r8::AP,r8::Dense,Sparse,P,TinySet,TinyBitmap>;Rep rep_;
    explicit WordEngine(Rep r):rep_(std::move(r)){}
    static WordEngine from_sorted(std::vector<U> v,Sparse::Mode mode=Sparse::Mode::automatic,size_t expected=256){if(v.size()<=8){TinySet z;z.n=v.size();std::copy(v.begin(),v.end(),z.data.begin());return WordEngine(z);}return WordEngine(Sparse(std::move(v),mode,expected));}
    static std::optional<TinySet> bounded_boolean(std::span<const U> a,std::span<const U> b,Op op){TinySet z;size_t i=0,j=0;auto put=[&](U x){if(z.n==8)return false;z.data[z.n++]=x;return true;};while(i<a.size()||j<b.size()){if(j==b.size()||(i<a.size()&&a[i]<b[j])){if(op!=Op::intersect&&!put(a[i]))return {};++i;}else if(i==a.size()||b[j]<a[i]){if(op==Op::unite&&!put(b[j]))return {};++j;}else{if(op!=Op::difference&&!put(a[i]))return {};++i;++j;}}return z;}
    std::optional<std::span<const U>> sparse_span()const noexcept{if(auto a=std::get_if<TinySet>(&rep_))return std::span<const U>(a->data.data(),a->n);if(auto a=std::get_if<Sparse>(&rep_))return std::span<const U>(a->values());return {};}

public:
    static WordEngine build(std::span<const U> w,Sparse::Mode mode=Sparse::Mode::automatic,size_t expected=8192){
        if(w.size()>4096)throw AlgebraResource{};U g=0,total=0;bool overflow=false;size_t n=0;for(U x:w)if(x){++n;if(g!=1)g=std::gcd(g,x);if(!overflow){if(x>MAX-total)overflow=true;else total+=x;}}
        if(!n)return WordEngine(r8::AP{});U span=overflow?MAX:total/g;bool dense=span<1048576&&(n>18||span/64+1<=(U(1)<<n)/2);if(dense){if(span<1024){auto d=TinyBitmap::build(w,g,span);if(d.count_==span+1)return WordEngine(r8::AP{g,total});return WordEngine(std::move(d));}if(auto a=r8::complete(w))return WordEngine(*a);return WordEngine(r8::Dense::build(w,g,span));}
        if(n<=18)return from_sorted(build_sparse(w),mode,expected);return WordEngine(P::build(w));
    }
    bool query(U x)const{return std::visit([&](auto const& r){return r.query(x);},rep_);}Count count()const{return std::visit([](auto const& r){return r.count();},rep_);}
    const char* kind()const{if(std::holds_alternative<TinySet>(rep_))return "tiny_set";if(std::holds_alternative<TinyBitmap>(rep_))return "tiny_bitmap";if(auto s=std::get_if<Sparse>(&rep_))return s->hashed()?"direct_hash":"fast_radix";if(std::holds_alternative<r8::Dense>(rep_))return "dense";if(std::holds_alternative<r8::AP>(rep_))return "ap";return std::get<P>(rep_).kind();}
    static WordEngine from_portfolio(P p){return WordEngine(std::move(p));}
    P numeric()const{if(std::holds_alternative<TinySet>(rep_)||std::holds_alternative<TinyBitmap>(rep_))return P::from_values(values());if(auto p=std::get_if<P>(&rep_))return *p;if(auto s=std::get_if<Sparse>(&rep_))return P::from_values(s->values());if(auto a=std::get_if<r8::AP>(&rep_)){std::vector<uint8_t> v{'A','S','C','X','A','P','0','1'};for(U x:{a->step,a->first,a->last})for(unsigned i=0;i<8;++i)v.push_back(static_cast<uint8_t>(x>>(8*i)));return P::restore(v);}const auto& d=std::get<r8::Dense>(rep_);std::vector<U> v;for(size_t i=0;i<d.bits.size();++i){U z=d.bits[i];while(z){unsigned b=std::countr_zero(z);z&=z-1;v.push_back((U(i)*64+b)*d.step);}}return P::from_values(std::move(v));}
    // Emit directly from the exact representation. Count is checked before any
    // output allocation, and all emitted coordinates are bounded uint64 values.
    std::vector<U> values(size_t cap=262144) const {
        return std::visit([&](auto const& r)->std::vector<U>{
            using T=std::decay_t<decltype(r)>;
            if constexpr(std::is_same_v<T,P>)return r.values(cap);
            else {auto c=r.count();if(c.full||c.low>cap||c.low>std::vector<U>{}.max_size())throw AlgebraResource{};
                if constexpr(std::is_same_v<T,Sparse>)return r.values();else if constexpr(std::is_same_v<T,TinySet>)return std::vector<U>(r.data.begin(),r.data.begin()+r.n);
                else {std::vector<U> out;out.reserve(size_t(c.low));
                    if constexpr(std::is_same_v<T,r8::AP>){for(U x=r.first;;x+=r.step){out.push_back(x);if(x==r.last)break;}}
                    else {size_t words=r.bits.size();if constexpr(std::is_same_v<T,TinyBitmap>)words=r.words;for(size_t i=0;i<words;++i){U z=r.bits[i];while(z){unsigned b=std::countr_zero(z);z&=z-1;U n=U(i)*64+b;if(n>MAX/r.step)throw std::logic_error("dense coordinate overflow");out.push_back(n*r.step);}}}
                    if(out.size()!=c.low)throw std::logic_error("materialization count invariant");return out;}
            }
        },rep_);
    }
    static WordEngine compose(const WordEngine& a,const WordEngine& b,Op op){
        if(unsigned(op)>3)throw std::invalid_argument("op");
        if(op!=Op::minkowski){
            // A word view can represent a physical bitmap or a bounded aligned
            // progression without allocating a temporary dense array.
            struct Words { U step; std::span<const U> bits; U lo=0,hi=0; bool ap=false;
                size_t size()const{return ap?size_t(hi/64+1):bits.size();}
                U word(size_t i)const{if(!ap)return i<bits.size()?bits[i]:0;U base=U(i)*64;if(base>hi||base+63<lo)return 0;unsigned l=lo>base?unsigned(lo-base):0,h=hi-base<63?unsigned(hi-base):63;return (MAX<<l)&(MAX>>(63-h));}
            };
            auto dense=[](const WordEngine& e)->std::optional<Words>{if(auto t=std::get_if<TinyBitmap>(&e.rep_))return Words{t->step,{t->bits.data(),t->words}};if(auto t=std::get_if<r8::Dense>(&e.rep_))return Words{t->step,t->bits};if(auto t=std::get_if<r8::AP>(&e.rep_))if(t->first%t->step==0&&t->last/t->step<1048576)return Words{t->step,{},t->first/t->step,t->last/t->step,true};return {};};
            // AP/AP fast path below avoids enumerating large intervals.
            auto l=dense(a),r=dense(b);
            if(l&&r&&!(l->ap&&r->ap&&l->step==r->step)){
                auto emit=[&](U step,size_t n,auto fill)->WordEngine{if(n<=16){TinyBitmap z;z.step=step;z.words=n;fill(z.bits.data(),z.count_);return WordEngine(z);}r8::Dense z{step,std::vector<U>(n),0};fill(z.bits.data(),z.count_);return WordEngine(std::move(z));};
                auto each=[](const Words& w,auto fn){for(size_t i=0;i<w.size();++i){U v=w.word(i);while(v){unsigned b=std::countr_zero(v);v&=v-1;U n=U(i)*64+b;if(n>MAX/w.step)throw std::logic_error("dense coordinate overflow");fn(n,n*w.step);}}};
                if(l->step==r->step){size_t n=op==Op::unite?std::max(l->size(),r->size()):op==Op::intersect?std::min(l->size(),r->size()):l->size();return emit(l->step,n,[&](U* bits,U& count){for(size_t i=0;i<n;++i){U x=l->word(i),y=r->word(i);U v=op==Op::unite?x|y:op==Op::intersect?x&y:x&~y;bits[i]=v;count+=std::popcount(v);}});}
                // Exact power-of-two lattice transforms. Intersection uses the
                // coarser lattice; difference retains its left coordinate system.
                // Union uses the finer lattice if the expanded span is bounded.
                U small=std::min(l->step,r->step),large=std::max(l->step,r->step);
                if(large%small==0&&large/small<=64&&std::has_single_bit(large/small)){
                    U target=op==Op::unite?small:op==Op::intersect?large:l->step;
                    auto top=[](const Words& w)->U{for(size_t i=w.size();i--;){U v=w.word(i);if(v){U n=U(i)*64+std::bit_width(v)-1;if(n>MAX/w.step)throw std::logic_error("dense coordinate overflow");return n*w.step;}}return 0;};
                    U hi=op==Op::unite?std::max(top(*l),top(*r)):op==Op::intersect?std::min(top(*l),top(*r)):top(*l);
                    if(hi/target<1048576){size_t n=size_t(hi/target/64+1);
                        auto word=[&](const Words& w,size_t i){return rescale_word([&](size_t j){return j<w.size()?w.word(j):U(0);},i,unsigned(std::max(w.step,target)/std::min(w.step,target)),w.step>=target);};
                        return emit(target,n,[&](U* bits,U& count){for(size_t i=0;i<n;++i){U x=word(*l,i),y=word(*r,i),v=op==Op::unite?x|y:op==Op::intersect?x&y:x&~y;bits[i]=v;count+=std::popcount(v);}});
                    }
                }
                if(op!=Op::unite){const Words* x=&*l;const WordEngine* y=&b;if(op==Op::intersect&&b.count().low<a.count().low){x=&*r;y=&a;}return emit(x->step,x->size(),[&](U* bits,U& count){each(*x,[&](U n,U v){if(y->query(v)==(op==Op::intersect)){bits[n/64]|=U(1)<<(n%64);++count;}});});}
                auto high=[](const Words& w)->U{for(size_t i=w.size();i--;){U v=w.word(i);if(v){U n=U(i)*64+std::bit_width(v)-1;if(n>MAX/w.step)throw std::logic_error("dense coordinate overflow");return n*w.step;}}return 0;};
                U g=std::gcd(l->step,r->step),top=std::max(high(*l),high(*r))/g;if(top<1048576)return emit(g,size_t(top/64+1),[&](U* bits,U& count){auto add=[&](U,U v){U n=v/g;bits[n/64]|=U(1)<<(n%64);};each(*l,add);each(*r,add);for(size_t i=0;i<=top/64;++i)count+=std::popcount(bits[i]);});
            }
            auto avalues=a.sparse_span(),bvalues=b.sparse_span();if(avalues&&bvalues){if(auto z=bounded_boolean(*avalues,*bvalues,op))return WordEngine(*z);if(std::holds_alternative<TinySet>(a.rep_)||std::holds_alternative<TinySet>(b.rep_))return from_sorted(algebra(*avalues,*bvalues,op));}
        }
        if(op!=Op::minkowski){
            auto x=std::get_if<r8::AP>(&a.rep_), y=std::get_if<r8::AP>(&b.rep_);
            if(x&&y&&x->step==y->step&&x->first%x->step==y->first%y->step){
                U step=x->step, lo=std::max(x->first,y->first),hi=std::min(x->last,y->last);
                auto empty=[](){return WordEngine(TinySet{});};
                if(op==Op::intersect)return lo>hi?empty():WordEngine(r8::AP{step,hi,lo});
                if(op==Op::unite){auto l=x,r=y;if(l->first>r->first)std::swap(l,r);if(r->first<=l->last||r->first-l->last<=step)return WordEngine(r8::AP{step,std::max(l->last,r->last),l->first});}
                if(op==Op::difference){if(lo>hi)return WordEngine(*x);if(lo==x->first&&hi==x->last)return empty();if(lo==x->first)return WordEngine(r8::AP{step,x->last,hi+step});if(hi==x->last)return WordEngine(r8::AP{step,lo-step,x->first});}
            }
            // Treat a bounded aligned progression as a virtual dense word array;
            // never materialize or construct an intermediate Portfolio.
            auto ld=std::get_if<r8::Dense>(&a.rep_),rd=std::get_if<r8::Dense>(&b.rep_);
            if((x&&rd)||(ld&&y)){
                auto ap=x?x:y;auto d=ld?ld:rd;U step=d->step;
                if(ap->step==step&&ap->first%step==0&&ap->last/step<1048576){
                    U lo=ap->first/step,hi=ap->last/step;size_t an=x?size_t(hi/64+1):ld->bits.size(),bn=y?size_t(hi/64+1):rd->bits.size();
                    size_t n=op==Op::unite?std::max(an,bn):op==Op::intersect?std::min(an,bn):an;
                    auto word=[&](size_t i)->U{U base=U(i)*64;if(base>hi||base+63<lo)return 0;unsigned l=lo>base?unsigned(lo-base):0,h=hi-base<63?unsigned(hi-base):63;return (MAX<<l)&(MAX>>(63-h));};
                    r8::Dense z{step,std::vector<U>(n),0};for(size_t i=0;i<n;++i){U l=x?word(i):i<ld->bits.size()?ld->bits[i]:0,r=y?word(i):i<rd->bits.size()?rd->bits[i]:0;U v=op==Op::unite?l|r:op==Op::intersect?l&r:l&~r;z.bits[i]=v;z.count_+=std::popcount(v);}return WordEngine(std::move(z));
                }
            }
        }

        if(auto l=std::get_if<r8::Dense>(&a.rep_))if(auto r=std::get_if<r8::Dense>(&b.rep_))if(l->step==r->step&&op!=Op::minkowski){size_t n=op==Op::unite?std::max(l->bits.size(),r->bits.size()):op==Op::intersect?std::min(l->bits.size(),r->bits.size()):l->bits.size();r8::Dense z{l->step,std::vector<U>(n),0};for(size_t i=0;i<n;++i){U x=i<l->bits.size()?l->bits[i]:0,y=i<r->bits.size()?r->bits[i]:0;z.bits[i]=op==Op::unite?x|y:op==Op::intersect?x&y:x&~y;z.count_+=std::popcount(z.bits[i]);}return WordEngine(std::move(z));}
        if(auto l=std::get_if<r8::Dense>(&a.rep_))if(auto r=std::get_if<r8::Dense>(&b.rep_))if(l->step!=r->step&&op!=Op::minkowski){
            // Every occupied coordinate i encodes i*step without overflow.
            // Intersection and difference retain an input lattice; union uses gcd.
            auto each=[](const r8::Dense& d,auto emit){for(size_t i=0;i<d.bits.size();++i){U bits=d.bits[i];while(bits){unsigned k=std::countr_zero(bits);bits&=bits-1;U n=U(i)*64+k;if(n>MAX/d.step)throw std::logic_error("dense coordinate overflow");emit(n,n*d.step);}}};
            if(op!=Op::unite){const r8::Dense* x=l;const r8::Dense* y=r;if(op==Op::intersect&&r->count_<l->count_)std::swap(x,y);r8::Dense z{x->step,std::vector<U>(x->bits.size()),0};each(*x,[&](U n,U v){if(y->query(v)==(op==Op::intersect)){z.bits[n/64]|=U(1)<<(n%64);++z.count_;}});return WordEngine(std::move(z));}
            U g=std::gcd(l->step,r->step);auto high=[](const r8::Dense& d)->U{for(size_t i=d.bits.size();i--;){U bits=d.bits[i];if(bits){U n=U(i)*64+std::bit_width(bits)-1;if(n>MAX/d.step)throw std::logic_error("dense coordinate overflow");return n*d.step;}}return 0;};
            U top=std::max(high(*l),high(*r))/g;if(top<1048576){r8::Dense z{g,std::vector<U>(size_t(top/64+1)),0};auto add=[&](U,U v){U n=v/g;z.bits[n/64]|=U(1)<<(n%64);};each(*l,add);each(*r,add);for(U v:z.bits)z.count_+=std::popcount(v);return WordEngine(std::move(z));}
        }
        if(auto l=std::get_if<Sparse>(&a.rep_))if(auto r=std::get_if<Sparse>(&b.rep_))try{return from_sorted(op==Op::minkowski?sumset_dispatch(l->values(),r->values()):boolean_sorted(l->values(),r->values(),op));}catch(const AlgebraResource&){}
        if(auto l=std::get_if<P>(&a.rep_))if(auto r=std::get_if<P>(&b.rep_))return WordEngine(P::compose(*l,*r,op));return WordEngine(P::compose(a.numeric(),b.numeric(),op));
    }
};
}
