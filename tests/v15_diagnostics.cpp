#include <asc/asc.hpp>
#include <iostream>
#include <vector>
#include <cstdlib>
using namespace asc;
static unsigned checks=0;
static void req(bool ok,const char* why){++checks;if(!ok){std::cerr<<"FAIL "<<why<<'\n';std::exit(1);}}
int main(){
    constexpr U cap=64ULL<<20;
    SymbolicLimits big{4096,1ULL<<22};
    DecisionIndex d(cap,big);
    req(d.symbolic_limits().effective_max_nodes()==(1ULL<<22),"no legacy clamp");
    SymbolicLimits oversized{4096,~U(0)};
    DecisionIndex high(cap,oversized);
    req(high.symbolic_limits().node_limit_clamped()&&high.symbolic_limits().effective_max_nodes()==max_symbolic_nodes,"explicit clamp");
    req(high.build({})&&high.limit_reason()==LimitReason::none,"clamp not a failure");
    OrderedDecisionIndex ordered(cap,~U(0));req(ordered.node_limit_clamped(),"ordered clamp");
    KnowledgeStore::Config cfg;cfg.symbolic.max_items=2;
    KnowledgeStore s(cap,cfg);std::array<U,3> a{1,2,3};std::array<U,2> b{2,4};
    req(s.ready(),"store ready");req(!s.contains(s.compile(a))&&s.limit_reason()==LimitReason::item_limit,"store item reason");
    auto h=s.compile(b);req(s.contains(h)&&s.limit_reason()==LimitReason::none,"store clear reason");
    req(!s.contains(s.compose(h,h,SetOp::minkowski,0))&&s.limit_reason()==LimitReason::fuel,"store fuel");
    req(s.contains(s.compile(b,0))&&s.limit_reason()==LimitReason::none,"cache clears reason");
    KnowledgeStore small(0);req(!small.ready()&&small.limit_reason()==LimitReason::memory,"store constructor memory");
    cfg.nodes=max_symbolic_nodes+1;KnowledgeStore bad(cap,cfg);
    req(!bad.ready()&&bad.limit_reason()==LimitReason::node_limit,"store node config rejected");
    DecisionIndex export_small(0);req(!s.export_graph(h,export_small)&&export_small.limit_reason()==LimitReason::memory,"export memory");
    WitnessIndex w(cap,{2,262144});req(!w.build(a)&&w.limit_reason()==LimitReason::item_limit,"witness item limit");
    WitnessIndex ws(0);req(!ws.build(b)&&ws.limit_reason()==LimitReason::memory,"witness memory");
    req(w.build(b)&&w.limit_reason()==LimitReason::none,"witness clears reason");
    WitnessIndex tree(cap);std::vector<U> many(16,2);req(tree.build(many),"witness tree");
    std::vector<std::uint8_t> mask(many.size(),9);LimitReason why=LimitReason::none;
    req(tree.witness(16,mask,0,&why)==Answer::resource&&why==LimitReason::fuel,"witness split fuel");
    req(std::all_of(mask.begin(),mask.end(),[](auto x){return x==0;}),"failed witness clear");
    req(tree.witness(16,mask,1000000,&why)==Answer::yes&&why==LimitReason::none,"witness reason clears");
    HybridIndex hy(cap,{2,262144});req(!hy.build(a)&&hy.limit_reason()==LimitReason::item_limit,"hybrid item limit");
    HybridIndex hm(0);req(!hm.build(b)&&hm.limit_reason()==LimitReason::memory,"hybrid memory");
    std::array<U,2> gap{1,64};req(hy.build(gap)&&hy.limit_reason()==LimitReason::none,"hybrid clears reason");
    AdaptiveSet as(cap,{2,262144});req(!as.build(a)&&as.limit_reason()==LimitReason::item_limit,"adaptive item limit");
    AdaptiveSet::Policy p;p.symbolic_fallback=false;p.max_runs=0;
    req(!as.build(b,p)&&as.limit_reason()==LimitReason::work_limit,"adaptive work limit");
    p.max_runs=4096;p.fuel=0;req(!as.build(b,p)&&as.limit_reason()==LimitReason::fuel,"adaptive fuel");
    req(as.build(b)&&as.limit_reason()==LimitReason::none,"adaptive clears reason");
    AdaptiveSet am(0);req(!am.build(b)&&am.limit_reason()==LimitReason::memory,"adaptive memory");
    AdaptiveSet x(cap),y(cap),z(cap);std::array<Run,1> ar{{{0,3}}};
    req(x.from_ranges(ar)&&y.from_ranges(ar),"ranges");p.fuel=1;p.max_pairs=0;
    req(!z.compose(x,y,SetOp::minkowski,p)&&z.limit_reason()==LimitReason::work_limit,"pair policy reason");
    req(z.compose(x,y,SetOp::minkowski)&&z.limit_reason()==LimitReason::none,"compose clears reason");
    // Mixed low and high IDs: old/new domains and distinct state bits never collide.
    std::array<U,8> ids{0,1,(1ULL<<19)-1,1ULL<<19,(1ULL<<19)+1,1ULL<<22,(1ULL<<27)-2,(1ULL<<27)-1};
    std::vector<U> keys;
    for(U a_id:ids)for(U b_id:ids)for(unsigned lev=0;lev<64;++lev)for(unsigned c=0;c<2;++c)
        keys.push_back(detail::pair_state_key(a_id,b_id,lev,c));
    std::sort(keys.begin(),keys.end());req(std::adjacent_find(keys.begin(),keys.end())==keys.end(),"pair key injectivity sample");
    std::cout<<"diagnostic_checks="<<checks<<" key_cases="<<keys.size()<<" mismatches=0\n";
}
