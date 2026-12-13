#pragma once
#include "../r103/lattice.hpp"
namespace ascx::r104 {
using r103d::Sparse;using r103d::P;using r103d::build_sparse;using r103d::boolean_sorted;
class DirectEngine {
    using Rep=std::variant<r8::AP,r8::Dense,Sparse,P>;Rep rep_;
    explicit DirectEngine(Rep r):rep_(std::move(r)){}
public:
    static DirectEngine build(std::span<const U> w,Sparse::Mode mode=Sparse::Mode::automatic,size_t expected=8192){
        if(w.size()>4096)throw AlgebraResource{};U g=0,total=0;bool overflow=false;size_t n=0;for(U x:w)if(x){++n;if(g!=1)g=std::gcd(g,x);if(!overflow){if(x>MAX-total)overflow=true;else total+=x;}}
        if(!n)return DirectEngine(r8::AP{});U span=overflow?MAX:total/g;bool dense=span<1048576&&(n>18||span/64+1<=(U(1)<<n)/2);if(dense){if(auto a=r8::complete(w))return DirectEngine(*a);return DirectEngine(r8::Dense::build(w,g,span));}
        if(n<=18)return DirectEngine(Sparse(build_sparse(w),mode,expected));return DirectEngine(P::build(w));
    }
    bool query(U x)const{return std::visit([&](auto const& r){return r.query(x);},rep_);}Count count()const{return std::visit([](auto const& r){return r.count();},rep_);}
    const char* kind()const{if(auto s=std::get_if<Sparse>(&rep_))return s->hashed()?"direct_hash":"fast_radix";if(std::holds_alternative<r8::Dense>(rep_))return "dense";if(std::holds_alternative<r8::AP>(rep_))return "ap";return std::get<P>(rep_).kind();}
    static DirectEngine from_portfolio(P p){return DirectEngine(std::move(p));}
    P numeric()const{if(auto p=std::get_if<P>(&rep_))return *p;if(auto s=std::get_if<Sparse>(&rep_))return P::from_values(s->values());if(auto a=std::get_if<r8::AP>(&rep_)){std::vector<uint8_t> v{'A','S','C','X','A','P','0','1'};for(U x:{a->step,a->first,a->last})for(unsigned i=0;i<8;++i)v.push_back(static_cast<uint8_t>(x>>(8*i)));return P::restore(v);}const auto& d=std::get<r8::Dense>(rep_);std::vector<U> v;for(size_t i=0;i<d.bits.size();++i){U z=d.bits[i];while(z){unsigned b=std::countr_zero(z);z&=z-1;v.push_back((U(i)*64+b)*d.step);}}return P::from_values(std::move(v));}
    // Emit directly from the exact representation. Count is checked before any
    // output allocation, and all emitted coordinates are bounded uint64 values.
    std::vector<U> values(size_t cap=262144) const {
        return std::visit([&](auto const& r)->std::vector<U>{
            using T=std::decay_t<decltype(r)>;
            if constexpr(std::is_same_v<T,P>)return r.values(cap);
            else {auto c=r.count();if(c.full||c.low>cap||c.low>std::vector<U>{}.max_size())throw AlgebraResource{};
                if constexpr(std::is_same_v<T,Sparse>)return r.values();
                else {std::vector<U> out;out.reserve(size_t(c.low));
                    if constexpr(std::is_same_v<T,r8::AP>){for(U x=r.first;;x+=r.step){out.push_back(x);if(x==r.last)break;}}
                    else {for(size_t i=0;i<r.bits.size();++i){U z=r.bits[i];while(z){unsigned b=std::countr_zero(z);z&=z-1;U n=U(i)*64+b;if(n>MAX/r.step)throw std::logic_error("dense coordinate overflow");out.push_back(n*r.step);}}}
                    if(out.size()!=c.low)throw std::logic_error("materialization count invariant");return out;}
            }
        },rep_);
    }
    static DirectEngine compose(const DirectEngine& a,const DirectEngine& b,Op op){
        if(unsigned(op)>3)throw std::invalid_argument("op");
        if(auto l=std::get_if<r8::Dense>(&a.rep_))if(auto r=std::get_if<r8::Dense>(&b.rep_))if(l->step==r->step&&op!=Op::minkowski){size_t n=op==Op::unite?std::max(l->bits.size(),r->bits.size()):op==Op::intersect?std::min(l->bits.size(),r->bits.size()):l->bits.size();r8::Dense z{l->step,std::vector<U>(n),0};for(size_t i=0;i<n;++i){U x=i<l->bits.size()?l->bits[i]:0,y=i<r->bits.size()?r->bits[i]:0;z.bits[i]=op==Op::unite?x|y:op==Op::intersect?x&y:x&~y;z.count_+=std::popcount(z.bits[i]);}return DirectEngine(std::move(z));}
        if(auto l=std::get_if<r8::Dense>(&a.rep_))if(auto r=std::get_if<r8::Dense>(&b.rep_))if(l->step!=r->step&&op!=Op::minkowski){
            // Every occupied coordinate i encodes i*step without overflow.
            // Intersection and difference retain an input lattice; union uses gcd.
            auto each=[](const r8::Dense& d,auto emit){for(size_t i=0;i<d.bits.size();++i){U bits=d.bits[i];while(bits){unsigned k=std::countr_zero(bits);bits&=bits-1;U n=U(i)*64+k;if(n>MAX/d.step)throw std::logic_error("dense coordinate overflow");emit(n,n*d.step);}}};
            if(op!=Op::unite){const r8::Dense* x=l;const r8::Dense* y=r;if(op==Op::intersect&&r->count_<l->count_)std::swap(x,y);r8::Dense z{x->step,std::vector<U>(x->bits.size()),0};each(*x,[&](U n,U v){if(y->query(v)==(op==Op::intersect)){z.bits[n/64]|=U(1)<<(n%64);++z.count_;}});return DirectEngine(std::move(z));}
            U g=std::gcd(l->step,r->step);auto high=[](const r8::Dense& d)->U{for(size_t i=d.bits.size();i--;){U bits=d.bits[i];if(bits){U n=U(i)*64+std::bit_width(bits)-1;if(n>MAX/d.step)throw std::logic_error("dense coordinate overflow");return n*d.step;}}return 0;};
            U top=std::max(high(*l),high(*r))/g;if(top<1048576){r8::Dense z{g,std::vector<U>(size_t(top/64+1)),0};auto add=[&](U,U v){U n=v/g;z.bits[n/64]|=U(1)<<(n%64);};each(*l,add);each(*r,add);for(U v:z.bits)z.count_+=std::popcount(v);return DirectEngine(std::move(z));}
        }
        if(auto l=std::get_if<Sparse>(&a.rep_))if(auto r=std::get_if<Sparse>(&b.rep_))try{return DirectEngine(Sparse(op==Op::minkowski?sumset_dispatch(l->values(),r->values()):boolean_sorted(l->values(),r->values(),op),Sparse::Mode::automatic,256));}catch(const AlgebraResource&){}
        if(auto l=std::get_if<P>(&a.rep_))if(auto r=std::get_if<P>(&b.rep_))return DirectEngine(P::compose(*l,*r,op));return DirectEngine(P::compose(a.numeric(),b.numeric(),op));
    }
};
}
