#pragma once
#include "r9.hpp"
#include "../r103/i_product.hpp"
namespace ascx::r104ac {
using r103i::ProductSet;using r103i::BlockIndex;
using P=r9::P;
// Certified single-box operand plan. Boolean views never materialize fragments
// until explicit conversion. A result owns the common basis, not the plan.
class DescriptorViewPlan {
    using Box=ProductSet::Box;using Product=ProductSet;using W=od8::W;
    struct State { std::shared_ptr<const BlockIndex> basis; std::vector<Box> boxes;std::vector<Count> counts,overlaps; };
    static W wide(Count c){return c.full?W(1)<<64:W(c.low);}
    static Count narrow(W x){if(x>W(1)<<64)throw std::logic_error("count overflow");return {x.lo,x.hi!=0};}
    static Count box_count(const State& s,const Box& a){Count c{1,false};for(size_t i=0;i<s.basis->blocks();++i)c=multiply(c,std::popcount(a[i]));return c;}
    static bool has(const State& s,const Box& a,const std::array<size_t,64>& coords){for(size_t i=0;i<s.basis->blocks();++i)if(!(a[i]&(U(1)<<coords[i])))return false;return true;}
public:
    struct Boolean {
        std::shared_ptr<const State> s;size_t a,b;Op op;
        bool query(U x)const{bool cached=!s->overlaps.empty();Count common=cached?s->overlaps[a*s->counts.size()+b]:Count{};if(cached&&op==Op::intersect&&common==Count{1,false})return x==0;if(op==Op::difference&&(x==0||(cached&&common==s->counts[a])))return false;const auto& l=s->boxes[a];const auto& r=s->boxes[b];if(op==Op::intersect)return s->basis->decode_if(x,[&](size_t d,size_t i){return (l[d]&r[d])&(U(1)<<i);});bool left=true,right=true;if(op==Op::unite)return s->basis->decode_if(x,[&](size_t d,size_t i){U bit=U(1)<<i;left=left&&bool(l[d]&bit);right=right&&bool(r[d]&bit);return left||right;});bool valid=s->basis->decode_if(x,[&](size_t d,size_t i){U bit=U(1)<<i;right=right&&bool(r[d]&bit);return bool(l[d]&bit);});return valid&&!right;}
        Count count()const{Count common{1,false};if(!s->overlaps.empty())common=s->overlaps[a*s->counts.size()+b];else for(size_t i=0;i<s->basis->blocks();++i){auto n=std::popcount(s->boxes[a][i]&s->boxes[b][i]);if(!n){common={};break;}common=multiply(common,n);}if(op==Op::intersect)return common;if(op==Op::difference)return narrow(wide(s->counts[a])-wide(common));return narrow(wide(s->counts[a])+wide(s->counts[b])-wide(common));}
        Product materialize(r8::ProductLimits lim={})const{auto l=Product::box(s->basis,s->boxes[a],lim),r=Product::box(s->basis,s->boxes[b],lim);if(op==Op::unite)return l.unite(r,lim);if(op==Op::intersect)return l.intersection(r,lim);return l.difference(r,lim);}
    };
    struct Descriptor {
        const State* s;size_t a,b;Op op;
        bool query(U x)const{bool cached=!s->overlaps.empty();Count common=cached?s->overlaps[a*s->counts.size()+b]:Count{};if(cached&&op==Op::intersect&&common==Count{1,false})return x==0;if(op==Op::difference&&(x==0||(cached&&common==s->counts[a])))return false;const auto& l=s->boxes[a];const auto& r=s->boxes[b];if(op==Op::intersect)return s->basis->decode_if(x,[&](size_t d,size_t i){return (l[d]&r[d])&(U(1)<<i);});bool left=true,right=true;if(op==Op::unite)return s->basis->decode_if(x,[&](size_t d,size_t i){U bit=U(1)<<i;left=left&&bool(l[d]&bit);right=right&&bool(r[d]&bit);return left||right;});bool valid=s->basis->decode_if(x,[&](size_t d,size_t i){U bit=U(1)<<i;right=right&&bool(r[d]&bit);return bool(l[d]&bit);});return valid&&!right;}
        Count count()const{Count common{1,false};if(!s->overlaps.empty())common=s->overlaps[a*s->counts.size()+b];else for(size_t i=0;i<s->basis->blocks();++i){auto n=std::popcount(s->boxes[a][i]&s->boxes[b][i]);if(!n){common={};break;}common=multiply(common,n);}if(op==Op::intersect)return common;if(op==Op::difference)return narrow(wide(s->counts[a])-wide(common));return narrow(wide(s->counts[a])+wide(s->counts[b])-wide(common));}
        Product materialize(r8::ProductLimits lim={})const{auto l=Product::box(s->basis,s->boxes[a],lim),r=Product::box(s->basis,s->boxes[b],lim);if(op==Op::unite)return l.unite(r,lim);if(op==Op::intersect)return l.intersection(r,lim);return l.difference(r,lim);}
    };
    struct SumBox {
        std::shared_ptr<const State> s;Box choices;
        bool query(U x)const{return s->basis->decode_if(x,[&](size_t d,size_t i){return choices[d]&(U(1)<<i);});}
        Count count()const{return box_count(*s,choices);}
        Product materialize(r8::ProductLimits lim={})const{return Product::box(s->basis,choices,lim);}
    };
    struct Result {
        std::variant<P,Boolean,SumBox> value;
        bool query(U x)const{return std::visit([&](auto const& r){return r.query(x);},value);}
        Count count()const{return std::visit([](auto const& r){return r.count();},value);}
        std::optional<Product> materialize(r8::ProductLimits lim={})const{if(auto b=std::get_if<Boolean>(&value))return b->materialize(lim);if(auto b=std::get_if<SumBox>(&value))return b->materialize(lim);return {};}
    };
private:
    std::shared_ptr<const State> state_;const std::vector<std::vector<U>>& inputs_;
public:
    explicit DescriptorViewPlan(const std::vector<std::vector<U>>& inputs):inputs_(inputs){
        std::vector<U>w;bool eligible=true;for(auto& v:inputs_){if(v.size()>64-w.size()){eligible=false;break;}w.insert(w.end(),v.begin(),v.end());}
        // Each partially built block's distinct sums can only grow, so a
        // 65th local value can never later become an eligible <=64-value block.
        if(eligible)if(auto b=BlockIndex::build(w,{64,262144}))if(b->blocks()>1){auto s=std::make_shared<State>();s->basis=std::make_shared<const BlockIndex>(std::move(*b));size_t offset=0;for(auto& v:inputs_){U mask=0;for(size_t i=0;i<v.size();++i)mask|=U(1)<<(offset+i);offset+=v.size();Box box{};for(size_t i=0;i<s->basis->blocks();++i)box[i]=s->basis->local_choices(i,mask);s->boxes.push_back(box);s->counts.push_back(box_count(*s,box));}size_t n=s->boxes.size();if(n<=8){s->overlaps.resize(n*n);for(size_t i=0;i<n;++i){s->overlaps[i*n+i]=s->counts[i];for(size_t j=0;j<i;++j){Count c{1,false};for(size_t d=0;d<s->basis->blocks();++d){auto k=std::popcount(s->boxes[i][d]&s->boxes[j][d]);if(!k){c={};break;}c=multiply(c,k);}s->overlaps[i*n+j]=s->overlaps[j*n+i]=c;}}}state_=std::move(s);return;}
        // No fallback built here: Session compiles numeric operands if certification fails.
    }
    DescriptorViewPlan(const DescriptorViewPlan&)=delete;
    DescriptorViewPlan(std::vector<std::vector<U>>&&)=delete;
    DescriptorViewPlan& operator=(const DescriptorViewPlan&)=delete;
    bool symbolic()const{return bool(state_);}
    Boolean boolean(size_t a,size_t b,Op op)const{if(!state_||a>=state_->boxes.size()||b>=state_->boxes.size()||unsigned(op)>unsigned(Op::difference))throw std::invalid_argument("invalid Boolean view");return {state_,a,b,op};}
    Descriptor descriptor(size_t a,size_t b,Op op)const{if(!state_||a>=state_->boxes.size()||b>=state_->boxes.size()||unsigned(op)>unsigned(Op::difference))throw std::invalid_argument("invalid Boolean descriptor");return {state_.get(),a,b,op};}
    Result compose(size_t a,size_t b,Op op)const{
        if(unsigned(op)>3)throw std::invalid_argument("operation");
        if(state_){const auto& x=state_->boxes.at(a);const auto& y=state_->boxes.at(b);if(op!=Op::minkowski)return {Boolean{state_,a,b,op}};
            Box out{};bool closed=true;for(size_t d=0;d<state_->basis->blocks()&&closed;++d){U l=x[d],right=y[d];if((l&right&U(1))&&state_->basis->local_value(d,0)==0){out[d]=l|right;l&=~U(1);right&=~U(1);}while(l&&closed){auto i=std::countr_zero(l);l&=l-1;U v=state_->basis->local_value(d,i),r=right;while(r){auto j=std::countr_zero(r);r&=r-1;U z=state_->basis->local_value(d,j);if(v>MAX-z){closed=false;break;}auto k=state_->basis->local_index(d,v+z);if(!k){closed=false;break;}out[d]|=U(1)<<*k;}}}if(closed)return {SumBox{state_,out}};
            return {P::compose(P::build(inputs_.at(a)),P::build(inputs_.at(b)),op)};
        }
        throw std::logic_error("numeric fallback belongs to session");
    }
};
}
