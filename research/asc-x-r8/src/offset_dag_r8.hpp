#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <compare>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include <span>
namespace od8 {
using U=std::uint64_t; using I=std::uint32_t;
// Portable two-limb arithmetic for counts and range guards. No compiler extension.
struct W {
 U hi=0,lo=0;
 constexpr W()=default; constexpr W(U x):lo(x){} constexpr W(U h,U l):hi(h),lo(l){}
 constexpr explicit operator U()const{return lo;}
 constexpr auto operator<=>(const W&)const=default;
 constexpr W operator+(W b)const{U l=lo+b.lo;return {hi+b.hi+(l<lo),l};}
 constexpr W operator-(W b)const{return {hi-b.hi-(lo<b.lo),lo-b.lo};}
 constexpr W& operator-=(W b){return *this=*this-b;}
 constexpr W operator<<(unsigned n)const{if(!n)return *this;if(n<64)return {(hi<<n)|(lo>>(64-n)),lo<<n};if(n<128)return {lo<<(n-64),0};return {};}
};
constexpr U MAX=~U(0);
struct Ref { U off=0; I id=0; bool operator==(const Ref&) const=default;};
inline U mix(U x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
struct Key {Ref a,b; bool operator==(const Key&)const=default;};
struct H {size_t operator()(const Key& k)const{return mix(k.a.off ^ mix(k.b.off) ^ mix((U(k.a.id)<<32)|k.b.id));}};
struct M {Ref a,b; U cap; unsigned op;bool operator==(const M&)const=default;};
struct MH {size_t operator()(const M& k)const{return mix(H{}({k.a,k.b})^mix(k.cap)^k.op);}};
struct Node {Ref lo,hi; U max; W count;};
struct Resource:std::runtime_error{Resource():runtime_error("prototype resource limit"){} };
class Arena {
 std::vector<Node> nodes{{},{ {},{},0,1}};
 std::vector<I> uniq=std::vector<I>(16);
 size_t used_unique=0;
 void rehash(size_t n){std::vector<I> t(n);for(I i=2;i<nodes.size();++i){auto &v=nodes[i];size_t j=H{}({v.lo,v.hi})&(n-1);while(t[j])j=(j+1)&(n-1);t[j]=i;}uniq.swap(t);}
 size_t slot(Key k)const{size_t j=H{}(k)&(uniq.size()-1);while(uniq[j]){const auto& v=nodes[uniq[j]];if(v.lo==k.a&&v.hi==k.b)break;j=(j+1)&(uniq.size()-1);}return j;}
 std::unordered_map<M,Ref,MH> memo;
 size_t maxnodes,maxmemo; U fuel;
 void tick(){if(!fuel)throw Resource{};--fuel;}
 static Ref shift(Ref a,U t){if(a.id){if(a.off>MAX-t)throw std::logic_error("offset overflow");a.off+=t;}return a;}
 U end(Ref a)const{return a.off+nodes[a.id].max;}
 Ref join(Ref l,Ref h){
  tick();if(!l.id&&!h.id)return {};
  W lm=l.id?(W(l.off)<<1):W(MAX)+1, hm=h.id?(W(h.off)<<1)+1:W(MAX)+1;
  W mn=std::min(lm,hm);if(mn>MAX)throw std::logic_error("join min");U off=U(mn),q=off/2;
  if(off&1){if(l.id)l.off-=q+1;if(h.id)h.off-=q;std::swap(l,h);}else{if(l.id)l.off-=q;if(h.id)h.off-=q;}
  if(l.id==1&&!h.id)return {off,1};
  Key k{l,h};size_t j=slot(k);if(uniq[j])return {off,uniq[j]};
  if((used_unique+1)*10>uniq.size()*7){rehash(uniq.size()*2);j=slot(k);}
  W ma=std::max(l.id?(W(end(l))<<1):W(0),h.id?(W(end(h))<<1)+1:W(0));
  if(ma+off>MAX)throw std::logic_error("join max");
  if(nodes.size()>=maxnodes)throw Resource{};
  I id=I(nodes.size());nodes.push_back({l,h,U(ma),nodes[l.id].count+nodes[h.id].count});uniq[j]=id;++used_unique;return {off,id};
 }
 std::array<Ref,2> parts(Ref x)const{
  if(!x.id)return {};
  U q=x.off>>1; unsigned p=x.off&1;
  if(x.id==1){std::array<Ref,2> r{};r[p]={q,1};return r;}
  auto n=nodes[x.id];auto l=shift(n.lo,q),h=shift(n.hi,q+p);
  return p?std::array<Ref,2>{h,l}:std::array<Ref,2>{l,h};
 }
 static bool less(Ref a,Ref b){return a.id<b.id||(a.id==b.id&&a.off<b.off);}
 void save(M k,Ref r){if(memo.size()>=maxmemo)throw Resource{};memo.emplace(k,r);}
 Ref clip0(Ref a,U bound){
  tick();if(!a.id||a.off>bound)return {};if(end(a)<=bound)return a;
  U off=a.off;bound-=off;a.off=0;M k{a,{},bound,4};if(auto i=memo.find(k);i!=memo.end())return shift(i->second,off);
  auto p=parts(a);auto r=join(clip0(p[0],bound/2),bound?clip0(p[1],(bound-1)/2):Ref{});save(k,r);return shift(r,off);
 }
 Ref boolean0(Ref a,Ref b,unsigned op){
  tick();if(!a.id)return op==0?b:Ref{};if(!b.id)return op==1?Ref{}:a;
  if(a==b)return op==2?Ref{}:a;
  if(op!=0&&(end(a)<b.off||end(b)<a.off))return op==1?Ref{}:a;
  U off=std::min(a.off,b.off);a.off-=off;b.off-=off;if(op!=2&&less(b,a))std::swap(a,b);
  M k{a,b,0,op};if(auto i=memo.find(k);i!=memo.end())return shift(i->second,off);
  auto x=parts(a),y=parts(b);auto l=boolean0(x[0],y[0],op),h=boolean0(x[1],y[1],op);auto r=join(l,h);save(k,r);return shift(r,off);
 }
 Ref sum0(Ref a,Ref b,U bound){
  tick();if(!a.id||!b.id||a.off>bound||b.off>bound-a.off)return {};
  U off=a.off+b.off;bound-=off;a.off=b.off=0;
  if(a.id==1)return shift(clip0(b,bound),off);
  if(b.id==1)return shift(clip0(a,bound),off);
  W maxsum=W(end(a))+end(b);if(maxsum<bound)bound=U(maxsum);
  if(less(b,a))std::swap(a,b);
  M k{a,b,bound,3};if(auto i=memo.find(k);i!=memo.end())return shift(i->second,off);
  auto x=parts(a),y=parts(b);std::array<Ref,2> r{};
  for(unsigned i=0;i<2;++i)for(unsigned j=0;j<2;++j){unsigned parity=(i+j)&1,carry=(i+j)>>1;if(bound<parity)continue;U q=(bound-parity)/2;if(q<carry)continue;
   Ref z=shift(sum0(x[i],y[j],q-carry),carry);r[parity]=boolean0(r[parity],z,0);
  }
  auto z=join(r[0],r[1]);save(k,z);return shift(z,off);
 }
 // Failure rollback does not allocate; old handle identities remain valid.
 void rollback(size_t before) noexcept {
  memo.clear();nodes.resize(before);std::fill(uniq.begin(),uniq.end(),I(0));used_unique=0;
  for(I i=2;i<nodes.size();++i){auto &v=nodes[i];uniq[slot({v.lo,v.hi})]=i;++used_unique;}
 }
 template<class F> Ref atomic(F f){size_t before=nodes.size();try{return f();}catch(...){rollback(before);throw;}}
 void check(Ref r)const{if(r.id>=nodes.size()||(!r.id&&r.off)||r.off>MAX-nodes[r.id].max)throw std::invalid_argument("invalid graph reference");}
public:
 explicit Arena(size_t n=2000000,size_t m=4000000):maxnodes(n),maxmemo(m),fuel(1000000000){if(n<2||n>std::numeric_limits<I>::max())throw std::invalid_argument("node limit");}
 void budget(U f){fuel=f;} size_t allocated()const{return nodes.size()-2;} size_t cached()const{return memo.size();}
 W count(Ref a)const{check(a);return nodes[a.id].count;}
 bool query(Ref a,U v)const{check(a);while(a.id){if(v<a.off||v-a.off>nodes[a.id].max)return false;v-=a.off;if(a.id==1)return v==0;auto &n=nodes[a.id];a=(v&1)?n.hi:n.lo;v>>=1;}return false;}
 Ref compose(Ref a,Ref b,unsigned op){if(op>3)throw std::invalid_argument("op");check(a);check(b);return atomic([&]{return op==3?sum0(a,b,MAX):boolean0(a,b,op);});}
 Ref build(const std::vector<U>& w){return atomic([&]{Ref a{0,1};for(U x:w){if(!x)continue;auto b=shift(clip0(a,MAX-x),x);a=boolean0(a,b,0);}return a;});}
 Ref from_values(std::vector<U> v){
  if(!std::is_sorted(v.begin(),v.end())||std::adjacent_find(v.begin(),v.end())!=v.end())throw std::invalid_argument("expected sorted unique values");
  auto go=[&](auto&& self,U* l,U* h,unsigned bit)->Ref{
    if(l==h)return {};if(h-l==1)return {*l>>bit,1};
    if(bit==64)throw std::logic_error("duplicate leaf");
    U* mid=std::partition(l,h,[&](U x){return ((x>>bit)&1)==0;});
    // At bit 63, the quotient of either unique child is zero. Avoid shift by 64.
    if(bit==63)return join(l==mid?Ref{}:Ref{0,1},mid==h?Ref{}:Ref{0,1});
    auto a=self(self,l,mid,bit+1),b=self(self,mid,h,bit+1);return join(a,b);
  };
  if(v.empty())return {};return atomic([&]{return go(go,v.data(),v.data()+v.size(),0);});
 }
 U select(Ref a,W rank)const {
  // Parity-order enumeration, not numerical order. Every leaf visited once.
  if(rank>=count(a))throw std::out_of_range("rank");
  U value=0,scale=1;
  for(;;){value+=a.off*scale;if(a.id==1)return value;auto n=nodes[a.id];W left=count(n.lo);if(rank<left)a=n.lo;else{rank-=left;value+=scale;a=n.hi;}if(scale==(U(1)<<63)){if(a.id!=1||a.off)throw std::logic_error("rank depth");return value;}scale*=2;}
 }
 Ref import(const Arena& src,Ref root){
  src.check(root);if(this==&src)return root;
  std::unordered_map<I,Ref> done;
  auto go=[&](auto&& self,Ref x)->Ref{
   tick();if(x.id<2)return x;
   if(auto i=done.find(x.id);i!=done.end())return shift(i->second,x.off);
   const auto& n=src.nodes.at(x.id);auto l=self(self,n.lo),h=self(self,n.hi);auto r=join(l,h);
   if(r.off)throw std::logic_error("noncanonical import");done.emplace(x.id,r);return shift(r,x.off);
  };return atomic([&]{return go(go,root);});
 }
 Ref translate(Ref x,U delta){check(x);return atomic([&]{return shift(clip0(x,MAX-delta),delta);});}
 void clear_memo(){memo.clear();}
 size_t reachable(Ref a)const{check(a);std::vector<unsigned char> seen(nodes.size());size_t n=0;auto visit=[&](auto&& self,I i)->void{if(i<2||seen[i])return;seen[i]=1;++n;self(self,nodes[i].lo.id);self(self,nodes[i].hi.id);};visit(visit,a.id);return n;}
 // Canonical topological wire format. No input-sized expansion to numeric values.
 std::vector<std::uint8_t> snapshot(Ref root,size_t cap=2000000)const{
  check(root);std::unordered_map<I,I> ids;std::vector<Node> order;
  auto visit=[&](auto&& self,Ref r)->Ref{
   if(r.id<2)return r;if(auto i=ids.find(r.id);i!=ids.end())return {r.off,i->second};
   auto n=nodes[r.id];n.lo=self(self,n.lo);n.hi=self(self,n.hi);
   if(order.size()>=cap||order.size()>=std::numeric_limits<I>::max()-2)throw Resource{};
   I id=static_cast<I>(order.size()+2);order.push_back(n);ids.emplace(r.id,id);return {r.off,id};
  };root=visit(visit,root);
  if(order.size()>(std::numeric_limits<size_t>::max()-32)/32)throw Resource{};
  std::vector<std::uint8_t> out{'A','S','C','X','D','G','0','1'};out.reserve(32+32*order.size());
  auto put=[&](U x){for(unsigned i=0;i<8;++i)out.push_back(static_cast<std::uint8_t>(x>>(8*i)));};
  put(order.size());put(root.off);put(root.id);for(auto n:order){put(n.lo.off);put(n.lo.id);put(n.hi.off);put(n.hi.id);}return out;
 }
 Ref restore(std::span<const std::uint8_t> bytes,size_t cap=2000000){
  const std::array<std::uint8_t,8> magic{'A','S','C','X','D','G','0','1'};
  if(bytes.size()<32||!std::equal(magic.begin(),magic.end(),bytes.begin()))throw std::invalid_argument("graph snapshot header");
  auto get=[&](size_t pos){U x=0;for(unsigned i=0;i<8;++i)x|=U(bytes[pos+i])<<(8*i);return x;};
  U n=get(8),rootid=get(24);if(n>(bytes.size()-32)/32||32+32*n!=bytes.size()||rootid>=n+2)throw std::invalid_argument("graph snapshot length or root");
  if(n>cap||n>maxnodes-2)throw Resource{};
  // Decode into an isolated empty arena. The destination is unchanged on any malformed input.
  Arena temporary(maxnodes,maxmemo);temporary.budget(fuel);
  std::vector<Ref> local{{},{0,1}};local.reserve(static_cast<size_t>(n)+2);
  for(U i=0;i<n;++i){size_t pos=32+static_cast<size_t>(32*i);U li=get(pos+8),hi=get(pos+24);
   if(li>=local.size()||hi>=local.size())throw std::invalid_argument("graph snapshot forward reference");
   Ref l{get(pos),local[static_cast<size_t>(li)].id},h{get(pos+16),local[static_cast<size_t>(hi)].id};
   temporary.check(l);temporary.check(h);
   if(!l.id||l.off||temporary.end(l)>MAX/2||(h.id&&temporary.end(h)>MAX/2))throw std::invalid_argument("noncanonical graph child");
   Ref r=temporary.join(l,h);if(r.off||r.id!=i+2)throw std::invalid_argument("noncanonical or duplicate graph node");local.push_back(r);
  }
  Ref root{get(16),local[static_cast<size_t>(rootid)].id};temporary.check(root);
  if(temporary.reachable(root)!=n)throw std::invalid_argument("unreachable graph node");
  fuel=temporary.fuel;return import(temporary,root);
 }

};
}
