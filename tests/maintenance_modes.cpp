#include <asc/asc.hpp>
#define asc asc15_reference
#include "reference/v15.hpp"
#undef asc
#include <iostream>
#include <random>
#include <set>
#include <vector>
using asc::U;
using asc::ExecutionMode;
using asc::Answer;
static constexpr std::array<asc::Mode,29> mode_names={
    "auto","trained","noshift","threshold","dense","runs","sparse","local","direct",
    "static","basic","nooffset","noband","full","credit","free","nomargin","predict",
    "mitm","blocks","grow","quarter","ntt","dag","bdd","compile","super","adaptive","schedule"
};
static_assert(sizeof(asc::Stats)==sizeof(asc15_reference::Stats));
static_assert(alignof(asc::Stats)==alignof(asc15_reference::Stats));
static_assert(std::is_aggregate_v<asc::Stats>);
static_assert(asc::parse_mode("auto")==ExecutionMode::auto_);
static_assert(asc::parse_mode("typo")==ExecutionMode::invalid);
static_assert(asc::mode_name(ExecutionMode::static_)=="static");
static bool same_counters(const asc::Stats& candidate,const asc15_reference::Stats& baseline){
    return candidate.live==baseline.live
        && candidate.peak==baseline.peak
        && candidate.steps==baseline.steps
        && candidate.switches==baseline.switches
        && candidate.controller==baseline.controller
        && candidate.conversion==baseline.conversion
        && candidate.pre==baseline.pre
        && candidate.absorbed==baseline.absorbed
        && candidate.offsets==baseline.offsets
        && candidate.span==baseline.span
        && candidate.reduced==baseline.reduced
        && candidate.retries==baseline.retries
        && candidate.count_certificates==baseline.count_certificates
        && candidate.congruence_peels==baseline.congruence_peels
        && candidate.congruence_rejections==baseline.congruence_rejections
        && candidate.radix_compressions==baseline.radix_compressions
        && candidate.radix_rejections==baseline.radix_rejections
        && candidate.duplicate_items==baseline.duplicate_items
        && candidate.forced_items==baseline.forced_items
        && candidate.residue_rejections==baseline.residue_rejections
        && candidate.sorted_mitm==baseline.sorted_mitm
        && candidate.affine_compressions==baseline.affine_compressions
        && candidate.affine_rejections==baseline.affine_rejections
        && candidate.modular_forced==baseline.modular_forced
        && candidate.modular_rejections==baseline.modular_rejections
        && candidate.cardinality_certificates==baseline.cardinality_certificates
        && candidate.recursive_passes==baseline.recursive_passes
        && candidate.bounded_nodes==baseline.bounded_nodes
        && candidate.bounded_certificates==baseline.bounded_certificates
        && candidate.quarter_calls==baseline.quarter_calls
        && candidate.quarter_pops==baseline.quarter_pops
        && candidate.join_certificates==baseline.join_certificates
        && candidate.join_steps==baseline.join_steps
        && candidate.digit_plans==baseline.digit_plans
        && candidate.digit_transforms==baseline.digit_transforms
        && candidate.digit_certificates==baseline.digit_certificates
        && candidate.digit_steps==baseline.digit_steps
        && candidate.digit_rejections==baseline.digit_rejections
        && candidate.residue_bound_certificates==baseline.residue_bound_certificates
        && candidate.residue_bound_steps==baseline.residue_bound_steps
        && candidate.gcd_choice_forced==baseline.gcd_choice_forced
        && candidate.gcd_choice_rejections==baseline.gcd_choice_rejections
        && candidate.group_calls==baseline.group_calls
        && candidate.group_nodes==baseline.group_nodes
        && candidate.group_memo_hits==baseline.group_memo_hits
        && candidate.group_band_hits==baseline.group_band_hits
        && candidate.group_certificates==baseline.group_certificates
        && candidate.wide_residue_steps==baseline.wide_residue_steps
        && candidate.wide_residue_certificates==baseline.wide_residue_certificates
        && candidate.portfolio_attempts==baseline.portfolio_attempts
        && candidate.ntt_calls==baseline.ntt_calls
        && candidate.ntt_merges==baseline.ntt_merges
        && candidate.ntt_work==baseline.ntt_work
        && candidate.hierarchy_plans==baseline.hierarchy_plans
        && candidate.hierarchy_transforms==baseline.hierarchy_transforms
        && candidate.hierarchy_certificates==baseline.hierarchy_certificates
        && candidate.hierarchy_rejections==baseline.hierarchy_rejections
        && candidate.hierarchy_steps==baseline.hierarchy_steps
        && candidate.coordinate_plans==baseline.coordinate_plans
        && candidate.coordinate_transforms==baseline.coordinate_transforms
        && candidate.coordinate_certificates==baseline.coordinate_certificates
        && candidate.coordinate_rejections==baseline.coordinate_rejections
        && candidate.coordinate_steps==baseline.coordinate_steps
        && candidate.compiled_calls==baseline.compiled_calls
        && candidate.compiled_certificates==baseline.compiled_certificates
        && candidate.compiled_factors==baseline.compiled_factors
        && candidate.dag_calls==baseline.dag_calls
        && candidate.dag_nodes==baseline.dag_nodes
        && candidate.dag_hits==baseline.dag_hits
        && candidate.dag_cuts==baseline.dag_cuts
        && candidate.dag_certificates==baseline.dag_certificates
        && candidate.fast_paths==baseline.fast_paths
        && candidate.speculative_steps==baseline.speculative_steps
        && candidate.mitm_calls==baseline.mitm_calls
        && candidate.block_steps==baseline.block_steps
        && candidate.growths==baseline.growths
        && candidate.backend_retries==baseline.backend_retries
        && static_cast<int>(candidate.limit_reason)==static_cast<int>(baseline.limit_reason);
}
int main(){
    std::set<unsigned> enum_values;
    for(auto name:mode_names){
        const auto mode=asc::parse_mode(name);
        if(!asc::valid(mode)||asc::mode_name(mode)!=name||
            !enum_values.insert(static_cast<unsigned>(mode)).second)return 1;
    }
    if(asc::decide({},0,0,"typo")!=Answer::invalid||
       asc::decide({},0,0,static_cast<ExecutionMode>(255))!=Answer::invalid)return 2;
    asc::Stats view{};
    view.live=3;view.offsets=4;view.coordinate_plans=5;view.dag_nodes=6;
    if(view.execution_metrics().live!=3||view.reduction_metrics().offsets!=4||
       view.planning_metrics().coordinate_plans!=5||view.search_metrics().dag_nodes!=6)return 3;
    std::mt19937_64 rng(0x41534331354dULL);
    U checks=0,resources=0;
    for(unsigned trial=0;trial<300;++trial){
        std::vector<U> weights;
        for(unsigned j=0,count=static_cast<unsigned>(rng()%11);j<count;++j){
            U weight=rng()%250;
            if(trial%4==1)weight*=65537;
            if(trial%4==2)weight=(rng()%2)?rng():0;
            if(trial%4==3)weight=(rng()%16)*1000000007ULL;
            weights.push_back(weight);
        }
        std::set<U> reachable{0};
        for(U weight:weights){
            std::vector<U> additions;
            for(U previous:reachable)if(weight<=~U(0)-previous)additions.push_back(previous+weight);
            reachable.insert(additions.begin(),additions.end());
        }
        const U target=trial%3==0?rng():trial%3==1?rng()%1000:
            *std::next(reachable.begin(),static_cast<std::ptrdiff_t>(rng()%reachable.size()));
        const bool expected=reachable.contains(target);
        for(U cap:{U(0),U(4096),U(1)<<20})for(auto name:mode_names){
            asc::Stats typed_stats,string_stats;
            asc15_reference::Stats baseline_stats;
            auto typed=asc::evaluate(weights,target,cap,asc::parse_mode(name),typed_stats);
            auto text=asc::evaluate(weights,target,cap,name,string_stats);
            auto baseline=asc15_reference::evaluate(weights,target,cap,name,baseline_stats);
            ++checks;
            resources+=typed==Answer::resource;
            if(typed!=text||static_cast<int>(typed)!=static_cast<int>(baseline)||
                !same_counters(typed_stats,baseline_stats)||!same_counters(string_stats,baseline_stats)||
                typed_stats.live||typed_stats.peak>cap||typed==Answer::invalid||
                (typed!=Answer::resource&&(typed==Answer::yes)!=expected)){
                std::cerr<<"mismatch trial="<<trial<<" mode="<<name<<" cap="<<cap<<'\n';return 4;
            }
        }
    }
    std::cout<<"typed_modes=29 baseline_parity_checks="<<checks<<" resource="<<resources
             <<" mismatches=0\n";
}
