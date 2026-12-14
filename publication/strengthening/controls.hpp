struct Sorted{
 V a;
 void shift(U x){
  V b,z;for(U y:a)if(y<=MAX-x)b.push_back(x+y);
  std::set_union(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(z));
  if(z.size()>1048576)throw AlgebraResource{};
  a.swap(z);
 }
 void build(const V&w){a={0};for(U x:w)shift(x);}
 bool has(U x)const{return std::binary_search(a.begin(),a.end(),x);}
 W count()const{return W(a.size());}
 void apply(const Sorted&l,const Sorted&r,Op o,const V&recipe){
  if(o==Op::minkowski){a=l.a;for(U x:recipe)shift(x);}
  else if(o==Op::unite)std::set_union(l.a.begin(),l.a.end(),r.a.begin(),r.a.end(),std::back_inserter(a));
  else if(o==Op::intersect)std::set_intersection(l.a.begin(),l.a.end(),r.a.begin(),r.a.end(),std::back_inserter(a));
  else std::set_difference(l.a.begin(),l.a.end(),r.a.begin(),r.a.end(),std::back_inserter(a));
  if(a.size()>1048576)throw AlgebraResource{};
 }
};
struct Bits{
 V a;U n=0,top=0;
 void shift(U x){
  if(x>=(1u<<22)-top)throw AlgebraResource{};
  top+=x;a.resize(top/64+1);
  size_t q=x/64,t=x%64;
  for(size_t i=a.size();i-->q;){U z=a[i-q]<<t;if(t&&i>q)z|=a[i-q-1]>>(64-t);a[i]|=z;}
 }
 void finish(){n=0;for(auto x:a)n+=std::popcount(x);}
 void build(const V&w){a={1};for(U x:w)shift(x);finish();}
 bool has(U x)const{return x/64<a.size()&&(a[x/64]>>(x%64)&1);}
 W count()const{return W(n);}
 void apply(const Bits&l,const Bits&r,Op o,const V&recipe){
  if(o==Op::minkowski){*this=l;for(U x:recipe)shift(x);}
  else{
   a.resize(o==Op::unite?std::max(l.a.size(),r.a.size()):o==Op::intersect?std::min(l.a.size(),r.a.size()):l.a.size());
   for(size_t i=0;i<a.size();i++){U x=i<l.a.size()?l.a[i]:0,y=i<r.a.size()?r.a[i]:0;a[i]=o==Op::unite?x|y:o==Op::intersect?x&y:x&~y;}
  }finish();
 }
};
template<class T> void control(const Case&c,Op op,const std::string&p){
 auto start=Clock::now();std::array<T,3> inputs,res;bool live[3]={};for(int i=0;i<3;i++)inputs[i].build(c.w[i]);
 timed(c,us(start),[&](int i,int j){if(!live[j]){res[j].apply(inputs[i],inputs[j],op,c.w[j]);live[j]=true;}return j;},[&](int j,U v){return res[j].has(v);},[&](int j){return res[j].count();},p.c_str());
}
template<class S> void session(const Case&c,Op op,const std::string&p,int cap){
 auto t=Clock::now();S x({c.w.begin(),c.w.end()},cap);double setup=us(t);
 timed(c,setup,[&](int a,int b){return x.compose(x.operand(a),x.operand(b),op);},[&](auto& z,U v){return x.query(z,v);},[&](auto& z){return wide(x.count(z));},p.c_str());
}
void local(const Case&c,Op op,const std::string&p){
 if(p=="aa")return session<r104aa::Session<true,true,true>>(c,op,p,1024);
 if(p=="vector")return control<Sorted>(c,op,p);
 if(p=="bits")return control<Bits>(c,op,p);
 std::vector<std::string> n={"sham","stride","word","inline","concat","stack","view","cache"};
 auto it=std::find(n.begin(),n.end(),p);if(it==n.end())throw std::runtime_error("policy");
 study_switch=int(it-n.begin());
 session<probe::Session<true,true,true>>(c,op,p,16384);
}
