V truthset(const V&w){
 std::set<U> a{0};
 for(auto x:w){auto t=a;for(auto y:t)if(__uint128_t(x)+y<=MAX)a.insert(x+y);}
 return V(a.begin(),a.end());
}
struct Truth {
 V exact,probe;unsigned d=0,r=0;Op op;
 U power(U x)const{U n=1;for(unsigned i=0;i<d;i++)n*=x;return n;}
 W count()const{
  if(!d)return W(exact.size());
  return W(op==Op::unite?power(3)+power(2)-1:op==Op::intersect?1:op==Op::difference?power(3)-1:power(6));
 }
 bool has(U x)const{
  if(!d)return std::binary_search(exact.begin(),exact.end(),x);
  bool a=true,b=true,c=true;
  for(unsigned i=0;i<d;i++,x>>=4){U y=x&15;a&=y<=2;b&=!y||y==r;c&=y<=2||(y>=r&&y<=r+2);}
  return !x&&(op==Op::unite?a||b:op==Op::intersect?a&&b:op==Op::difference?a&&!b:c);
 }
};
struct Case{std::array<V,3>w;Truth first,changed;};
Case create(unsigned f,unsigned seed,Op op){
 Case c;std::mt19937_64 g(U(seed)*17041+f);unsigned d=10+seed%2;
 for(unsigned j=0;j<3;j++){
  V& w=c.w[j];
  if(f==4){for(unsigned i=0;i<d;i++){
   w.push_back(U(j?j+2:1)<<(4*i));if(!j)w.push_back(U(1)<<(4*i));
  }}else for(unsigned i=0;i<9;i++){
   U t=g();U v=0;
   if(f<2){U a[2][3]={{11,13,17},{3,24,96}};v=a[f][j]*(i?2+t%95:1);}
   if(f==2)v=(1+t%63)*(i<5?1:4096);
   if(f==3)v=113*(1+t%4)+(t/4)%7;
   w.push_back(v);
  }
  std::shuffle(w.begin(),w.end(),g);
 }
 for(unsigned j:{1u,2u}){
  Truth& t=j==1?c.first:c.changed;t.op=op;
  if(f==4){t.d=d;t.r=j+2;}
  else t.exact=oracle(truthset(c.w[0]),truthset(c.w[j]),op);
  for(unsigned i=0;i<256;i++){
   U x=g();
   if(f==4){x=0;for(unsigned k=0;k<d;k++)x|=(i%4==0?g()%3:i%4==1?g()%2*t.r:i%4==2?g()%3+g()%2*t.r:g()%16)<<(4*k);}
   else if(i%2&&!t.exact.empty())x=t.exact[g()%t.exact.size()];
   else if(i%4==0)x%=1<<20;
   t.probe.push_back(x);
  }
 }
 return c;
}
