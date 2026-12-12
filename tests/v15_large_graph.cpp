#include "asc/diagram.hpp"
#include <vector>
#include <unordered_map>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace asc;
using Id=std::uint32_t;
struct Node {unsigned lev;Id lo,hi;};
void req(bool p,const char* why){if(!p){std::cerr<<"FAIL "<<why<<'\n';std::exit(1);}}
int main(){
    // Independent canonical LSB-first trie construction, not ASC's
    // reachability or interning code. The resulting arbitrary exact set
    // deliberately requires node IDs above the old 18-bit ceiling.
    std::mt19937_64 rng(132026);std::vector<U> v(20000);
    for(auto& x:v)x=rng()|1; // exclude zero, use nonzero snapshot tag
    std::vector<U> sorted=v;std::sort(sorted.begin(),sorted.end());
    sorted.erase(std::unique(sorted.begin(),sorted.end()),sorted.end());
    std::vector<Node> nodes(2);std::unordered_map<U,Id> ids;
    auto build=[&](auto&& self,auto first,auto last,unsigned lev)->Id{
        if(first==last)return 0;
        if(lev==64)return 1;
        auto mid=std::partition(first,last,[&](U x){return ((x>>lev)&1)==0;});
        Id lo=self(self,first,mid,lev+1),hi=self(self,mid,last,lev+1);
        if(lo==hi)return lo;
        req(nodes.size()<max_symbolic_nodes,"independent node bound");
        U key=(U(lev)<<56)|(U(lo)<<28)|hi;
        if(auto it=ids.find(key);it!=ids.end())return it->second;
        Id i=static_cast<Id>(nodes.size());nodes.push_back({lev,lo,hi});ids.emplace(key,i);return i;
    };
    Id root=build(build,v.begin(),v.end(),0);
    req(nodes.size()>524288,"must cross old node ceiling");
    std::vector<std::byte> bytes(24+24*(nodes.size()-2));
    auto put=[&](U p,U x){for(unsigned j=0;j<8;++j)bytes[p+j]=std::byte((x>>(8*j))&255);};
    put(0,0x32444442435341ULL);put(8,nodes.size());put(16,root);
    for(U i=2;i<nodes.size();++i){U p=24+24*(i-2);put(p,nodes[i].lev);put(p+8,nodes[i].lo);put(p+16,nodes[i].hi);}
    constexpr U cap=256ULL<<20;
    DecisionIndex old(cap,{4096,524288});req(!old.restore_trusted_snapshot(bytes)&&old.limit_reason()==LimitReason::node_limit,"default node ceiling");
    DecisionIndex high(cap,{4096,1ULL<<22});req(high.restore_trusted_snapshot(bytes),"greater than 19-bit ceiling");
    req(high.nodes()==nodes.size()-2&&high.peak_heap()<=cap,"node and heap accounting");
    U count=0;bool full=false;req(high.cardinality(count,full)&&!full&&count==sorted.size(),"independent cardinality");
    for(U x:sorted)req(high.query(x)==Answer::yes,"high ID positive");
    for(unsigned i=0;i<10000;++i){U x=rng();req(high.query(x)==(std::binary_search(sorted.begin(),sorted.end(),x)?Answer::yes:Answer::no),"high ID oracle");}
    DecisionIndex zero(cap);req(zero.build({}),"zero set");
    for(unsigned i=0;i<50;++i){U l=0,r=0,t=sorted[i];req(DecisionIndex::split_sum(high,zero,t,l,r)==Answer::yes&&l==t&&r==0,"high ID split");}
    DecisionIndex composed(cap,{4096,1ULL<<22});
    req(composed.compose(high,zero,SetOp::minkowski,200000000),"wide-key Minkowski");
    req(composed.equivalent(high)==Answer::yes,"wide-key composition semantic identity");
    U l=0,r=0;LimitReason why=LimitReason::none;
    req(DecisionIndex::split_sum(high,zero,sorted[0],l,r,0,&why)==Answer::resource&&why==LimitReason::fuel,"split fuel diagnosis");
    std::cout<<"wide_key_minkowski=PASS composition_peak="<<composed.peak_heap()<<'\n';
    std::cout<<"nonterminal_nodes="<<high.nodes()<<" membership_checks="<<sorted.size()+10000
             <<" split_checks=50 peak_heap="<<high.peak_heap()<<" mismatches=0\n";
}
