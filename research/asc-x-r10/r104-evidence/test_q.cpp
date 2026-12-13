#include "repair_q.hpp"
#include <cassert>
#include <set>
#include <iostream>
using namespace ascx;using V=std::vector<U>;
std::set<U> sums(const V&w){std::set<U> s{0};for(U x:w){auto t=s;for(U y:s)if(y<=MAX-x)t.insert(y+x);s.swap(t);}return s;}
int main(){size_t probes=0;for(U a:{U(0),U(1),U(2),MAX/2,MAX})for(U b:{U(0),U(1),U(2),MAX/2,MAX})for(size_t n=0;n<5;++n)for(size_t m=0;m<5;++m){V x(n,a),y(m,b);r104q::SplitPlan p(x,y);auto u=sums(x),v=sums(y);std::set<U> targets{0,1,2,MAX-1,MAX,MAX/2};for(U i:u)for(U j:v)if(i<=MAX-j){targets.insert(i+j);if(i+j<MAX)targets.insert(i+j+1);}for(U t:targets){auto z=p.split(t);bool ok=false;for(U i:u)if(i<=t&&v.contains(t-i))ok=true;assert(bool(z)==ok);if(z)assert(u.contains(z->first)&&v.contains(z->second)&&z->first<=t&&z->second==t-z->first);++probes;}r104q::Materialization q(x);assert(q.values()==V(u.begin(),u.end()));}std::cout<<probes<<" AP/split/overflow boundary probes PASS\n";}
