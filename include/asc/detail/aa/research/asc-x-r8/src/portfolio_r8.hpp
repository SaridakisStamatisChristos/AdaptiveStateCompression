#pragma once
#include "block_index.hpp"
#include "offset_dag_r8.hpp"
#include "product_sets_r8.hpp"
#include "algebra.hpp"
#include "convolution.hpp"
#include "../recovered/radix_sparse.hpp"
#include <numeric>
#include <memory>
#include <variant>
namespace ascx::r8 {
struct Limits { std::size_t sparse=262144, dense_bits=1048576, dag_nodes=2000000, dag_memo=4000000; U dag_fuel=100000000; BlockLimits block{}; std::size_t expected_queries=4096, max_items=4096; };
struct AP { U step=1, last=0, first=0; bool query(U x)const{return x>=first&&x<=last&&(step==1||(x-first)%step==0);} Count count()const{U q=(last-first)/step;return q==MAX?Count{0,true}:Count{q+1,false};} };
inline std::optional<AP> complete(std::span<const U> weights) {
    U g=0;std::vector<U> w;
    for(U x:weights)if(x){g=std::gcd(g,x);w.push_back(x);}
    if(!g)return AP{};
    if(*std::min_element(w.begin(),w.end())!=g)return {};
    std::sort(w.begin(),w.end()); U last=0, bound=MAX-MAX%g;
    for(U x:w){if(x>last && x-last>g)return {};last+=std::min(x,bound-last);if(last==bound)break;}
    return AP{g,last};
}
struct Dense {
    U step; std::vector<U> bits; U count_=0;
    bool query(U x)const {if(step!=1){if(x%step)return false;x/=step;}return x/64<bits.size()&&((bits[x/64]>>(x%64))&1);}
    Count count()const{return {count_,false};}
    static Dense build(std::span<const U> w,U g,U span){
        Dense d{g,std::vector<U>(static_cast<std::size_t>(span/64+1)),0};d.bits[0]=1;U high=0;
        for(U x:w){x/=g;if(!x)continue;U q=x/64,r=x%64;high+=x;
            for(U i=high/64+1;i-->q;){U add=d.bits[i-q]<<r;if(r&&i>q)add|=d.bits[i-q-1]>>(64-r);d.bits[i]|=add;}
        }
        for(U x:d.bits)d.count_+=std::popcount(x);
        return d;
    }
};
inline std::vector<U> shift_merge(const std::vector<U>& s,U x,std::size_t cap){
    if(s.empty())return {};if(s.size()>cap)throw od8::Resource{};if(!x)return s;
    std::size_t end=static_cast<std::size_t>(std::upper_bound(s.begin(),s.end(),MAX-x)-s.begin());
    if(!end)return s;
    std::vector<U> out;out.reserve(end>cap-s.size()?cap:s.size()+end);
    // Certified disjoint ordered blocks: append without a comparison per output.
    if(x> s.back()-s.front()){
        if(end>cap-s.size())throw od8::Resource{};
        out.insert(out.end(),s.begin(),s.end());for(std::size_t b=0;b<end;++b)out.push_back(s[b]+x);return out;
    }
    auto emit=[&](U v){if(out.size()==cap)throw od8::Resource{};out.push_back(v);};
    std::size_t a=0,b=0;
    while(a<s.size()&&b<end){U l=s[a],r=s[b]+x;if(l<=r){emit(l);++a;if(l==r)++b;}else{emit(r);++b;}}
    if(s.size()-a>cap-out.size()||end-b>cap-out.size()-(s.size()-a))throw od8::Resource{};
    out.insert(out.end(),s.begin()+a,s.end());for(;b<end;++b)out.push_back(s[b]+x);return out;
}
inline std::vector<U> bundled_weights(std::span<const U> w){
    std::vector<U> v;for(U x:w)if(x)v.push_back(x);std::sort(v.begin(),v.end());std::vector<U> out;out.reserve(v.size());
    for(std::size_t i=0;i<v.size();){std::size_t j=i+1;while(j<v.size()&&v[j]==v[i])++j;U left=std::min<U>(j-i,MAX/v[i]),k=1;
        while(left){U take=std::min(k,left);out.push_back(take*v[i]);left-=take;if(left)k=std::min(k*2,left);}i=j;}
    return out;
}
struct Dag {std::shared_ptr<od8::Arena> arena;od8::Ref root; bool query(U x)const{return arena->query(root,x);}Count count()const{auto n=arena->count(root);return {static_cast<U>(n),n==(od8::W(1)<<64)};}};
class Portfolio {
    using Rep=std::variant<AP,BlockIndex,Dense,rs::Index,Dag,ProductSet>;
    Rep rep_;
    std::shared_ptr<const std::vector<U>> source_;
    explicit Portfolio(Rep r):rep_(std::move(r)){}
    static Portfolio with_source(Rep r,std::span<const U> w){Portfolio p(std::move(r));p.source_=std::make_shared<const std::vector<U>>(w.begin(),w.end());return p;}
public:
    static Portfolio build(std::span<const U> w,Limits lim={}){
        if(w.size()>lim.max_items)throw od8::Resource{};
        if(auto ap=complete(w))return with_source(*ap,w);
        U g=0,total=0;bool overflow=false;std::size_t n=0;
        for(U x:w)if(x){++n;g=std::gcd(g,x);if(x>MAX-total)overflow=true;else if(!overflow)total+=x;}
        // Dense selection by actual normalized span, not family labels/timing.
        if(!overflow&&g&&total/g<lim.dense_bits)return with_source(Dense::build(w,g,total/g),w);
        // Cardinality upper bound from input count. Favor direct radix lookup for
        // affordable explicit sets and repeated queries; probe compression otherwise.
        bool small=n<64 && (U(1)<<n)<=lim.sparse;
        bool probe_first=!overflow&&(!small||lim.expected_queries<=64);
        if(probe_first)if(auto b=BlockIndex::build(w,lim.block))return with_source(std::move(*b),w);
        if(lim.sparse){try{std::vector<U>s{0};auto bundles=bundled_weights(w);if(overflow)std::sort(bundles.begin(),bundles.end(),std::greater<U>{});for(U x:bundles)s=shift_merge(s,x,lim.sparse);return with_source(rs::Index(std::move(s)),w);}catch(const od8::Resource&){} }
        if(!overflow&&!probe_first)if(auto b=BlockIndex::build(w,lim.block))return with_source(std::move(*b),w);
        auto a=std::make_shared<od8::Arena>(lim.dag_nodes,lim.dag_memo);a->budget(lim.dag_fuel);auto root=a->build({w.begin(),w.end()});return with_source(Dag{std::move(a),root},w);
    }
    static Portfolio from_values(std::vector<U> v){
        validate_values(v);
        if(!v.empty()){U step=v.size()>1?v[1]-v[0]:1;bool ap=true;for(std::size_t i=1;i<v.size();++i)if(v[i]-v[i-1]!=step){ap=false;break;}if(ap)return Portfolio(AP{step,v.back(),v.front()});}
        return Portfolio(rs::Index(std::move(v)));
    }
    std::vector<U> values(std::size_t cap)const{
        auto c=count();if(c.full||c.low>cap)throw AlgebraResource{};
        return std::visit([&](auto const&r)->std::vector<U>{
            using T=std::decay_t<decltype(r)>;
            if constexpr(std::is_same_v<T,rs::Index>)return r.values();
            else if constexpr(std::is_same_v<T,BlockIndex>||std::is_same_v<T,ProductSet>)return r.values(cap);
            else {std::vector<U> v;v.reserve(static_cast<std::size_t>(c.low));
                if constexpr(std::is_same_v<T,AP>){for(U x=r.first;;x+=r.step){v.push_back(x);if(x==r.last)break;}}
                else if constexpr(std::is_same_v<T,Dense>){for(std::size_t i=0;i<r.bits.size();++i){U bits=r.bits[i];while(bits){unsigned b=std::countr_zero(bits);v.push_back((U(i)*64+b)*r.step);bits&=bits-1;}}}
                else {for(U i=0;i<c.low;++i)v.push_back(r.arena->select(r.root,i));std::sort(v.begin(),v.end());}
                return v;}
        },rep_);
    }
    Portfolio append(U weight,Limits lim={})const{
        if(!source_)throw std::invalid_argument("append requires subset-sum provenance");
        if(source_->size()>=lim.max_items)throw od8::Resource{};
        auto w=*source_;w.push_back(weight);
        if(auto r=std::get_if<rs::Index>(&rep_)){try{auto v=shift_merge(r->values(),weight,lim.sparse);return with_source(rs::Index(std::move(v)),w);}catch(const od8::Resource&){} }
        if(auto a=std::get_if<AP>(&rep_)){if(weight%a->step==0&&(weight<=a->last||weight-a->last<=a->step)){U bound=MAX-MAX%a->step;return with_source(AP{a->step,a->last+std::min(weight,bound-a->last)},w);}}
        return build(w,lim);
    }
    std::optional<std::vector<std::size_t>> witness(U target,Limits lim={},std::size_t rebuilds=64)const{
        if(!source_)throw std::invalid_argument("witness requires subset-sum provenance");
        if(!query(target))return std::nullopt;
        std::vector<std::size_t> chosen;
        if(auto b=std::get_if<BlockIndex>(&rep_)){auto m=b->decode(target);if(!m)throw std::logic_error("witness invariant");for(std::size_t i=0;i<source_->size();++i)if((*m>>i)&1)chosen.push_back(i);return chosen;}
        if(std::holds_alternative<AP>(rep_)){std::vector<std::size_t> order(source_->size());std::iota(order.begin(),order.end(),0);std::sort(order.begin(),order.end(),[&](auto a,auto b){return (*source_)[a]>(*source_)[b];});for(auto i:order){U x=(*source_)[i];if(x&&x<=target){target-=x;chosen.push_back(i);}}if(target)throw std::logic_error("AP witness invariant");return chosen;}
        // Exact backward decision over prefixes; explicitly bounded number of rebuilds.
        for(std::size_t n=source_->size();n&&target;--n){if(!rebuilds)throw od8::Resource{};--rebuilds;auto prefix=std::span<const U>(*source_).first(n-1);if(build(prefix,lim).query(target))continue;U x=(*source_)[n-1];if(x>target)throw std::logic_error("witness invariant");target-=x;chosen.push_back(n-1);}
        if(target)throw std::logic_error("witness invariant");return chosen;
    }
    std::optional<std::pair<U,U>> split(const Portfolio& b,U target,std::size_t cap=262144)const{
        if(auto a=std::get_if<AP>(&rep_))if(auto r=std::get_if<AP>(&b.rep_))if(a->step==r->step){
            if(a->first>target||r->first>target-a->first)return std::nullopt;U delta=target-a->first-r->first;if(delta%a->step)return std::nullopt;U x=std::min(delta,a->last-a->first);if(delta-x>r->last-r->first)return std::nullopt;return std::pair<U,U>{a->first+x,r->first+(delta-x)};}
        auto ca=count(),cb=b.count();bool reverse=ca.full||(!cb.full&&cb.low<ca.low);auto& small=reverse?b:*this;auto& large=reverse?*this:b;
        for(U x:small.values(cap))if(x<=target&&large.query(target-x))return reverse?std::pair<U,U>{target-x,x}:std::pair<U,U>{x,target-x};return std::nullopt;
    }
    // Wire format: ASCXSN01, kind (recipe=1, explicit=2), count, little-endian uint64 values.
    std::vector<std::uint8_t> snapshot(std::size_t cap=262144)const{
        if(!source_){
            if(auto d=std::get_if<Dag>(&rep_))return d->arena->snapshot(d->root,cap);
            if(auto p=std::get_if<ProductSet>(&rep_)){od8::Arena a;auto r=p->graph(a);return a.snapshot(r,cap);}
            if(auto a=std::get_if<AP>(&rep_)){std::vector<std::uint8_t> out{'A','S','C','X','A','P','0','1'};for(U x:{a->step,a->first,a->last})for(unsigned i=0;i<8;++i)out.push_back(static_cast<std::uint8_t>(x>>(8*i)));return out;}
        }
        auto v=source_?*source_:values(cap);if(v.size()>cap)throw AlgebraResource{};
        if(v.size()>(std::numeric_limits<std::size_t>::max()-24)/8)throw AlgebraResource{};
        std::vector<std::uint8_t> out{'A','S','C','X','S','N','0','1'};out.reserve(24+8*v.size());auto put=[&](U x){for(unsigned i=0;i<8;++i)out.push_back(static_cast<std::uint8_t>(x>>(8*i)));};put(source_?1:2);put(v.size());for(U x:v)put(x);return out;
    }
    static Portfolio restore(std::span<const std::uint8_t> bytes,Limits lim={},std::size_t cap=262144){
        const std::array<std::uint8_t,8> graphmagic{'A','S','C','X','D','G','0','1'},apmagic{'A','S','C','X','A','P','0','1'};
        if(bytes.size()>=8&&std::equal(graphmagic.begin(),graphmagic.end(),bytes.begin())){auto a=std::make_shared<od8::Arena>(lim.dag_nodes,lim.dag_memo);a->budget(lim.dag_fuel);auto root=a->restore(bytes,cap);return Portfolio(Dag{std::move(a),root});}
        if(bytes.size()>=8&&std::equal(apmagic.begin(),apmagic.end(),bytes.begin())){if(bytes.size()!=32)throw std::invalid_argument("AP snapshot length");auto get=[&](std::size_t pos){U x=0;for(unsigned i=0;i<8;++i)x|=U(bytes[pos+i])<<(8*i);return x;};U step=get(8),first=get(16),last=get(24);if(!step||first>last||(last-first)%step)throw std::invalid_argument("AP snapshot invariant");return Portfolio(AP{step,last,first});}
        const std::array<std::uint8_t,8> magic{'A','S','C','X','S','N','0','1'};if(bytes.size()<24||!std::equal(magic.begin(),magic.end(),bytes.begin()))throw std::invalid_argument("snapshot header");
        auto get=[&](std::size_t pos){U x=0;for(unsigned i=0;i<8;++i)x|=U(bytes[pos+i])<<(8*i);return x;};U kind=get(8),n=get(16);if((kind!=1&&kind!=2)||n>cap||n>(bytes.size()-24)/8||24+8*n!=bytes.size())throw std::invalid_argument("snapshot length or kind");std::vector<U> v;v.reserve(static_cast<std::size_t>(n));for(std::size_t i=0;i<n;++i)v.push_back(get(24+8*i));return kind==1?build(v,lim):from_values(std::move(v));
    }
    static Portfolio compose(const Portfolio&a,const Portfolio&b,Op op,AlgebraLimits lim={}){
        if(op!=Op::unite&&op!=Op::intersect&&op!=Op::difference&&op!=Op::minkowski)throw std::invalid_argument("unknown operation");
        if(auto x=std::get_if<AP>(&a.rep_))if(auto y=std::get_if<AP>(&b.rep_)){
            if(op==Op::minkowski&&x->step==y->step){if(x->first>MAX-y->first)return from_values({});U first=x->first+y->first,span=MAX-first;U left=x->last-x->first,right=y->last-y->first;U bound=left>span?span:left+std::min(right,span-left);return Portfolio(AP{x->step,first+(bound/x->step)*x->step,first});}
        }
        if(auto x=std::get_if<Dense>(&a.rep_))if(auto y=std::get_if<Dense>(&b.rep_)){
            if(x->step==y->step&&op!=Op::minkowski){
                std::size_t n=op==Op::unite?std::max(x->bits.size(),y->bits.size()):op==Op::intersect?std::min(x->bits.size(),y->bits.size()):x->bits.size();
                if(n>lim.pair_visits)throw AlgebraResource{};
                Dense z{x->step,std::vector<U>(n),0};for(std::size_t i=0;i<n;++i){U l=i<x->bits.size()?x->bits[i]:0,r=i<y->bits.size()?y->bits[i]:0;z.bits[i]=op==Op::unite?l|r:op==Op::intersect?l&r:l&~r;z.count_+=std::popcount(z.bits[i]);}
                return Portfolio(std::move(z));
            }
        }
        auto ca=a.count(),cb=b.count();bool large=ca.full||cb.full||ca.low>lim.output||cb.low>lim.output;
        // Preserve the R7 fast AP/dense paths. A common block basis can avoid
        // numeric DAG construction entirely for large correlated operands.
        ProductLimits pl{std::min<std::size_t>(4096,lim.pair_visits),lim.pair_visits};
        auto product_op=[&](const ProductSet& x,const ProductSet& y)->Portfolio{
            if(op==Op::unite)return Portfolio(x.unite(y,pl));if(op==Op::intersect)return Portfolio(x.intersection(y,pl));if(op==Op::difference)return Portfolio(x.difference(y,pl));return Portfolio(x.minkowski(y,pl));};
        try{
            if(auto x=std::get_if<ProductSet>(&a.rep_))if(auto y=std::get_if<ProductSet>(&b.rep_))if(x->same_basis(*y))return product_op(*x,*y);
            if(large&&a.source_&&b.source_&&a.source_->size()<=64&&b.source_->size()<=64-a.source_->size()){
                auto w=*a.source_;w.insert(w.end(),b.source_->begin(),b.source_->end());
                if(auto basis=BlockIndex::build(w)){bool eligible=true;for(std::size_t d=0;d<basis->blocks();++d)if(basis->local_size(d)>64){eligible=false;break;}
                    if(eligible){auto shared=std::make_shared<const BlockIndex>(std::move(*basis));auto n=a.source_->size();U left=n==64?MAX:(U(1)<<n)-1;auto total=w.size();U all=total==64?MAX:(U(1)<<total)-1;auto x=ProductSet::from_weights(shared,left,pl),y=ProductSet::from_weights(shared,all&~left,pl);return product_op(x,y);}
                }
            }
        }catch(const ProductFallback&){}catch(const ProductResource&){}
        if(op==Op::minkowski&&large&&a.source_&&b.source_){auto w=*a.source_;w.insert(w.end(),b.source_->begin(),b.source_->end());return build(w);}
        if(large||std::holds_alternative<Dag>(a.rep_)||std::holds_alternative<Dag>(b.rep_)||std::holds_alternative<ProductSet>(a.rep_)||std::holds_alternative<ProductSet>(b.rep_)){
            auto arena=std::make_shared<od8::Arena>();arena->budget(100000000);
            auto convert=[&](const Portfolio& p){
                if(auto d=std::get_if<Dag>(&p.rep_))return arena->import(*d->arena,d->root);
                if(auto product=std::get_if<ProductSet>(&p.rep_))return product->graph(*arena);
                if(auto ap=std::get_if<AP>(&p.rep_)){std::vector<U>w;U left=(ap->last-ap->first)/ap->step,k=1;while(left){U take=std::min(k,left);w.push_back(take*ap->step);left-=take;if(left)k=std::min(k*2,left);}return arena->translate(arena->build(w),ap->first);}
                if(p.source_)return arena->build(*p.source_);
                return arena->from_values(p.values(lim.output));
            };
            auto x=convert(a),y=convert(b);return Portfolio(Dag{arena,arena->compose(x,y,static_cast<unsigned>(op))});
        }
        auto left=a.values(lim.output),right=b.values(lim.output);
        return from_values(op==Op::minkowski?sumset_dispatch(left,right,lim):algebra(left,right,op,lim));
    }
    const char* kind()const{static constexpr const char* names[]={"ap","block","dense","sparse","dag","product"};return names[rep_.index()];}
    bool query(U x)const{return std::visit([&](auto const&r){return r.query(x);},rep_);}
    std::size_t count_matches(std::span<const U> targets)const{return std::visit([&](auto const&r){std::size_t hits=0;for(U x:targets)hits+=r.query(x);return hits;},rep_);}
    void query_batch(std::span<const U> targets,std::span<std::uint8_t> output)const{if(output.size()!=targets.size())throw std::invalid_argument("batch length");std::visit([&](auto const&r){for(std::size_t i=0;i<targets.size();++i)output[i]=r.query(targets[i]);},rep_);}
    Count count()const{return std::visit([](auto const&r)->Count{if constexpr(std::is_same_v<std::decay_t<decltype(r)>,rs::Index>)return {static_cast<U>(r.values().size()),false};else return r.count();},rep_);}
};
}
