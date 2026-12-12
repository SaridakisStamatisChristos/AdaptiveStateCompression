#pragma once
namespace asc {
// Canonical LSB-first ROBDD for exact uint64 subset-sum membership.
// Terminals 0/1 reject/accept all remaining bit assignments. Shift is a
// ripple-carry transducer; overflow is rejected at bit 64, never wrapped.
enum class SetOp {
    unite, intersect, difference, minkowski
};
namespace detail {
    inline constexpr bool valid_set_op(SetOp op) noexcept {
        return op==SetOp::unite||op==SetOp::intersect||op==SetOp::difference||op==SetOp::minkowski;
    }
    inline U symbolic_hash(U x) noexcept {
        x^=x>>30;
        x*=0xbf58476d1ce4e5b9ULL;
        x^=x>>27;
        x*=0x94d049bb133111ebULL;
        return x^(x>>31);
    }
    // 0..45: legacy pair encoding. Bit 62 selects the extended encoding.
    // Bit 63 is reserved for Minkowski memo entries (Boolean apply has neither).
    // The domains are disjoint, and the level/carry fit in the low eight bits.
    inline constexpr U pair_state_key(U a,U b,unsigned lev,unsigned carry) noexcept {
        U state=(U(lev)<<1)|carry;
        if((a|b)<(U(1)<<19))return (a<<27)|(b<<8)|state;
        return (U(1)<<62)|(a<<35)|(b<<8)|state;
    }
    // Fixed-order Boolean kernel. Owners supply identical node/epoch semantics;
    // memory allocation, interning and lifetime policy remain owner-specific.
    struct SymbolicKernel {
        template<class G> static typename G::Id apply(G& graph,typename G::Id lhs,
            typename G::Id rhs,
            SetOp op) {
            using Id=typename G::Id;
            graph.spend();
            if(op==SetOp::unite){
                if(lhs==1||rhs==1)return 1;
                if(!lhs||lhs==rhs)return rhs;
                if(!rhs)return lhs;
            }
            else if(op==SetOp::intersect){
                if(!lhs||!rhs)return 0;
                if(lhs==1||lhs==rhs)return rhs;
                if(rhs==1)return lhs;
            }
            else {
                if(!lhs||rhs==1||lhs==rhs)return 0;
                if(!rhs)return lhs;
            }
            if(op!=SetOp::difference&&lhs>rhs)std::swap(lhs,rhs);
            U key=(U(lhs)<<32)|rhs,slot=graph.hash(key)&(graph.memo_.capacity-1);
            if(graph.memo_[slot].epoch==graph.epoch_&&graph.memo_[slot].key
                ==key)return graph.memo_[slot].value;
            unsigned level=std::min(graph.level(lhs),graph.level(rhs));
            Id low=apply(graph,graph.child(lhs,0,level),graph.child(rhs,0,level),op),
                high=apply(graph,graph.child(lhs,1,level),
                graph.child(rhs,1,level),op);
            Id result=graph.intern(level,low,high);
            graph.memo_[slot]={key,result,graph.epoch_};
            return result;
        }
        template<class G> static typename G::Id sum(G& graph,typename G::Id lhs,typename G::Id rhs,
            unsigned level,unsigned carry) {
            using Id=typename G::Id;
            graph.spend();
            if(!lhs||!rhs)return 0;
            if(level==64)return carry?0:1;
            if(lhs>rhs)std::swap(lhs,rhs);
            U key=(U(1)<<63)|pair_state_key(lhs,rhs,level,carry);
            U slot=graph.hash(key)&(graph.memo_.capacity-1);
            if(graph.memo_[slot].epoch==graph.epoch_&&graph.memo_[slot].key
                ==key)return graph.memo_[slot].value;
            Id children[2]={0,0};
            for(unsigned lhs_bit=0;lhs_bit<2;++lhs_bit)for(unsigned rhs_bit=0;rhs_bit<2;++rhs_bit){
                unsigned sum_bits=lhs_bit+rhs_bit+carry;
                Id result=sum(graph,graph.child(lhs,lhs_bit,level),graph.child(rhs,rhs_bit,level),
                    level+1,sum_bits>>1);
                children[sum_bits&1]=apply(graph,children[sum_bits&1],result,SetOp::unite);
            }
            Id result=graph.intern(level,children[0],children[1]);
            graph.memo_[slot]={key,result,graph.epoch_};
            return result;
        }
        template<class G> static typename G::Id shift(G& graph,typename G::Id id,unsigned level,
            unsigned carry,U weight) {
            using Id=typename G::Id;
            graph.spend();
            if(!id)return 0;
            if(level==64)return carry?0:id;
            U key=(U(id)<<7)|(U(level)<<1)|carry,slot=graph.hash(key)&(graph.memo_.capacity-1);
            if(graph.memo_[slot].epoch==graph.epoch_&&graph.memo_[slot].key
                ==key)return graph.memo_[slot].value;
            unsigned weight_bit=unsigned((weight>>level)&1),input_zero=weight_bit^carry,
                input_one=input_zero^1;
            Id low=shift(graph,graph.child(id,input_zero,level),level+1,
                (input_zero+weight_bit+carry)>>1,weight);
            Id high=shift(graph,graph.child(id,input_one,level),level+1,
                (input_one+weight_bit+carry)>>1,weight);
            Id result=graph.intern(level,low,high);
            graph.memo_[slot]={key,result,graph.epoch_};
            return result;
        }
    };
}
// namespace detail

}
