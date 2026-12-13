#pragma once
#include "../r103/lattice.hpp"
namespace ascx::r104repair {
using r103d::Sparse;using r103d::P;using r103d::build_sparse;using r103d::boolean_sorted;
class FastEngine {
    using Rep=std::variant<r8::AP,r8::Dense,Sparse,P>;Rep rep_;
    explicit FastEngine(Rep r):rep_(std::move(r)){}
public:
    static FastEngine build(std::span<const U> w,Sparse::Mode mode=Sparse::Mode::automatic,size_t expected=8192){
        if(w.size()>4096)throw AlgebraResource{};U g=0,total=0;bool overflow=false;size_t n=0;for(U x:w)if(x){++n;if(g!=1)g=std::gcd(g,x);if(!overflow){if(x>MAX-total)overflow=true;else total+=x;}}
        if(!n)return FastEngine(r8::AP{});U span=overflow?MAX:total/g;bool dense=span<1048576&&(n>18||span/64+1<=(U(1)<<n)/2);if(dense){if(auto a=r8::complete(w))return FastEngine(*a);return FastEngine(r8::Dense::build(w,g,span));}
        if(n<=18)return FastEngine(Sparse(build_sparse(w),mode,expected));return FastEngine(P::build(w));
    }
    bool query(U x)const{return std::visit([&](auto const& r){return r.query(x);},rep_);}Count count()const{return std::visit([](auto const& r){return r.count();},rep_);}
    const char* kind()const{if(auto s=std::get_if<Sparse>(&rep_))return s->hashed()?"direct_hash":"fast_radix";if(std::holds_alternative<r8::Dense>(rep_))return "dense";if(std::holds_alternative<r8::AP>(rep_))return "ap";return std::get<P>(rep_).kind();}
    static FastEngine from_portfolio(P p){return FastEngine(std::move(p));}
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
    static FastEngine compose(const FastEngine& a,const FastEngine& b,Op op){
        if(unsigned(op)>3)throw std::invalid_argument("op");
        if(op!=Op::minkowski){
            auto x=std::get_if<r8::AP>(&a.rep_), y=std::get_if<r8::AP>(&b.rep_);
            if(x&&y&&x->step==y->step&&x->first%x->step==y->first%y->step){
                U step=x->step, lo=std::max(x->first,y->first),hi=std::min(x->last,y->last);
                auto empty=[](){return FastEngine(Sparse(std::vector<U>{},Sparse::Mode::radix));};
                if(op==Op::intersect)return lo>hi?empty():FastEngine(r8::AP{step,hi,lo});
                if(op==Op::unite){auto l=x,r=y;if(l->first>r->first)std::swap(l,r);if(r->first<=l->last||r->first-l->last<=step)return FastEngine(r8::AP{step,std::max(l->last,r->last),l->first});}
                if(op==Op::difference){if(lo>hi)return FastEngine(*x);if(lo==x->first&&hi==x->last)return empty();if(lo==x->first)return FastEngine(r8::AP{step,x->last,hi+step});if(hi==x->last)return FastEngine(r8::AP{step,lo-step,x->first});}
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
                    r8::Dense z{step,std::vector<U>(n),0};for(size_t i=0;i<n;++i){U l=x?word(i):i<ld->bits.size()?ld->bits[i]:0,r=y?word(i):i<rd->bits.size()?rd->bits[i]:0;U v=op==Op::unite?l|r:op==Op::intersect?l&r:l&~r;z.bits[i]=v;z.count_+=std::popcount(v);}return FastEngine(std::move(z));
                }
            }
        }

        if(auto l=std::get_if<r8::Dense>(&a.rep_))if(auto r=std::get_if<r8::Dense>(&b.rep_))if(l->step==r->step&&op!=Op::minkowski){size_t n=op==Op::unite?std::max(l->bits.size(),r->bits.size()):op==Op::intersect?std::min(l->bits.size(),r->bits.size()):l->bits.size();r8::Dense z{l->step,std::vector<U>(n),0};for(size_t i=0;i<n;++i){U x=i<l->bits.size()?l->bits[i]:0,y=i<r->bits.size()?r->bits[i]:0;z.bits[i]=op==Op::unite?x|y:op==Op::intersect?x&y:x&~y;z.count_+=std::popcount(z.bits[i]);}return FastEngine(std::move(z));}
        if(auto l=std::get_if<r8::Dense>(&a.rep_))if(auto r=std::get_if<r8::Dense>(&b.rep_))if(l->step!=r->step&&op!=Op::minkowski){
            // Every occupied coordinate i encodes i*step without overflow.
            // Intersection and difference retain an input lattice; union uses gcd.
            auto each=[](const r8::Dense& d,auto emit){for(size_t i=0;i<d.bits.size();++i){U bits=d.bits[i];while(bits){unsigned k=std::countr_zero(bits);bits&=bits-1;U n=U(i)*64+k;if(n>MAX/d.step)throw std::logic_error("dense coordinate overflow");emit(n,n*d.step);}}};
            if(op!=Op::unite){const r8::Dense* x=l;const r8::Dense* y=r;if(op==Op::intersect&&r->count_<l->count_)std::swap(x,y);r8::Dense z{x->step,std::vector<U>(x->bits.size()),0};each(*x,[&](U n,U v){if(y->query(v)==(op==Op::intersect)){z.bits[n/64]|=U(1)<<(n%64);++z.count_;}});return FastEngine(std::move(z));}
            U g=std::gcd(l->step,r->step);auto high=[](const r8::Dense& d)->U{for(size_t i=d.bits.size();i--;){U bits=d.bits[i];if(bits){U n=U(i)*64+std::bit_width(bits)-1;if(n>MAX/d.step)throw std::logic_error("dense coordinate overflow");return n*d.step;}}return 0;};
            U top=std::max(high(*l),high(*r))/g;if(top<1048576){r8::Dense z{g,std::vector<U>(size_t(top/64+1)),0};auto add=[&](U,U v){U n=v/g;z.bits[n/64]|=U(1)<<(n%64);};each(*l,add);each(*r,add);for(U v:z.bits)z.count_+=std::popcount(v);return FastEngine(std::move(z));}
        }
        if(auto l=std::get_if<Sparse>(&a.rep_))if(auto r=std::get_if<Sparse>(&b.rep_))try{return FastEngine(Sparse(op==Op::minkowski?sumset_dispatch(l->values(),r->values()):boolean_sorted(l->values(),r->values(),op),Sparse::Mode::automatic,256));}catch(const AlgebraResource&){}
        if(auto l=std::get_if<P>(&a.rep_))if(auto r=std::get_if<P>(&b.rep_))return FastEngine(P::compose(*l,*r,op));return FastEngine(P::compose(a.numeric(),b.numeric(),op));
    }
};
}
