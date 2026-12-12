#pragma once
namespace asc {
// Modular decomposition. Solve the divisible core once; query all
// compatible exceptional subsets in quotient space.
inline int residue_join(Input a,U t,Budget& b,U g){
    if(g<16 || t/g>detail::quotient_span_limit || t<g)return -1;
    std::array<U,16> out{};
    U k=0,core=0,reach=0,q=t/g;
    for(U x:a)if(x && x<=t){
        if(x%g){
            if(k==out.size())return -1;
            out[k++]=x;
        }else{
            ++core;
            reach+=std::min(q-reach,x/g);
        }
    }
    if(!k || core<8 || core<2*k)return -1;
    U cap=reach;
    U candidates=0,maxquery=0;
    bool hit=false;
    auto visit=[&](auto&& self,U i,U sum,auto&& query)->void{
        if(hit)return;
        if(i==k){
            U rem=t-sum;
            if(rem%g==0 && rem/g<=cap){
                ++candidates;
                if(query(rem/g))hit=true;
            }
            return;
        }
        self(self,i+1,sum,query);
        if(out[i]<=t-sum)self(self,i+1,sum+out[i],query);
    };
    visit(visit,0,0,[&](U v){
        maxquery=std::max(maxquery,v);
        return v==0;
    });
    if(hit){
        ++b.s.join_certificates;
        return 1;
    }
    if(!candidates){
        ++b.s.join_certificates;
        return 0;
    }
    cap=maxquery;
    if(!b.fits(cap/64+1,8) || core>b.work_limit/(cap/64+1))return -1;
    Bits bits(b,cap);
    bits.init();
    for(U x:a)if(x && x<=t && x%g==0 && x/g<=cap){
        bits.step(x/g);
        ++b.s.join_steps;
    }
    candidates=0;
    visit(visit,0,0,[&](U v){
        return (bits.d[v/64]>>(v%64))&1;
    });
    ++b.s.join_certificates;
    return hit?1:0;
}
// A plan encodes x=B*q+D*r as x'=S*q+r, S=1+sum(r_i).
// Every possible subset has residual < S, so the two coordinates are
// recoverable. All compatible target pairs are queried (not just one).
struct DigitPlan {
    U base=0,scale=0,stride=0,first=0,last=0,period=0,span=0;
    bool active=false;
    U encode(U x)const{
        return (x/base)*stride+(x%base)/scale;
    }
    U target(U t,U r)const{
        return ((t-scale*r)/base)*stride+r;
    }
};
// Return 0 for exact rejection, -1 otherwise. A populated plan is usable.
inline int digit_plan(Input a,U t,U base,DigitPlan& plan){
    plan={};
    if(base<16 || base>t || !t)return -1;
    U d=0;
    for(U x:a)if(x && x<=t){
        d=std::gcd(d,x%base);
        if(d==1)break;
    }
    if(!d)return -1;
    // ordinary gcd reduction owns this case
    U R=0;
    for(U x:a)if(x && x<=t){
        U r=(x%base)/d;
        if(r>=base-1-R)return -1;
        // strict stride < base, overflow-free
        R+=r;
    }
    U g=std::gcd(base,d);
    if(t%g)return 0;
    U period=base/g,hi=std::min(R,t/d);
    U first=period==1?0:mulmod((t/g)%period,invmod(d/g,period),period);
    if(first>hi)return 0;
    U last=first+((hi-first)/period)*period;
    DigitPlan p{base,d,R+1,first,last,period,0,true};
    p.span=std::max(p.target(t,first),p.target(t,last));
    if(p.span>=t/2)return -1;
    plan=p;
    return -1;
}
// Boolean generating function product: multiply by (1+z^encoded_weight)
// for each element, truncate at largest target coefficient. Test all valid
// coordinate pairs. Work/space limits are not negative certificates.
inline int digit_execute(Input a,U t,const DigitPlan& p,Budget& b){
    if(!p.active)return -1;
    U words=p.span/64+1;
    if(!b.fits(words,8) || a.size()>b.work_limit/words || (p.last-p.first)/p.period>=1000000)return
        -1;
    Bits bits(b,p.span);
    bits.init();
    for(U x:a)if(x && x<=t){
        U y=p.encode(x);
        if(y && y<=p.span){
            bits.step(y);
            ++b.s.digit_steps;
        }
    }
    ++b.s.digit_certificates;
    for(U r=p.first;;r+=p.period){
        U y=p.target(t,r);
        if((bits.d[y/64]>>(y%64))&1)return 1;
        if(r==p.last)break;
    }
    return 0;
}
// Bounded min-plus residue generating function. For each residue retain the
// smallest reachable sum <= target. Minimum dominance is exact for future
// nonnegative additions. Missing target residue => no; equality => yes.
inline int min_residue(Input a,U t,U mod,Stats& z){
    if(mod<2 || mod>257 || a.size()>512)return -1;
    if(!t)return 1;
    std::array<U,257> v{},next{};
    std::array<bool,257> seen{},ns{};
    seen[0]=true;
    U goal=t%mod;
    for(U x:a)if(x && x<=t){
        U r=x%mod;
        if(!r && x!=t)continue;
        if(x==t){
            ++z.residue_bound_certificates;
            return 1;
        }
        next=v;
        ns=seen;
        for(U j=0;j<mod;++j)if(seen[j] && x<=t-v[j]){
            U k=j+r;
            if(k>=mod)k-=mod;
            U sum=v[j]+x;
            if(!ns[k] || sum<next[k]){
                ns[k]=true;
                next[k]=sum;
            }
        }
        v=next;
        seen=ns;
        ++z.residue_bound_steps;
        // A minimum equal to target is already an exact subset witness.
        if(seen[goal] && v[goal]==t){
            ++z.residue_bound_certificates;
            return 1;
        }
        // If every residue has a witness <= target, minima can only shrink.
        // This filter can no longer reject, but could still accept via a
        // first exact minimum; the above check already tests that case.
        if(seen[goal] && v[goal]<t)return -1;
    }
    if(!seen[goal]){
        ++z.residue_bound_certificates;
        return 0;
    }
    return -1;
}
// Bidirectional min-residue bounds using the complement when the total fits.
inline int residue_bounds(Input a,U t,U mod,Stats& z){
    int c=min_residue(a,t,mod,z);
    if(c>=0)return c;
    U total=0;
    for(U x:a){
        if(x>~U(0)-total)return -1;
        total+=x;
    }
    if(total<t)return 0;
    if(total-t==t)return -1;
    return min_residue(a,total-t,mod,z);
}
// GCD of all other items yields exact necessary include/exclude constraints.
// Prefix/suffix gcd avoids O(n^2) rescans. Only remove globally forced items.
inline int gcd_propagate(U* a,U& n,U& t,Stats& z){
    if(n<4 || n>256 || !t)return -1;
    if(std::gcd(a[0],a[1])==1 && std::gcd(a[n-2],a[n-1])==1)return -1;
    std::array<U,257> prefix{},suffix{};
    for(U i=0;i<n;++i)prefix[i+1]=std::gcd(prefix[i],a[i]);
    for(U i=n;i--;)suffix[i]=std::gcd(suffix[i+1],a[i]);
    U out=0,rem=t;
    for(U i=0;i<n;++i){
        U x=a[i],g=std::gcd(prefix[i],suffix[i+1]);
        bool exclude=g?t%g==0:t==0;
        bool include=x<=t && (g?(t-x)%g==0:t==x);
        if(!exclude && !include){
            ++z.gcd_choice_rejections;
            return 0;
        }
        if(!exclude){
            if(x>rem){
                ++z.gcd_choice_rejections;
                return 0;
            }
            rem-=x;
            ++z.gcd_choice_forced;
        }
        else if(!include){
            ++z.gcd_choice_forced;
        }
        else a[out++]=x;
    }
    n=out;
    t=rem;
    if(!t)return 1;
    if(!n)return 0;
    return -1;
}

inline int discover_join(Input a,U t,Budget& b){
    U n=a.size();
    if(n<24 || t<detail::structured_target)return -1;
    std::array<U,3> starts{0,n/2,n-4},seen{};
    U count=0;
    for(U start:starts){
        U g=a[start];
        for(U j=1;j<4 && g>=16;++j)g=std::gcd(g,a[start+j]);
        if(g<16 || std::find(seen.begin(),seen.begin()+count,g)!=seen.begin()+count)continue;
        seen[count++]=g;
        int c=residue_join(a,t,b,g);
        if(c>=0)return c;
        if(g>=65 && g<=257 && n<=256){
            c=residue_bounds(a,t,g,b.s);
            if(c>=0)return c;
        }
    }
    return -1;
}

// Candidate generation from dominant divisors and local affine gaps.
// Plan selection is deterministic and cost-aware; failure never rejects.
inline int plan_digits(U* a,U& n,U& t,Budget& b){
    while(n && a[n-1]>t)--n;
    if(n<24 || n>4096 || t<detail::wide_target)return -1;
    Input in{a,static_cast<std::size_t>(n)};
    std::array<U,6> candidates{};
    U count=0;
    for(U start:{U(0),n/2,n-4}){
        U g=a[start];
        for(U j=1;j<4 && g>=16;++j)g=std::gcd(g,a[start+j]);
        if(g>=detail::minimum_scale)candidates[count++]=g;
        U h=0;
        for(U j=1;j<4;++j)h=std::gcd(h,a[start+j]-a[start]);
        if(h>=detail::minimum_scale)candidates[count++]=h;
    }
    DigitPlan best{};
    for(U i=0;i<count;++i){
        U g=candidates[i];
        if(std::find(candidates.begin(),candidates.begin()+i,g)!=candidates.begin()+i)continue;
        // Uniform nonzero sampled residues favor the existing affine solver.
        U r=a[0]%g;
        if(r && a[n/2]%g==r && a[n-1]%g==r)continue;
        DigitPlan p;
        int c=digit_plan(in,t,g,p);
        ++b.s.digit_plans;
        if(c==0){
            ++b.s.digit_rejections;
            return 0;
        }
        if(!p.active)continue;
        U words=p.span/64+1;
        if(p.first!=p.last && (!b.fits(words,8) || n>b.work_limit/words))continue;
        if(!best.active || p.span<best.span)best=p;
    }
    if(!best.active)return -1;
    if(best.first!=best.last)return digit_execute(in,t,best,b);
    for(U i=0;i<n;++i)a[i]=best.encode(a[i]);
    t=best.span;
    // Every remainder is less than the stride, so order is preserved.
    ++b.s.digit_transforms;
    return -1;
}
// Three-coordinate plan: x = B*q + C*r + D*s, where q=floor(x/B),
// r=floor((x%B)/C), s=(x%B%C)/D. All coordinates nonnegative.
// Targets are exhaustively enumerated by the bounded low coordinate and
// the linear congruence C*r == T-D*s (mod B). Packed coordinates are injective.
struct HierarchyPlan {
    U B=0,C=0,D=0,rs=0,qs=0,span=0,count=0;
    std::array<U,256> goals{};
    U encode(U x)const{
        return (x/B)*qs+((x%B)/C)*rs+(x%B%C)/D;
    }
};
inline int hierarchy_plan(Input a,U t,U B,U C,HierarchyPlan& p){
    p={};
    if(!t || C<16 || B<=C || B>t || a.size()>4096)return -1;
    U D=0,R=0,S=0;
    for(U x:a)if(x && x<=t){
        D=std::gcd(D,x%B%C);
        U r=x%B/C;
        if(r>4096-R)return -1;
        R+=r;
    }
    if(!D || !R)return -1;
    for(U x:a)if(x && x<=t){
        U s=(x%B%C)/D;
        if(s>4096-S)return -1;
        S+=s;
    }
    if(!S || S+1>C || (R+1)*(S+1)>B)return -1;
    p.B=B;
    p.C=C;
    p.D=D;
    p.rs=S+1;
    p.qs=(R+1)*p.rs;
    U g=std::gcd(C,B),period=B/g,inv=period>1?invmod(C/g,period):0;
    U g0=std::gcd(g,D);
    if(t%g0)return 0;
    U maxs=std::min(S,t/D),step=g/g0;
    U s=step==1?0:mulmod((t/g0)%step,invmod(D/g0,step),step);
    if(s>maxs)return 0;
    for(;;){
        U rem=t-s*D,hi=std::min(R,rem/C),r=period==1?0:mulmod((rem/g)%period,inv,period);
        if(r<=hi)for(;;){
            if(p.count==p.goals.size()){
                p.count=0;
                return -1;
            }
            U q=(rem-C*r)/B,y=q*p.qs+r*p.rs+s;
            p.goals[p.count++]=y;
            p.span=std::max(p.span,y);
            if(period>hi-r)break;
            r+=period;
        }
        if(step>maxs-s)break;
        s+=step;
    }
    if(!p.count)return 0;
    if(p.span>=t/2){
        p.count=0;
        return -1;
    }
    return -1;
}
inline int hierarchy_execute(Input a,U t,const HierarchyPlan& p,Budget& b){
    if(!p.count)return -1;
    U words=p.span/64+1;
    if(!b.fits(words,8) || a.size()>b.work_limit/words)return -1;
    Bits bits(b,p.span);
    bits.init();
    for(U x:a)if(x && x<=t){
        U y=p.encode(x);
        if(y && y<=p.span){
            bits.step(y);
            ++b.s.hierarchy_steps;
        }
    }
    ++b.s.hierarchy_certificates;
    for(U i=0;i<p.count;++i){
        U y=p.goals[i];
        if((bits.d[y/64]>>(y%64))&1)return 1;
    }
    return 0;
}
// Infer nested bases from exact local divisibility and residual differences.
// A heuristic candidate cannot reject without a complete mathematical scan.
inline int discover_hierarchy(U* a,U& n,U& t,Budget& b){
    while(n && a[n-1]>t)--n;
    if(n<24 || n>4096 || t<detail::wide_target)return -1;
    Input in{a,static_cast<std::size_t>(n)};
    std::array<U,6> bases{};
    U nb=0;
    auto add=[](auto& arr,U& sz,U x){
        if(x>=16 && sz<arr.size() && std::find(arr.begin(),arr.begin()+sz,
            x)==arr.begin()+sz)arr[sz++]=x;
    };
    for(U start:{U(0),n/2,n-4}){
        U g=a[start],d=0;
        for(U j=1;j<4;++j){
            g=std::gcd(g,a[start+j]);
            d=std::gcd(d,a[start+j]-a[start]);
        }
        if(g>=detail::minimum_scale)add(bases,nb,g);
        if(d>=detail::minimum_scale)add(bases,nb,d);
    }
    HierarchyPlan best{};
    for(U k=0;k<nb;++k){
        U B=bases[k];
        if(B>t)continue;
        U r0=a[0]%B;
        if(r0 && a[n/2]%B==r0 && a[n-1]%B==r0)continue;
        std::array<U,48> rem{};
        U nr=0;
        for(U x:in)if(x<=t && x%B){
            rem[nr++]=x%B;
            if(nr==rem.size())break;
        }
        if(nr<4)continue;
        std::array<U,12> cs{};
        U nc=0;
        auto sample=[&](){
            for(U start:{U(0),nr/2,nr-4}){
                if(start+4>nr)continue;
                U g=rem[start],d=0;
                for(U j=1;j<4;++j){
                    g=std::gcd(g,rem[start+j]);
                    U x=rem[start+j];
                    d=std::gcd(d,x>=rem[start]?x-rem[start]:rem[start]-x);
                }
                add(cs,nc,g);
                add(cs,nc,d);
            }
        };
        sample();
        std::sort(rem.begin(),rem.begin()+nr);
        sample();
        for(U j=0;j<nc;++j){
            HierarchyPlan p;
            int c=hierarchy_plan(in,t,B,cs[j],p);
            ++b.s.hierarchy_plans;
            if(c==0){
                ++b.s.hierarchy_rejections;
                return 0;
            }
            if(!p.count)continue;
            U words=p.span/64+1;
            if(p.count>1 && (!b.fits(words,8) || n>b.work_limit/words))continue;
            if(!best.count || p.span<best.span)best=p;
        }
    }
    if(!best.count)return -1;
    if(best.count>1)return hierarchy_execute(in,t,best,b);
    for(U i=0;i<n;++i)a[i]=best.encode(a[i]);
    std::sort(a,a+n);
    t=best.span;
    ++b.s.hierarchy_transforms;
    return -1;
}

}
