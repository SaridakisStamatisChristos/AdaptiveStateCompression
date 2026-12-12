#pragma once
namespace asc {
struct Window {
    U* a;
    U n,lo,hi;
    Stats& stats;
    void trim(){
        while(n && !*a){
            ++a;
            --n;
        }
        while(n && a[n-1]>hi)--n;
    }
    // Return 1 or 0 for a certificate, -1 if more work is needed.
    int offset(bool shift){
        U k=0,small=0;
        while(k<n && a[k]<=hi-small)small+=a[k++];
        if(small>=lo)return 1;
        if(!k || k==n)return 0;
        U large=0;
        for(U j=1;j<k;++j){
            if(a[n-j]>=lo-large)return -1;
            // count may not be unique
            large+=a[n-j];
        }
        if(a[n-k]<lo-large)return 0;
        U d=std::min({a[0],lo-large-1,a[k]-(hi-small)-1});
        if(d && shift){
            for(U i=0;i<n;++i)a[i]-=d;
            // k*d <= small < lo, so the product and subtraction fit.
            lo-=k*d;
            hi-=k*d;
            ++stats.offsets;
        }
        return -1;
    }
    int reduce(ExecutionMode m){
        U total=0;
        bool overflow=false;
        for(U i=0;i<n;++i){
            if(a[i]>~U(0)-total){
                overflow=true;
                break;
            }
            total+=a[i];
        }
        if(!overflow){
            if(total<hi)return 0;
            lo=hi=std::min(hi,total-hi);
        }
        if(!hi)return 1;
        for(int pass=0;pass<4;++pass){
            trim();
            if(!n)return 0;
            if(m!=ExecutionMode::basic && m!=ExecutionMode::noband){
                while(n && *a<=hi-lo+1){
                    if(*a>=lo)return 1;
                    lo-=*a++;
                    --n;
                    ++stats.absorbed;
                }
                if(!n)return 0;
            }
            U g=a[0];
            for(U i=1;i<n && g>1;++i)g=std::gcd(g,a[i]);
            if(g>1){
                lo=1+(lo-1)/g;
                hi/=g;
                if(lo>hi)return 0;
                for(U i=0;i<n;++i)a[i]/=g;
            }
            if(m==ExecutionMode::basic)break;
            U prior=stats.offsets;
            if(m!=ExecutionMode::nooffset){
                int result=offset(m!=ExecutionMode::noshift);
                if(result>=0)return result;
            }
            if(prior==stats.offsets && g==1)break;
        }
        trim();
        if(!n)return 0;
        return -1;
    }
    int reduce(Mode mode){return reduce(parse_mode(mode));}
    Input expand(U* start){
        U* suffix=a;
        U width=hi-lo,covered=0;
        while(covered<width){
            U x=std::min(covered+1,width-covered);
            if(a==start)throw Limit{};
            *--a=x;
            ++n;
            covered+=x;
        }
        std::reverse(a,suffix);
        return {a,static_cast<std::size_t>(n)};
    }
};
// Auto preflight: no sorting, copying, or heap allocation. GCD work stops
// as soon as the divisor becomes one. Sum is saturated at the target.
struct Preflight {
    U n=0,reach=0,small=~U(0),large=0,g=0;
    int cert=-1;
};
inline Preflight inspect(Input a,U t){
    Preflight p;
    if(!t){
        p.cert=1;
        return p;
    }
    for(U x:a)if(x && x<=t){
        if(x==t){
            p.cert=1;
            return p;
        }
        ++p.n;
        p.reach+=std::min(x,t-p.reach);
        p.small=std::min(p.small,x);
        p.large=std::max(p.large,x);
        if(p.g!=1)p.g=std::gcd(p.g,x);
    }
    if(p.reach<t || (p.g && t%p.g))p.cert=0;
    return p;
}
// Finite work probe. A non-hit is never a negative certificate unless all
// usable items have been processed. The original input remains untouched.
inline int probe(Input a,U t,Budget& b,U limit=2048){
    Bits bits(b,t);
    bits.init();
    for(U x:a)if(x && x<=t){
        U cost=1+std::min(bits.hi,t-x)/64;
        if(cost>limit)return -1;
        limit-=cost;
        ++b.s.steps;
        ++b.s.speculative_steps;
        if(bits.step(x))return 1;
    }
    return 0;
}
inline ExecutionMode select_backend(Input a,U t,Budget& b){
    U words=t/64+1,n=a.size();
    if(n<=42 && n>=2 && b.fits(U(1)<<(n/2),8) &&
        (!b.fits(words,8) || static_cast<double>(words)*static_cast<double>(n)>16.0*static_cast<
            double>(U(1)<<((n+1)/2))))return ExecutionMode::mitm;
    if(n>=16 && n<=44 && !b.fits(words,8) && (n>42 || !b.fits(U(1)<<(n/2),
        8)) && b.fits(U(1)<<((n+3)/4),64))return ExecutionMode::quarter;
    if(b.fits(words,8) && words<=128)return ExecutionMode::dense;
    // Runs preserve contiguous ranges more compactly than blocks. Use local
    // run-to-dense switching by default; blocks remain an explicit backend.
    return ExecutionMode::local;
}
inline Mode backend(Input weights,U target,Budget& budget){
    return mode_name(select_backend(weights,target,budget));
}
// Portable modular product, with an optional native double-width fast path.
inline U mulmod(U a,U b,U m){
#if defined(__SIZEOF_INT128__) && !defined(ASC_NO_INT128)
    __extension__ typedef unsigned __int128 W;
    return U((W(a)*b)%m);
#else
    if(!a || !b)return 0;
    if(a<=~U(0)/b)return (a*b)%m;
    U r=0;
    a%=m;
    auto add=[m](U x,U y){
        return x>=m-y?x-(m-y):x+y;
    };
    while(b){
        if(b&1)r=add(r,a);
        b>>=1;
        if(b)a=add(a,a);
    }
    return r;
#endif
}
inline U invmod(U a,U m){
    // gcd(a,m)==1, m>1
    U r=m,v=a%m,x=0,y=1;
    while(v){
        U q=r/v,w=r%v,z=mulmod(q,y,m);
        U next=x>=z?x-z:m-(z-x);
        r=v;
        v=w;
        x=y;
        y=next;
    }
    return x;
}
struct TwoCounts {
    U A,B,g,cx,cy,inv;
    TwoCounts(U x,U y,U i,U j):A(x),B(y),g(std::gcd(x,y)),cx(i),cy(j),inv(0){
        A/=g;
        B/=g;
        if(B>1)inv=invmod(A,B);
    }
    bool hit(U t)const{
        if(t%g)return false;
        U T=t/g,hi=std::min(cx,T/A),lo=0;
        if(cy<=T/B){
            U diff=T-B*cy;
            if(diff)lo=1+(diff-1)/A;
        }
        if(lo>hi)return false;
        if(B==1)return true;
        U i0=mulmod(T%B,inv,B);
        if(i0>=lo)return i0<=hi;
        U rem=(lo-i0)%B,gap=rem?B-rem:0;
        return gap<=hi-lo;
    }
};
// A few distinct values: solve the bounded Diophantine equation directly,
// or enumerate one bounded count and solve the remaining two exactly.
inline int small_alphabet(Input a,U t){
    if(!t)return 1;
    std::array<U,6> v{},c{};
    U n=0;
    for(U x:a)if(x && x<=t){
        if(x==t)return 1;
        U i=0;
        while(i<n && v[i]!=x)++i;
        if(i==n){
            if(n==v.size())return -1;
            v[n++]=x;
        }
        ++c[i];
    }
    if(!n)return 0;
    if(n==1)return t%v[0]==0 && t/v[0]<=c[0];
    if(n==2)return TwoCounts(v[0],v[1],c[0],c[1]).hit(t);
    for(U i=0;i<n;++i)c[i]=std::min(c[i],t/v[i]);
    for(U i=0;i<n;++i)for(U j=i+1;j<n;++j)if(c[j]<c[i]){
        std::swap(c[i],c[j]);
        std::swap(v[i],v[j]);
    }
    U work=1,limit=n==3?detail::triple_scan_limit:detail::count_scan_limit;
    for(U i=0;i<n-2;++i){
        if(c[i]>=limit || c[i]+1>limit/work)return -1;
        work*=c[i]+1;
    }
    TwoCounts two(v[n-2],v[n-1],c[n-2],c[n-1]);
    auto visit=[&](auto&& self,U i,U rem)->bool{
        if(i==n-2)return two.hit(rem);
        U k=std::min(c[i],rem/v[i]);
        for(U j=0;;++j){
            if(self(self,i+1,rem))return true;
            if(j==k)break;
            rem-=v[i];
        }
        return false;
    };
    return visit(visit,0,t);

}
// Bounded grouped search. Only proven-negative subproblems are cached.
inline int grouped_search(Input in,U t,Budget& b,U limit=100000){
    if(!t)return 1;
    if(in.size()>4096 || !std::is_sorted(in.begin(),in.end()))return -1;
    std::array<U,129> v{},c{},sum{},g{};
    std::array<bool,129> complete{};
    U n=0;
    for(U x:in)if(x && x<=t){
        if(x==t)return 1;
        if(n && v[n]==x){
            ++c[n];
            continue;
        }
        if(n==128)return -1;
        v[++n]=x;
        c[n]=1;
    }
    if(!n)return 0;
    for(U i=1;i<=n;++i){
        U x=v[i];
        c[i]=std::min(c[i],t/x);
        U add=x*c[i];
        sum[i]=sum[i-1]+std::min(add,t-sum[i-1]);
        g[i]=std::gcd(g[i-1],x);
        complete[i]=i==1 || (complete[i-1] && g[i]==g[i-1] && (x<=sum[i-1] || x-sum[i-1]<=g[i]));
    }
    struct Entry{
        U rem=0,level=0;
    };
    std::array<Entry,256> local{};
    Array<Entry> cache(b);
    Entry* table=local.data();
    U slots=local.size();
    if(limit>4000 && n>8 && !complete[n] && sum[n]>=t && t%g[n]==0 && b.fits(4096,sizeof(Entry))){
        try{
            cache.reserve(4096);
            table=cache.p.get();
            slots=4096;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
    }
    ++b.s.group_calls;
    auto visit=[&](auto&& self,U i,U rem)->int{
        if(!rem)return 1;
        if(!i || rem>sum[i] || rem%g[i])return 0;
        if(complete[i]){
            ++b.s.group_band_hits;
            return 1;
        }
        if(i==2)return TwoCounts(v[1],v[2],c[1],c[2]).hit(rem);
        if(!limit)return -1;
        --limit;
        ++b.s.group_nodes;
        U h=(rem^(rem>>31))*0x9e3779b97f4a7c15ULL ^ i*0xbf58476d1ce4e5b9ULL;
        Entry& e=table[h&(slots-1)];
        if(e.level==i && e.rem==rem){
            ++b.s.group_memo_hits;
            return 0;
        }
        U x=v[i],lo=rem>sum[i-1]?1+(rem-sum[i-1]-1)/x:0,hi=std::min(c[i],rem/x);
        U d=std::gcd(x,g[i-1]),period=g[i-1]/d;
        if(lo<=hi && rem%d==0){
            U first=lo;
            if(period>1){
                U r=mulmod((rem/d)%period,invmod(x/d,period),period),lr=lo%period;
                U gap=r>=lr?r-lr:period-(lr-r);
                if(gap>hi-lo){
                    e={rem,i};
                    return 0;
                }
                first+=gap;
            }
            U k=first+((hi-first)/period)*period;
            for(;;){
                int result=self(self,i-1,rem-k*x);
                if(result!=0)return result;
                if(k==first)break;
                if(!limit)return -1;
                --limit;
                ++b.s.group_nodes;
                k-=period;
            }
        }
        e={rem,i};
        return 0;
    };
    int r=visit(visit,n,t);
    if(r>=0)++b.s.group_certificates;
    return r;
}
// Larger cyclic exact reachability filter; missing residue is a proof.
inline int wide_residue(Input a,U t,U mod,Stats& z){
    if(mod<2 || mod>4096 || a.size()>4096)return -1;
    if(!t)return 1;
    U words=(mod+63)/64,goal=t%mod;
    if(!goal)return -1;
    std::array<U,64> bits{},next{};
    bits[0]=1;
    auto shift=[&](U s,bool left){
        U q=s/64,r=s%64;
        for(U j=0;j<words;++j){
            U x=bits[j];
            if(!x)continue;
            if(left){
                if(j+q<words)next[j+q]|=x<<r;
                if(r && j+q+1<words)next[j+q+1]|=x>>(64-r);
            }
            else {
                if(j>=q)next[j-q]|=x>>r;
                if(r && j>q)next[j-q-1]|=x<<(64-r);
            }
        }
    };
    for(U x:a)if(x && x<=t){
        if(x==t)return 1;
        U r=x%mod;
        if(!r)continue;
        next=bits;
        shift(r,true);
        shift(mod-r,false);
        if(mod%64)next[words-1]&=(U(1)<<(mod%64))-1;
        bits=next;
        ++z.wide_residue_steps;
        if((bits[goal/64]>>(goal%64))&1)return -1;
    }
    ++z.wide_residue_certificates;
    return 0;
}
// Only run an early wide sieve when sampled weights exhibit a narrow
// residue distribution. The full cyclic scan, never the sample, certifies.
inline int quick_wide(Input a,U t,Stats& z){
    if(a.size()<64 || a.size()>4096 || t<detail::wide_target)return -1;
    for(U m:{U(509),U(1021),U(4093)}){
        bool promising=true;
        for(U i:{U(0),U(1),U(2),U(a.size()/2),U(a.size()-1)}){
            U r=a[i]%m;
            if(std::min(r,m-r)>m/16){
                promising=false;
                break;
            }
        }
        if(promising){
            int c=wide_residue(a,t,m,z);
            if(c>=0)return c;
        }
    }
    return -1;
}
inline int search_portfolio(Input a,U t,Budget& b,bool late=false){
    if(a.size()<16 || a.size()>4096 || t<detail::structured_target || !std::is_sorted(a.begin(),
        a.end()))return -1;
    U n=a.size(),distinct=1,total=0;
    bool gap=false;
    if(!late && n<43 && a.front() && a.back()/a.front()<16)return -1;
    for(U i=0;i<n;++i){
        U x=a[i];
        if(i){
            distinct+=x!=a[i-1];
            gap|=i>=8 && x>total;
        }
        total+=std::min(x,t-total);
    }
    if(late){
        for(U m:{U(509),U(1021),U(4093)}){
            ++b.s.portfolio_attempts;
            int c=wide_residue(a,t,m,b.s);
            if(c>=0)return c;
        }
    }
    if(distinct<=128 && (late || gap || b.s.hierarchy_transforms || (n>=64 && distinct<=n/3))){
        ++b.s.portfolio_attempts;
        int c=grouped_search(a,t,b,late?50000:4000);
        if(c>=0)return c;
    }
    return -1;
}

// A small exceptional set outside a common modulus can be eliminated
// if exactly one subset of it is compatible with the target residue.
// A candidate modulus is only a hint; the full divisibility scan is proof.
inline int congruence_peel(U* a,U& n,U& t,Stats& z){
    if(n<8 || t<detail::structured_target)return -1;
    for(int pass=0;pass<4 && n>=8;++pass){
        U g1=a[0],g2=a[n-1];
        for(U i=1;i<4;++i){
            g1=std::gcd(g1,a[i]);
            g2=std::gcd(g2,a[n-1-i]);
        }
        bool changed=false;
        for(U g:{g1,g2}){
            if(g<=1)continue;
            std::array<U,8> ix{};
            U k=0;
            for(U i=0;i<n;++i)if(a[i]%g){
                if(k==ix.size()){
                    ++k;
                    break;
                }
                ix[k++]=i;
            }
            if(!k || k>ix.size())continue;
            U r=t%g,match=0,hits=0;
            if(k==1){
                U x=a[ix[0]];
                if(!r)hits=1;
                else if(r==x%g && x<=t){
                    hits=1;
                    match=x;
                }
            }
            else {
                auto visit=[&](auto&& self,U i,U sum)->void{
                    if(hits>1)return;
                    if(i==k){
                        if(sum%g==r){
                            ++hits;
                            match=sum;
                        }
                        return;
                    }
                    self(self,i+1,sum);
                    U x=a[ix[i]];
                    if(x<=t-sum)self(self,i+1,sum+x);
                };
                visit(visit,0,0);
            }
            if(!hits){
                ++z.congruence_rejections;
                return 0;
            }
            if(hits>1)continue;
            // Exactly one compatible subset: subtract its sum, discard all
            // exceptional items (both chosen and excluded), retain multiples.
            t-=match;
            U out=0;
            for(U i=0;i<n;++i)if(a[i]%g==0)a[out++]=a[i];
            n=out;
            z.congruence_peels+=k;
            changed=true;
            break;
        }
        if(!t)return 1;
        if(!changed)break;
    }
    return -1;
}
// Signed carry-free radix transform. Write x=qB+r with balanced
// residues. If total positive P plus total negative magnitude N < B,
// every subset's residual is in [-N,P], a unique representative mod B.
// Replacing B by P+N+1 is injective on the relevant residual interval.
// Arithmetic below uses the unsigned floor quotient to avoid overflow.
inline int radix(U* a,U n,U& t,Stats& z){
    if(n<3 || t<detail::wide_target || a[0]<256)return -1;
    U min=a[0],pow2=std::bit_floor(min),pow10=1;
    while(pow10<=min/10)pow10*=10;
    std::array<U,6> bases{min,pow2,pow10,pow2/2,
    pow2<=~U(0)/2?pow2*2:0,pow10<=~U(0)/10?pow10*10:0};
    U best=0,stride=0,bestt=t;
    for(U B:bases){
        if(B<256)continue;
        U P=0,N=0;
        bool valid=true;
        for(U i=0;i<n;++i){
            U r=a[i]%B;
            bool neg=r>B/2;
            U mag=neg?B-r:r;
            if(mag>=B-P-N){
                valid=false;
                break;
            }
            if(neg)N+=mag;
            else P+=mag;
        }
        if(!valid)continue;
        U rem=t%B,S=P+N+1,nt=0;
        if(rem<=P)nt=(t/B)*S+rem;
        else if(B-rem<=N)nt=(t/B)*S+(S-(B-rem));
        else {
            ++z.radix_rejections;
            return 0;
        }
        if(nt<bestt/2){
            best=B;
            stride=S;
            bestt=nt;
        }
    }
    if(best){
        for(U i=0;i<n;++i){
            U q=a[i]/best,r=a[i]%best;
            a[i]=q*stride+(r>best/2?stride-(best-r):r);
        }
        t=bestt;
        ++z.radix_compressions;
    }
    return -1;
}
// Greedy forced suffix: if all smaller items together cannot reach t,
// the current largest item is mandatory. Exact for nonnegative weights.
inline int force_suffix(U* a,U& n,U& t,Stats& z){
    U sum=0;
    for(U i=0;i<n;++i){
        if(a[i]>~U(0)-sum)return -1;
        sum+=a[i];
    }
    if(sum<t)return 0;
    while(n && t){
        U x=a[n-1];
        if(x>t){
            sum-=x;
            --n;
        }else if(sum-x<t){
            t-=x;
            sum-=x;
            --n;
            ++z.forced_items;
        }else break;
    }
    if(!t)return 1;
    if(sum<t || !n)return 0;
    return -1;
}
// Binary multiplicity grouping preserves every count in [0,c]. Counts
// above floor(t/x) cannot participate in a solution. Operates in place.
inline U group_duplicates(U* a,U n,U t,Stats& z){
    if(n<64)return n;
    U runs=1;
    for(U i=1;i<n;++i)runs+=a[i]!=a[i-1];
    if(runs>n/2)return n;
    U out=0;
    for(U i=0;i<n;){
        U x=a[i],j=i+1;
        while(j<n && a[j]==x)++j;
        if(x && x<=t){
            U c=std::min(j-i,t/x),k=1;
            while(c){
                U q=std::min(c,k);
                a[out++]=q*x;
                c-=q;
                if(c)k=std::min(k*2,c);
            }
        }
        i=j;
    }
    z.duplicate_items+=n-out;
    return out;
}
// A cyclic 64-bit reachability filter is a necessary (not sufficient)
// condition. Reaching the target residue is never a positive certificate.
inline bool residue64(Input a,U t){
    U d=1,bit=U(1)<<(t%64);
    if(d&bit)return true;
    for(U x:a)if(x && x<=t){
        d|=std::rotl(d,int(x%64));
        if(d&bit)return true;
    }
    return false;
}
// Exact low-cardinality certificate, sorted positive weights.
inline int small_cardinality(Input a,U t,Stats& z){
    if(!t)return 1;
    U k=0,sum=0;
    while(k<a.size() && k<4 && a[k]<=t-sum)sum+=a[k++];
    if(k>=4 || (k==3 && a.size()>1024))return -1;
    auto pair=[&](U i,U rem){
        if(i>=a.size())return false;
        U j=a.size()-1;
        while(i<j){
            if(a[j]>rem){
                --j;
                continue;
            }
            U need=rem-a[j];
            if(a[i]==need)return true;
            if(a[i]<need)++i;
            else --j;
        }
        return false;
    };
    bool hit=std::binary_search(a.begin(),a.end(),t);
    if(!hit && k>=2)hit=pair(0,t);
    if(!hit && k==3)for(U i=0;i+2<a.size() && a[i]<=t;++i){
        if(i && a[i]==a[i-1])continue;
        if(pair(i+1,t-a[i])){
            hit=true;
            break;
        }
    }
    ++z.cardinality_certificates;
    return hit;
}
// All x = base + g*q. Cardinality k is constrained modulo g/gcd(base,g).
// If unique, preserve quotient sum and cardinality in a smaller radix.
inline int affine(U* a,U n,U& t,Stats& z){
    if(n<3 || !t || a[0]==0 || a[n-1]>t)return -1;
    U base=a[0],g=0;
    for(U i=1;i<n && g!=1;++i)g=std::gcd(g,a[i]-base);
    if(!g)return t%base==0 && t/base<=n;
    if(g==1)return -1;
    U d=std::gcd(base,g);
    if(t%d){
        ++z.affine_rejections;
        return 0;
    }
    U period=g/d,lo=1+(t-1)/a[n-1],hi=std::min(n,t/base);
    if(lo>hi){
        ++z.affine_rejections;
        return 0;
    }
    U k=lo;
    if(period>1){
        U r=mulmod((t/d)%period,invmod(base/d,period),period),lr=lo%period;
        U delta=r>=lr?r-lr:period-(lr-r);
        if(delta>hi-lo){
            ++z.affine_rejections;
            return 0;
        }
        k+=delta;
    }
    if(period<=hi-k)return -1;
    if(k==n){
        U rem=t;
        for(U i=0;i<n;++i){
            if(a[i]>rem)return 0;
            rem-=a[i];
        }
        return rem==0;
    }
    U q=(t-k*base)/g;
    if(n==~U(0))return -1;
    U stride=n+1;
    if(q>(t-k)/stride)return -1;
    U nt=q*stride+k;
    if(nt>=t/2)return -1;
    if((a[n-1]-base)/g>(~U(0)-1)/stride)return -1;
    for(U i=0;i<n;++i)a[i]=((a[i]-base)/g)*stride+1;
    t=nt;
    ++z.affine_compressions;
    return -1;
}
inline U rotate_mod(U bits,U r,U mod){
    U mask=~U(0)>>(64-mod);
    r%=mod;
    return r?((bits<<r)|(bits>>(mod-r)))&mask:bits;
}
// Prefix/suffix modular reachability; impossible choices are fixed.
// Fixed stack scratch, saturated filters skip.
inline int modular_peel(U* a,U& n,U& t,Stats& z,U mod){
    if(n>256 || n<3 || !t || mod<2 || mod>64)return -1;
    std::array<U,257> pre{},neg{};
    U full=~U(0)>>(64-mod),goal=t%mod;
    pre[0]=1;
    for(U i=0;i<n;++i){
        pre[i+1]=pre[i]|rotate_mod(pre[i],a[i]%mod,mod);
        if(pre[i+1]==full)return -1;
    }
    if(!(pre[n]&(U(1)<<goal))){
        ++z.modular_rejections;
        return 0;
    }
    neg[n]=1;
    for(U i=n;i--;){
        neg[i]=neg[i+1]|rotate_mod(neg[i+1],(mod-a[i]%mod)%mod,mod);
    }
    U out=0,rem=t;
    for(U i=0;i<n;++i){
        U x=a[i],r=x%mod;
        bool exclude=bool(pre[i]&rotate_mod(neg[i+1],goal,mod));
        bool include=bool(pre[i]&rotate_mod(neg[i+1],(goal+mod-r)%mod,mod));
        if(!exclude && !include){
            ++z.modular_rejections;
            return 0;
        }
        if(!exclude){
            if(x>rem){
                ++z.modular_rejections;
                return 0;
            }
            rem-=x;
            ++z.modular_forced;
        }
        else if(!include){
            ++z.modular_forced;
        }
        else a[out++]=x;
    }
    n=out;
    t=rem;
    return t? -1:1;
}
// Bounded DFS with prefix sum and GCD. Exhaustion is inconclusive.
inline int bounded_search(Input a,U t,Stats& z,U limit=100000){
    if(a.size()>128)return -1;
    std::array<U,129> sum{},g{};
    U n=a.size();
    for(U i=0;i<n;++i){
        sum[i+1]=sum[i]+std::min(a[i],t-sum[i]);
        g[i+1]=std::gcd(g[i],a[i]);
    }
    auto visit=[&](auto&& self,U i,U rem)->int{
        if(!rem)return 1;
        if(!i || rem>sum[i] || (g[i] && rem%g[i]))return 0;
        if(!limit)return -1;
        --limit;
        ++z.bounded_nodes;
        U x=a[i-1];
        if(x<=rem){
            int r=self(self,i-1,rem-x);
            if(r!=0)return r;
        }
        return self(self,i-1,rem);
    };
    int r=visit(visit,n,t);
    if(r>=0)++z.bounded_certificates;
    return r;
}
}
