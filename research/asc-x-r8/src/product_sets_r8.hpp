#pragma once
#include "block_index.hpp"
#include <memory>
#include "offset_dag_r8.hpp"
namespace ascx::r8 {
inline Count add_count(Count a,Count b){
    if(a.full||b.full){if((a.full&&(b.full||b.low))||(b.full&&a.low))throw std::logic_error("count overflow");return {0,true};}
    if(b.low<=MAX-a.low)return {a.low+b.low,false};
    if(b.low-1==MAX-a.low)return {0,true};
    throw std::logic_error("count overflow");
}
struct ProductLimits {std::size_t boxes=4096, work=4000000;};
class ProductResource:public std::runtime_error{public:ProductResource():std::runtime_error("product resource limit"){} };
class ProductFallback:public std::runtime_error{public:ProductFallback():std::runtime_error("uncertified local sum; numeric fallback required"){} };
// Exact union of disjoint Cartesian boxes over a common injective numerical basis.
// Local coordinate labels are distinct numerical sums, not original subset masks.
class ProductSet {
public:
    using Box=std::array<U,64>;
    using Basis=std::shared_ptr<const BlockIndex>;
private:
    Basis basis_;
    std::vector<Box> boxes_;
    std::size_t dimensions()const{return basis_->blocks();}
    static void charge(ProductLimits& lim,std::size_t n=1){if(n>lim.work)throw ProductResource{};lim.work-=n;}
    void add(Box b,ProductLimits& lim){if(boxes_.size()>=lim.boxes)throw ProductResource{};boxes_.push_back(b);}
    void compatible(const ProductSet& b)const{if(basis_.get()!=b.basis_.get())throw std::invalid_argument("foreign basis");}
    bool overlap(const Box&a,const Box&b,Box& r,ProductLimits& lim)const{
        charge(lim,dimensions()+1);for(std::size_t i=0;i<dimensions();++i){r[i]=a[i]&b[i];if(!r[i])return false;}return true;
    }
    void subtract(Box a,const Box& b,ProductSet& out,ProductLimits& lim)const{
        Box shared{};if(!overlap(a,b,shared,lim)){out.add(a,lim);return;}
        charge(lim,dimensions()+1);for(std::size_t i=0;i<dimensions();++i){U outside=a[i]&~b[i];if(outside){Box piece=a;piece[i]=outside;out.add(piece,lim);}a[i]=shared[i];}
    }
    ProductSet diff(const ProductSet& b,ProductLimits& lim)const{
        ProductSet out(basis_);for(auto a:boxes_)out.add(a,lim);
        for(const auto& right:b.boxes_){ProductSet next(basis_);for(auto left:out.boxes_)subtract(left,right,next,lim);out=std::move(next);}
        return out;
    }
    void union_box(Box b,ProductLimits& lim){
        ProductSet singleton(basis_);singleton.add(b,lim);auto rest=singleton.diff(*this,lim);for(auto x:rest.boxes_)add(x,lim);
    }
public:
    explicit ProductSet(Basis basis):basis_(std::move(basis)){
        if(!basis_)throw std::invalid_argument("null basis");for(std::size_t i=0;i<dimensions();++i)if(basis_->local_size(i)>64)throw std::invalid_argument("local choices exceed 64");
    }
    static ProductSet box(Basis basis,Box choices,ProductLimits lim={}){
        ProductSet r(std::move(basis));for(std::size_t i=0;i<r.dimensions();++i){auto n=r.basis_->local_size(i);if(!choices[i]||(n<64&&(choices[i]>>n)))throw std::invalid_argument("invalid coordinate choices");}r.add(choices,lim);return r;
    }
    static ProductSet from_weights(Basis basis,U allowed,ProductLimits lim={}){
        if(!basis)throw std::invalid_argument("null basis");Box choices{};for(std::size_t i=0;i<basis->blocks();++i)choices[i]=basis->local_choices(i,allowed);return box(std::move(basis),choices,lim);
    }
    bool query(U target)const{
        std::array<std::size_t,64> coordinate{};if(!basis_->decode(target,&coordinate))return false;
        for(const auto& b:boxes_){bool match=true;for(std::size_t i=0;i<dimensions();++i)if(!(b[i]&(U(1)<<coordinate[i]))){match=false;break;}if(match)return true;}return false;
    }
    Count count()const{Count total{};for(const auto& b:boxes_){Count c{1,false};for(std::size_t i=0;i<dimensions();++i)c=multiply(c,std::popcount(b[i]));total=add_count(total,c);}return total;}
    std::size_t boxes()const{return boxes_.size();}
    bool same_basis(const ProductSet& b)const{return basis_==b.basis_;}
    std::vector<U> values(std::size_t cap)const{
        auto c=count();if(c.full||c.low>cap)throw ProductResource{};
        std::vector<U> out;out.reserve(static_cast<std::size_t>(c.low));
        for(const auto& box:boxes_){std::vector<U> v{0};for(std::size_t d=0;d<dimensions();++d){std::vector<U> next;U choices=box[d];next.reserve(v.size()*std::popcount(choices));while(choices){auto k=std::countr_zero(choices);choices&=choices-1;U x=basis_->local_value(d,k);for(U y:v)next.push_back(x+y);}v.swap(next);}out.insert(out.end(),v.begin(),v.end());}
        std::sort(out.begin(),out.end());return out;
    }
    od8::Ref graph(od8::Arena& arena)const{
        od8::Ref root{};for(const auto& box:boxes_){od8::Ref term{0,1};for(std::size_t d=0;d<dimensions();++d){std::vector<U> v;U choices=box[d];while(choices){auto k=std::countr_zero(choices);choices&=choices-1;v.push_back(basis_->local_value(d,k));}std::sort(v.begin(),v.end());term=arena.compose(term,arena.from_values(std::move(v)),3);}root=arena.compose(root,term,0);}return root;
    }
    ProductSet difference(const ProductSet& b,ProductLimits lim={})const{compatible(b);return diff(b,lim);}
    ProductSet unite(const ProductSet& b,ProductLimits lim={})const{compatible(b);ProductSet r(basis_);for(auto a:boxes_)r.add(a,lim);auto rest=b.diff(*this,lim);for(auto x:rest.boxes_)r.add(x,lim);return r;}
    ProductSet intersection(const ProductSet& b,ProductLimits lim={})const{compatible(b);ProductSet r(basis_);for(auto x:boxes_)for(auto y:b.boxes_){Box z{};if(overlap(x,y,z,lim))r.add(z,lim);}return r;}
    ProductSet minkowski(const ProductSet& b,ProductLimits lim={})const{
        compatible(b);ProductSet r(basis_);
        for(const auto& x:boxes_)for(const auto& y:b.boxes_){Box z{};charge(lim,dimensions()+1);
            for(std::size_t d=0;d<dimensions();++d){U left=x[d];while(left){unsigned i=std::countr_zero(left);left&=left-1;U right=y[d],v=basis_->local_value(d,i);while(right){charge(lim);unsigned j=std::countr_zero(right);right&=right-1;U w=basis_->local_value(d,j);if(v>MAX-w)throw ProductFallback{};auto k=basis_->local_index(d,v+w);if(!k)throw ProductFallback{};z[d]|=U(1)<<*k;}}}
            // Different box pairs may produce overlapping boxes; disjointize exactly.
            r.union_box(z,lim);
        }return r;
    }
};
}
