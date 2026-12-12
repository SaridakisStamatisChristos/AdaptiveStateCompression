#pragma once
#include "block_index.hpp"
#include <queue>
namespace ascx {
// Preconditions: operands sorted and unique. Output cap and pair-visit cap are independent.
struct AlgebraLimits { std::size_t output=262144, pair_visits=4000000; };
struct AlgebraResource : std::runtime_error { AlgebraResource():std::runtime_error("algebra resource limit"){} };
enum class Op { unite, intersect, difference, minkowski };
inline void validate_values(std::span<const U> v) {
    if(!std::is_sorted(v.begin(),v.end())||std::adjacent_find(v.begin(),v.end())!=v.end())throw std::invalid_argument("expected sorted unique values");
}
inline std::vector<U> algebra(std::span<const U> a,std::span<const U> b,Op op,AlgebraLimits lim={}) {
    validate_values(a);validate_values(b);
    std::vector<U> r;
    auto emit=[&](U x){if(!r.empty()&&r.back()==x)return;if(r.size()==lim.output)throw AlgebraResource{};r.push_back(x);};
    if(op!=Op::minkowski){
        if(op!=Op::unite&&op!=Op::intersect&&op!=Op::difference)throw std::invalid_argument("unknown operation");
        std::size_t i=0,j=0;
        while(i<a.size()||j<b.size()){
            if(j==b.size()||(i<a.size()&&a[i]<b[j])){if(op!=Op::intersect)emit(a[i]);++i;}
            else if(i==a.size()||b[j]<a[i]){if(op==Op::unite)emit(b[j]);++j;}
            else{if(op!=Op::difference)emit(a[i]);++i;++j;}
        }
        return r;
    }
    if(a.empty()||b.empty())return r;
    if(a.size()>b.size())std::swap(a,b);
    struct Item{U value;std::size_t i,j;};
    auto cmp=[](Item x,Item y){return x.value>y.value;};
    std::priority_queue<Item,std::vector<Item>,decltype(cmp)> q(cmp);
    // Each row is sorted, clipped at UINT64_MAX; no invalid additions occur.
    for(std::size_t i=0;i<a.size()&&a[i]<=MAX-b[0];++i){if(!lim.pair_visits)throw AlgebraResource{};--lim.pair_visits;q.push({a[i]+b[0],i,0});}
    while(!q.empty()){
        auto x=q.top();q.pop();emit(x.value);
        if(++x.j<b.size()&&a[x.i]<=MAX-b[x.j]){if(!lim.pair_visits)throw AlgebraResource{};--lim.pair_visits;x.value=a[x.i]+b[x.j];q.push(x);}
    }
    return r;
}
}
