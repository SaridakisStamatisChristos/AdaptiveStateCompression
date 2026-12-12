#include "asc/asc.hpp"
#include <vector>
#include <iostream>
#include <cstdlib>
#include <random>
using namespace asc;
static unsigned checks=0;
void req(bool p,const char* why){++checks;if(!p){std::cerr<<"FAIL "<<why<<'\n';std::exit(1);}}
int main(){
  constexpr U cap=64ULL<<20;
  // Deliberately inject contradictory oracles after a successful exclusion
  // and after a successful inclusion. Neither can certify global absence.
  std::array<U,3> a{1,100,2};std::array<std::uint8_t,3> mask{};U fuel=20;unsigned calls=0;
  auto q=detail::witness_suffix(a,2,mask,fuel,[&](Input,U){return calls++==0?Answer::yes:Answer::no;});
  req(q==Answer::resource,"contradictory exclusion (oversized item)");
  a={1,1,3};fuel=20;calls=0;mask={};
  q=detail::witness_suffix(a,3,mask,fuel,[&](Input,U){return calls++==1?Answer::yes:Answer::no;});
  req(q==Answer::resource,"contradictory inclusion");
  fuel=20;mask={};q=detail::witness_suffix(a,3,mask,fuel,[](Input,U){return Answer::no;});req(q==Answer::no,"initial two negatives");
  fuel=20;mask={};q=detail::witness_suffix(a,3,mask,fuel,[](Input,U){return Answer::resource;});req(q==Answer::resource,"unknown is not no");
  // A known scale produces a bitmap that fits the memory cap but exceeds
  // the old word-update cap. Correct answer follows from 150 equal items.
  U B=1000000000;std::vector<U> weights(300,B+100);weights.back()=B+101;std::array<U,1> scales{B};
  U target=150*(B+100);Stats z;
  req(decide_coordinates(weights,target,scales,cap,z)==Answer::resource&&z.limit_reason==LimitReason::work_limit,"work diagnosis");
  SolverLimits options;options.work_limit=100000000;
  req(decide_coordinates(weights,target,scales,cap,z,options)==Answer::yes&&z.peak<=cap,"raised work cap");
  req(decide_coordinates(weights,target,scales,0,z,options)==Answer::resource&&z.limit_reason==LimitReason::memory,"memory diagnosis");
  CoordinateIndex ci(cap,options.work_limit);req(ci.build(weights,scales)&&ci.query(target)==Answer::yes,"index work config");
  std::vector<U> many(4200,1);req(evaluate(many,4200,cap,"bdd",z)==Answer::resource&&z.limit_reason==LimitReason::item_limit,"item diagnosis");
  options.symbolic.max_items=5000;req(evaluate(many,4200,cap,"bdd",z,options)==Answer::yes&&z.limit_reason==LimitReason::none,"raised item limit");
  DecisionIndex low(cap,{5000,64});req(!low.build(a)&&low.limit_reason()==LimitReason::node_limit,"node diagnosis");
  DecisionIndex nofuel(cap);req(!nofuel.build(a,0)&&nofuel.limit_reason()==LimitReason::fuel,"fuel diagnosis");
  DecisionIndex nomem(0);req(!nomem.build(a)&&nomem.limit_reason()==LimitReason::memory,"symbolic memory diagnosis");
  DecisionIndex high(cap,{5000,524288});req(high.build(many)&&high.query(4200)==Answer::yes&&high.query(4201)==Answer::no,"higher node and item settings");
  KnowledgeStore::Config cfg;cfg.symbolic.max_items=5000;KnowledgeStore ks(cap,cfg);auto h=ks.compile(many);req(ks.contains(h)&&ks.query(h,4200)==Answer::yes&&ks.peak_heap()<=cap,"large store input");
  AdaptiveSet aset(cap,{5000,262144});req(aset.build(many)&&aset.query(4200)==Answer::yes&&aset.query(4201)==Answer::no,"large adaptive input");
  req(decide(a,3,cap,"schedule")==Answer::yes,"schedule public");
  std::array<U,8> scheduled{2,4,8,16,32,64,128,256};Stats ss;Budget sb{cap,ss};req(solve(scheduled,510,"schedule",sb)&&ss.switches==1,"scheduled backend switch");
  req(decide(a,2,cap,"predict")==decide(a,2,cap,"adaptive"),"predict explicit alias");
  std::array<Answer,1> out{Answer::yes};auto r=decide_batch(a,{},out);req(r.status==Answer::invalid&&out[0]==Answer::invalid,"batch mismatch");
  std::array<U,1> targets{3};r=decide_batch(a,targets,out);req(r.status==Answer::yes&&out[0]==Answer::yes,"batch normal");
  // Force the direct pool to exhaust, then deny scratch growth. Both
  // old roots and the committed-node count must remain unchanged.
  std::mt19937_64 rng(20261212);std::array<U,10> left{},right{};
  for(auto& x:left)x=1+rng()%999;for(auto& x:right)x=1+rng()%999;
  KnowledgeStore tight(1ULL<<20);auto x=tight.compile(left),y=tight.compile(right);
  req(tight.contains(x)&&tight.contains(y),"tight operands");U before=tight.nodes();
  req(!tight.contains(tight.compose(x,y,SetOp::minkowski,0))&&tight.nodes()==before,"zero fuel rollback");
  req(!tight.contains(tight.compose(x,y,SetOp::minkowski))&&tight.nodes()==before,"scratch budget rollback");
  req(tight.query(x,0)==Answer::yes&&tight.query(y,0)==Answer::yes&&tight.peak_heap()<=1ULL<<20,"tight old handles and cap");
  std::cout<<"rc2_contract_checks="<<checks<<" mismatches=0\n";
}
