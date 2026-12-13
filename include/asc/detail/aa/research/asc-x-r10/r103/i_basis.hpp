#pragma once
#include "lattice.hpp"
namespace ascx::r103i {
class BlockIndex {
    struct Entry { U key, sum, mask; };
    struct Block { U mask, inputs; unsigned shift; std::vector<Entry> rows; std::vector<std::uint16_t> direct; };
    std::vector<Block> blocks_;
    std::vector<U> weights_;
    U total_=0;
    Count count_{1,false};
public:
    static std::optional<BlockIndex> build(std::span<const U> weights, BlockLimits lim={}) {
        if(weights.size()>64 || !lim.entries) return std::nullopt;
        struct Weight { U value, bit; unsigned valuation; };
        std::vector<Weight> w;
        BlockIndex result;
        result.weights_.assign(weights.begin(),weights.end());
        U block_inputs=0;unsigned first_valuation=0;
        for(std::size_t i=0;i<weights.size();++i) if(U v=weights[i]) {
            if(v>MAX-result.total_) return std::nullopt;
            result.total_+=v; w.push_back({v,U(1)<<i,static_cast<unsigned>(std::countr_zero(v))});
        }
        std::stable_sort(w.begin(),w.end(),[](auto a,auto b){return a.valuation<b.valuation;});
        std::vector<Entry> sums{{0,0,0}};
        for(std::size_t j=0;j<w.size();++j) {
            auto [v,bit,valuation]=w[j]; if(!block_inputs)first_valuation=valuation;block_inputs|=bit;
            // Every sum and its translate are sorted. Deduplicate numeric sums.
            if(sums.size()>lim.work/2) return std::nullopt;
            lim.work-=2*sums.size();
            std::vector<Entry> next;
            next.reserve(sums.size());
            std::size_t a=0,b=0;
            while(a<sums.size()||b<sums.size()) {
                bool left=b==sums.size()||(a<sums.size()&&sums[a].sum<=sums[b].sum+v);
                Entry x=left?sums[a++]:sums[b++];
                if(!left){x.sum+=v; x.mask|=bit;}
                if(next.empty()||next.back().sum!=x.sum) {
                    if(next.size()==lim.entries) return std::nullopt;
                    next.push_back(x);
                }
            }
            sums.swap(next);
            unsigned boundary=j+1==w.size()?64:w[j+1].valuation;
            if(j+1<w.size() && boundary==w[j].valuation) continue;
            U mask=boundary==64?MAX:(U(1)<<boundary)-1;
            // Charge a conservative logical comparison budget for sorting.
            std::size_t factor=2*std::bit_width(sums.size())+1;
            if(sums.size()>lim.work/factor) return std::nullopt;
            lim.work-=sums.size()*factor;
            auto rows=sums;
            for(auto& x:rows) x.key=x.sum&mask;
            std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a.key<b.key;});
            if(std::adjacent_find(rows.begin(),rows.end(),[](auto a,auto b){return a.key==b.key;})!=rows.end()) continue;
            result.count_=multiply(result.count_,static_cast<U>(rows.size()));
            std::vector<std::uint16_t> direct;
            U last=rows.back().key>>first_valuation;
            if(last<4096&&last+1<=rows.size()*8&&rows.size()<65535&&last+1<=lim.work){
                lim.work-=static_cast<std::size_t>(last+1);direct.resize(static_cast<std::size_t>(last+1));
                for(std::size_t i=0;i<rows.size();++i)direct[rows[i].key>>first_valuation]=static_cast<std::uint16_t>(i+1);
            }
            result.blocks_.push_back({mask,block_inputs,first_valuation,std::move(rows),std::move(direct)});
            block_inputs=0;
            sums={{0,0,0}};
        }
        return result;
    }
    std::optional<U> decode(U target,std::array<std::size_t,64>* coordinates=nullptr) const {
        if(target>total_) return std::nullopt;
        U witness=0;std::size_t dimension=0;
        for(const auto& block:blocks_) {
            U key=target&block.mask;
            std::size_t index;
            if(!block.direct.empty()){
                U digit=key>>block.shift;if(digit>=block.direct.size()||!block.direct[digit])return std::nullopt;index=block.direct[digit]-1;
            }else{
                auto i=std::lower_bound(block.rows.begin(),block.rows.end(),key,[](auto x,U k){return x.key<k;});
                if(i==block.rows.end())return std::nullopt;index=static_cast<std::size_t>(i-block.rows.begin());
            }
            const auto& row=block.rows[index];if(row.key!=key||row.sum>target)return std::nullopt;
            if(coordinates)(*coordinates)[dimension]=index;
            ++dimension;target-=row.sum; witness|=row.mask;
        }
        if(target) return std::nullopt;
        return witness;
    }
    template<class Predicate> bool decode_if(U target,Predicate accept) const {
        if(target>total_) return false;
        std::size_t dimension=0;
        for(const auto& block:blocks_) {
            U key=target&block.mask;
            std::size_t index;
            if(!block.direct.empty()){
                U digit=key>>block.shift;if(digit>=block.direct.size()||!block.direct[digit])return false;index=block.direct[digit]-1;
            }else{
                auto i=std::lower_bound(block.rows.begin(),block.rows.end(),key,[](auto x,U k){return x.key<k;});
                if(i==block.rows.end())return false;index=static_cast<std::size_t>(i-block.rows.begin());
            }
            const auto& row=block.rows[index];if(row.key!=key||row.sum>target)return false;
            if(!accept(dimension,index))return false;
            ++dimension;target-=row.sum;
        }
        if(target) return false;
        return true;
    }
    std::vector<U> values(std::size_t cap) const {
        if(count_.full||count_.low>cap)throw std::length_error("materialization limit");
        std::vector<U> out{0};
        for(const auto& block:blocks_){std::vector<U> next;next.reserve(out.size()*block.rows.size());for(U x:out)for(auto e:block.rows)next.push_back(x+e.sum);out.swap(next);}
        std::sort(out.begin(),out.end());return out;
    }
    std::size_t local_size(std::size_t b)const{return blocks_.at(b).rows.size();}
    U local_value(std::size_t b,std::size_t k)const{return blocks_.at(b).rows.at(k).sum;}
    std::optional<std::size_t> local_index(std::size_t b,U x)const{
        const auto& block=blocks_.at(b);U key=x&block.mask;
        auto i=std::lower_bound(block.rows.begin(),block.rows.end(),key,[](auto e,U k){return e.key<k;});
        if(i==block.rows.end()||i->sum!=x)return std::nullopt;
        return static_cast<std::size_t>(i-block.rows.begin());
    }
    U local_choices(std::size_t b,U allowed)const{
        const auto& block=blocks_.at(b);if(block.rows.size()>64)throw std::length_error("local choice limit");
        std::vector<U> vals{0};U inputs=block.inputs&allowed;
        while(inputs){unsigned bit=std::countr_zero(inputs);inputs&=inputs-1;U x=weights_[bit];auto next=vals;for(U y:vals)next.push_back(y+x);std::sort(next.begin(),next.end());next.erase(std::unique(next.begin(),next.end()),next.end());vals.swap(next);}
        U choices=0;for(U x:vals){auto index=local_index(b,x);if(!index)throw std::logic_error("local certificate invariant");choices|=U(1)<<*index;}return choices;
    }
    bool query(U target) const { return decode(target).has_value(); }
    Count count() const { return count_; }
    U total() const { return total_; }
    std::size_t blocks() const { return blocks_.size(); }
    std::size_t entries() const { std::size_t n=0; for(auto& b:blocks_)n+=b.rows.size(); return n; }
};
}
