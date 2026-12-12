#include <asc/diagram.hpp>
#include <iostream>
#include <random>
#include <set>
#include <vector>
using namespace asc;
int main(){
    // Independently decode both memo key layouts across their entire supported domains.
    std::mt19937_64 rng(0x5631354b4559ULL);
    constexpr U small_mask=(U(1)<<19)-1,large_mask=(U(1)<<27)-1;
    constexpr U marker=U(1)<<62;
    for(unsigned i=0;i<2000000;++i){
        U a=rng()&(i%2?small_mask:large_mask),b=rng()&(i%2?small_mask:large_mask);
        unsigned level=static_cast<unsigned>(rng()%65),carry=static_cast<unsigned>(rng()&1);
        U key=detail::pair_state_key(a,b,level,carry);
        bool extended=(a|b)>small_mask;
        U mask=extended?large_mask:small_mask;
        if(bool(key&marker)!=extended||(key>>63)||((key>>(extended?35:27))&mask)!=a||
           ((key>>8)&mask)!=b||((key>>1)&127)!=level||(key&1)!=carry)return 1;
    }
    U checks=0,builds=0;
    for(unsigned trial=0;trial<120;++trial){
        std::vector<U> weights;
        for(unsigned j=0,n=static_cast<unsigned>(rng()%14);j<n;++j)
            weights.push_back(trial%2?rng()%100:rng());
        std::set<U> reachable{0};
        for(U weight:weights){
            std::vector<U> additions;
            for(U x:reachable)if(weight<=~U(0)-x)additions.push_back(x+weight);
            reachable.insert(additions.begin(),additions.end());
        }
        constexpr U cap=8ULL<<20;
        WitnessIndex index(cap);
        if(!index.build(weights)){
            if(index.limit_reason()==LimitReason::none)return 2;
            continue;
        }
        ++builds;
        std::vector<std::uint8_t> selected(weights.size());
        for(unsigned q=0;q<32;++q){
            U target=q%2?rng():*std::next(reachable.begin(),
                static_cast<std::ptrdiff_t>(rng()%reachable.size()));
            bool expected=reachable.contains(target);
            if(index.query(target)!=(expected?Answer::yes:Answer::no))return 3;
            LimitReason reason=LimitReason::none;
            auto result=index.witness(target,selected,1000000,&reason);
            if(result!=Answer::resource&&(result==Answer::yes)!=expected)return 4;
            U sum=0;
            for(std::size_t j=0;j<weights.size();++j){
                if(selected[j]>1)return 5;
                if(selected[j]){if(weights[j]>~U(0)-sum)return 6;sum+=weights[j];}
            }
            if((result==Answer::yes&&sum!=target)||(result!=Answer::yes&&sum))return 7;
            if(result==Answer::resource&&reason==LimitReason::none)return 8;
            if(index.peak_heap()>cap)return 9;
            ++checks;
        }
    }
    if(!builds)return 10;
    std::cout<<"memo_key_roundtrips=2000000 witness_builds="<<builds
             <<" witness_checks="<<checks<<" mismatches=0\n";
}
