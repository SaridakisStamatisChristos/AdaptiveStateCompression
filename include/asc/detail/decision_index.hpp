#pragma once
namespace asc {
class DecisionIndex {
    friend struct detail::SymbolicKernel;
    friend class KnowledgeStore;
    friend class OrderedDecisionIndex;
    friend class AdaptiveSet;
    using Id=std::uint32_t;
    struct Node {
        Id lo,hi;
        unsigned level;
    };
    struct Memo {
        U key;
        Id value,epoch;
    };
    Stats st_{};
    SymbolicLimits limits_;
    Budget budget_;
    Array<Node> nodes_;
    Array<Id> unique_;
    Array<Memo> memo_;
    Id used_=0,root_=0,epoch_=0;
    U fuel_=0,collections_=0,bundles_=0;
    bool ready_=false;
    static U hash(U x){
        return detail::symbolic_hash(x);
    }
    void spend(){
        if(!fuel_){
            st_.limit_reason=LimitReason::fuel;
            throw Limit{LimitReason::fuel};
        }
        --fuel_;
    }
    unsigned level(Id i)const{
        return i<2?64:nodes_.p[i].level;
    }
    Id child(Id i,unsigned bit,unsigned lev)const{
        return level(i)==lev?(bit?nodes_.p[i].hi:nodes_.p[i].lo):i;
    }
    Id intern(unsigned lev,Id lo,Id hi){
        if(lo==hi)return lo;
        U j=hash((U(lo)<<32)^hi^U(lev)*0x9e3779b97f4a7c15ULL)&(unique_.capacity-1);
        while(unique_[j]){
            spend();
            Id id=unique_[j];
            const auto& n=nodes_[id];
            if(n.level==lev&&n.lo==lo&&n.hi==hi)return id;
            j=(j+1)&(unique_.capacity-1);
        }
        if(used_==nodes_.capacity){
            st_.limit_reason=LimitReason::node_limit;
            throw Limit{LimitReason::node_limit};
        }
        Id id=used_++;
        nodes_[id]={lo,hi,lev};
        unique_[j]=id;
        return id;
    }
    void next_epoch(){
        if(++epoch_==0){
            std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
            epoch_=1;
        }
    }
    Id shifted(Id id,unsigned lev,unsigned carry,U x){
        return detail::SymbolicKernel::shift(*this,id,lev,carry,x);
    }
    Id unite(Id a,Id b){
        return detail::SymbolicKernel::apply(*this,a,b,SetOp::unite);
    }
    Id sum_graph(Id a,Id b,unsigned lev,unsigned carry){
        return detail::SymbolicKernel::sum(*this,a,b,lev,carry);
    }
    Id apply_graph(Id a,Id b,SetOp op){
        return detail::SymbolicKernel::apply(*this,a,b,op);
    }
    Id import_graph(const DecisionIndex& src){
        Array<Id> map(budget_);
        map.reserve(src.used_);
        map[0]=0;
        map[1]=1;
        for(Id i=2;i<src.used_;++i){
            spend();
            const auto& n=src.nodes_.p[i];
            map[i]=intern(n.level,map[n.lo],map[n.hi]);
        }
        return map[src.root_];
    }
    void discard(){
        ready_=false;
        nodes_.clear();
        unique_.clear();
        memo_.clear();
        used_=root_=epoch_=0;
    }
    // All nonterminal edges point to older IDs. Collect only between
    // complete transitions, when root_ is the sole live root.
    void rebuild_unique(){
        std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
        for(Id id=2;id<used_;++id){
            const Node& n=nodes_[id];
            spend();
            U j=hash((U(n.lo)<<32)^n.hi^U(n.level)*0x9e3779b97f4a7c15ULL)&(unique_.capacity-1);
            while(unique_[j]){
                spend();
                j=(j+1)&(unique_.capacity-1);
            }
            unique_[j]=id;
        }
    }
    void collect(){
        ++collections_;
        std::fill_n(unique_.p.get(),used_,Id(0));
        auto mark=[&](auto&& self,Id i)->void{
            if(i<2||unique_[i])return;
            spend();
            unique_[i]=1;
            self(self,nodes_[i].lo);
            self(self,nodes_[i].hi);
        };
        mark(mark,root_);
        unique_[1]=1;
        Id next=2;
        for(Id i=2;i<used_;++i){
            spend();
            if(unique_[i]){
                Node n=nodes_[i];
                nodes_[next]={unique_[n.lo],unique_[n.hi],n.level};
                unique_[i]=next++;
            }
        }
        root_=unique_[root_];
        used_=next;
        rebuild_unique();
        next_epoch();
    }
    void transition(U x){
        if(!x||root_==1)return;
        if(used_>=nodes_.capacity/2)collect();
        next_epoch();
        Id shift=shifted(root_,0,0,x);
        next_epoch();
        root_=unite(root_,shift);
        ++bundles_;
    }
    // Binary multiplicity bundles preserve all attainable counts 0..m.
    // Restrict m to the maximum count representable in uint64.
    void process(Input a){
        if(a.size()<64){
            for(U x:a)transition(x);
            return;
        }
        Array<U> sorted(budget_);
        sorted.reserve(a.size());
        std::copy(a.begin(),a.end(),sorted.p.get());
        std::sort(sorted.p.get(),sorted.p.get()+a.size());
        for(U i=0;i<a.size()&&root_!=1;){
            U x=sorted[i],j=i+1;
            while(j<a.size()&&sorted[j]==x)++j;
            if(x){
                U left=std::min(j-i,~U(0)/x),k=1;
                while(left){
                    U take=std::min(k,left);
                    transition(x*take);
                    left-=take;
                    k*=2;
                }
            }
            i=j;
        }
    }
    void compact(){
        // Canonical low-before-high postorder; independent of build order.
        memo_.clear();
        std::fill_n(unique_.p.get(),used_,Id(0));
        U count=2;
        auto mark=[&](auto&& self,Id i)->void{
            if(i<2||unique_[i])return;
            unique_[i]=1;
            ++count;
            self(self,nodes_[i].lo);
            self(self,nodes_[i].hi);
        };
        mark(mark,root_);
        std::fill_n(unique_.p.get(),used_,Id(0));
        Array<Node> dst(budget_);
        dst.reserve(count);
        Id next=2;
        dst[0]={0,0,64};
        dst[1]={1,1,64};
        auto copy=[&](auto&& self,Id i)->Id{
            if(i<2)return i;
            if(unique_[i])return unique_[i];
            Node n=nodes_[i];
            Id lo=self(self,n.lo),hi=self(self,n.hi);
            Id v=next++;
            dst[v]={lo,hi,n.level};
            unique_[i]=v;
            return v;
        };
        root_=copy(copy,root_);
        nodes_.swap(dst);
        used_=next;
        unique_.clear();
    }
    static U get(std::span<const std::byte> in,U pos){
        U x=0;
        for(U j=0;j<8;++j)x|=U(std::to_integer<unsigned>(in[pos+j]))<<(8*j);
        return x;
    }
    public:
    explicit DecisionIndex(U cap=64ULL<<20,SymbolicLimits limits={}):limits_(limits),budget_{cap,
        st_},nodes_(budget_),unique_(budget_),memo_(budget_) {
    }
    DecisionIndex(const DecisionIndex&)=delete;
    DecisionIndex& operator=(const DecisionIndex&)=delete;
    void clear(){
        discard();
        st_={};
        collections_=bundles_=0;
    }
    bool build(Input a,U fuel=12000000){
        clear();
        if(a.size()>limits_.max_items){
            st_.limit_reason=LimitReason::item_limit;
            return false;
        }
        fuel_=fuel;
        // Reserve room for nodes, unique table, memo and final canonical copy.
        constexpr U stride=2*sizeof(Node)+2*sizeof(Id)+sizeof(Memo);
        U limit=std::bit_floor(std::min<U>(limits_.effective_max_nodes(),budget_.cap/stride));
        if(limit<128){
            st_.limit_reason=limits_.effective_max_nodes()<128
                ?LimitReason::node_limit:LimitReason::memory;
            return false;
        }
        for(U capacity=std::min<U>(1024,limit);;capacity=std::min(limit,capacity*4)){
            try{
                nodes_.reserve(capacity);
                unique_.reserve(2*capacity);
                memo_.reserve(capacity);
                std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
                std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
                used_=2;
                root_=1;
                epoch_=0;
                for(unsigned i=64;i--;)root_=intern(i,root_,0);
                process(a);
                compact();
                ready_=true;
                st_.limit_reason=LimitReason::none;
                return true;
            }catch(const Limit&){
            }catch(const std::bad_alloc&){
            }
            discard();
            if(capacity==limit||!fuel_){
                if(st_.limit_reason==LimitReason::node_limit
                    &&limit<std::bit_floor(limits_.effective_max_nodes()))st_.limit_reason
                        =LimitReason::memory;
                return false;
            }
        }
    }
    // Transactional extension: retain the original compact graph until commit.
    // On exhaustion, the old reachability function remains valid.
    bool append(Input a,U fuel=12000000){
        st_.limit_reason=LimitReason::none;
        if(!ready_){
            st_.limit_reason=LimitReason::unspecified;
            return false;
        }
        if(a.size()>limits_.max_items){
            st_.limit_reason=LimitReason::item_limit;
            return false;
        }
        if(root_<2||std::none_of(a.begin(),a.end(),[](U x){
            return x!=0;
        }))return true;
        Id old_used=used_,old_root=root_;
        U old_collections=collections_,old_bundles=bundles_;
        Array<Node> old(budget_);
        nodes_.swap(old);
        ready_=false;
        fuel_=fuel;
        constexpr U stride=2*sizeof(Node)+2*sizeof(Id)+sizeof(Memo);
        U limit=std::bit_floor(std::min<U>(limits_.effective_max_nodes(),
            (budget_.cap-st_.live)/stride));
        if(limit>=128&&old_used<=limit){
            for(U capacity=std::max<U>(std::min<U>(1024,limit),std::bit_ceil(U(old_used)));;
                capacity=std::min(limit,capacity*4)){
                try{
                    nodes_.reserve(capacity);
                    unique_.reserve(2*capacity);
                    memo_.reserve(capacity);
                    std::copy_n(old.p.get(),old_used,nodes_.p.get());
                    used_=old_used;
                    root_=old_root;
                    epoch_=0;
                    std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
                    rebuild_unique();
                    process(a);
                    compact();
                    ready_=true;
                    st_.limit_reason=LimitReason::none;
                    return true;
                }catch(const Limit&){
                }catch(const std::bad_alloc&){
                }
                discard();
                if(capacity==limit||!fuel_)break;
            }
        }
        nodes_.swap(old);
        used_=old_used;
        root_=old_root;
        ready_=true;
        collections_=old_collections;
        bundles_=old_bundles;
        if(st_.limit_reason==LimitReason::node_limit&&limit<std::bit_floor(limits_.
            effective_max_nodes()))
            st_.limit_reason=LimitReason::memory;
        if(st_.limit_reason==LimitReason::none)st_.limit_reason=LimitReason::memory;
        return false;
    }
    // Compose two immutable functions; inputs may alias each other but not
    // the destination. On non-alias failure the destination is invalidated.
    // All allocations of the destination are budgeted; source storage is external.
    bool compose(const DecisionIndex& a,const DecisionIndex& b,SetOp op,U fuel=12000000){
        if(this==&a||this==&b)return false;
        clear();
        if(!a.ready_||!b.ready_|| !detail::valid_set_op(op))return false;
        fuel_=fuel;
        constexpr U stride=2*sizeof(Node)+2*sizeof(Id)+sizeof(Memo);
        U limit=std::bit_floor(std::min<U>(limits_.effective_max_nodes(),budget_.cap/stride));
        if(limit<128){
            st_.limit_reason=limits_.effective_max_nodes()<128
                ?LimitReason::node_limit:LimitReason::memory;
            return false;
        }
        for(U capacity=std::min<U>(1024,limit);;capacity=std::min(limit,capacity*4)){
            try{
                nodes_.reserve(capacity);
                unique_.reserve(2*capacity);
                memo_.reserve(capacity);
                std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
                std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
                used_=2;
                epoch_=0;
                Id x=import_graph(a),y=(&a==&b)?x:import_graph(b);
                next_epoch();
                if(op==SetOp::unite)root_=unite(x,y);
                else if(op==SetOp::minkowski)root_=sum_graph(x,y,0,0);
                else root_=apply_graph(x,y,op);
                compact();
                ready_=true;
                st_.limit_reason=LimitReason::none;
                return true;
            }catch(const Limit&){
            }catch(const std::bad_alloc&){
            }
            discard();
            if(capacity==limit||!fuel_){
                if(st_.limit_reason==LimitReason::node_limit
                    &&limit<std::bit_floor(limits_.effective_max_nodes()))st_.limit_reason
                        =LimitReason::memory;
                return false;
            }
        }
    }
    // Solve a+b=target over two compiled sets without building their sum.
    // Direct-mapped negative memo is fixed stack storage; collisions only
    // forget certificates. Failure/exhaustion does not mutate either graph.
    static Answer split_sum(const DecisionIndex& lhs,const DecisionIndex& rhs,U target,U& left,
        U& right,
        U fuel,LimitReason* reason){
        if(reason)*reason=LimitReason::none;
        left=right=0;
        if(&left==&right)return Answer::invalid;
        if(!lhs.ready_||!rhs.ready_){
            if(reason)*reason=LimitReason::unspecified;
            return Answer::resource;
        }
        std::array<U,1024> negative{};
        auto walk=[&](auto&& self,Id lhs_node,Id rhs_node,unsigned level,unsigned carry)->bool{
            if(!fuel)throw Limit{LimitReason::fuel};
            --fuel;
            if(!lhs_node||!rhs_node)return false;
            if(level==64)return carry==0;
            U key=detail::pair_state_key(lhs_node,rhs_node,level,carry);
            ++key;
            U slot=hash(key)&(negative.size()-1);
            if(negative[slot]==key)return false;
            unsigned target_bit=unsigned((target>>level)&1);
            for(unsigned lhs_bit=0;lhs_bit<2;++lhs_bit){
                unsigned rhs_bit=target_bit^lhs_bit^carry;
                if(self(self,lhs.child(lhs_node,lhs_bit,level),rhs.child(rhs_node,rhs_bit,level),
                    level+1,(lhs_bit+rhs_bit+carry)>>1)){
                    left|=U(lhs_bit)<<level;
                    right|=U(rhs_bit)<<level;
                    return true;
                }
            }
            negative[slot]=key;
            return false;
        };
        try{
            return walk(walk,lhs.root_,rhs.root_,0,0)?Answer::yes:Answer::no;
        }catch(const Limit& e){
            if(reason)*reason=e.reason;
            left=right=0;
            return Answer::resource;
        }
    }
    static Answer split_sum(const DecisionIndex& a,const DecisionIndex& b,U target,U& left,U& right,
        U fuel=1000000){
        return split_sum(a,b,target,left,right,fuel,nullptr);
    }
    U collections()const{
        return collections_;
    }
    U transitions()const{
        return bundles_;
    }
    // Count distinct representable uint64 sums; full denotes exactly 2^64.
    // Temporary DP space is charged to the same budget as the graph.
    bool cardinality(U& value,bool& full){
        value=0;
        full=false;
        st_.limit_reason=LimitReason::none;
        if(!ready_){st_.limit_reason=LimitReason::unspecified;return false;}
        if(root_==1){
            full=true;
            return true;
        }
        if(root_==0)return true;
        try{
            Array<U> counts(budget_);
            counts.reserve(used_);
            counts[0]=counts[1]=0;
            auto extended=[&](Id id,unsigned start)->U{
                if(!id)return 0;
                if(id==1)return U(1)<<(64-start);
                // start >= 1
                return counts[id]<<(level(id)-start);
            };
            for(Id i=2;i<used_;++i){
                const Node& n=nodes_[i];
                counts[i]=extended(n.lo,n.level+1)+extended(n.hi,n.level+1);
            }
            value=counts[root_]<<level(root_);
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        return false;
    }
    Answer query(U target)const{
        if(!ready_)return Answer::resource;
        Id node_id=root_;
        while(node_id>=2){
            const auto& node=nodes_.p[node_id];
            node_id=((target>>node.level)&1)?node.hi:node.lo;
        }
        return node_id?Answer::yes:Answer::no;
    }
    SymbolicLimits symbolic_limits()const noexcept{
        return limits_;
    }
    LimitReason limit_reason()const{
        return st_.limit_reason;
    }
    bool ready()const{
        return ready_;
    }
    U nodes()const{
        return ready_?used_-2:0;
    }
    U live_heap()const{
        return st_.live;
    }
    U peak_heap()const{
        return st_.peak;
    }
    // Canonical function equivalence, not identity of the input multisets.
    Answer equivalent(const DecisionIndex& other)const{
        if(!ready_||!other.ready_)return Answer::resource;
        if(used_!=other.used_||root_!=other.root_)return Answer::no;
        for(Id i=2;i<used_;++i){
            const auto& a=nodes_.p[i];
            const auto& b=other.nodes_.p[i];
            if(a.level!=b.level||a.lo!=b.lo||a.hi!=b.hi)return Answer::no;
        }
        return Answer::yes;
    }
    // Canonical snapshot. Verification rebuilds from the original weights:
    // a structurally valid but semantically forged diagram cannot be trusted.
    U snapshot_size()const{
        return ready_?24+24*U(used_-2):0;
    }
    bool write(std::span<std::byte> out)const{
        if(!ready_||out.size()!=snapshot_size())return false;
        auto put=[&](U pos,U x){
            for(U j=0;j<8;++j)out[pos+j]=std::byte((x>>(8*j))&255);
        };
        put(0,query(0)==Answer::yes?0x31444442435341ULL:0x32444442435341ULL);
        put(8,used_);
        put(16,root_);
        for(U i=2;i<used_;++i){
            U p=24+24*(i-2);
            const auto& n=nodes_.p[i];
            put(p,n.level);
            put(p+8,n.lo);
            put(p+16,n.hi);
        }
        return true;
    }
    // Build an arbitrary union of lattice intervals by symbolic binary
    // multiplicity bundles. All q*stride products are validated first.
    bool build_lattice_ranges(std::span<const Run> ranges,U stride,U fuel=12000000){
        clear();
        if(!stride)return false;
        U bound=~U(0)/stride;
        for(auto r:ranges)if(r.lo>r.hi||r.hi>bound)return false;
        fuel_=fuel;
        constexpr U unit=2*sizeof(Node)+2*sizeof(Id)+sizeof(Memo);
        U limit=std::bit_floor(std::min<U>(limits_.effective_max_nodes(),budget_.cap/unit));
        if(limit<128){
            st_.limit_reason=limits_.effective_max_nodes()<128
                ?LimitReason::node_limit:LimitReason::memory;
            return false;
        }
        for(U capacity=std::min<U>(1024,limit);;capacity=std::min(limit,capacity*4)){
            try{
                nodes_.reserve(capacity);
                unique_.reserve(2*capacity);
                memo_.reserve(capacity);
                std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
                std::fill_n(memo_.p.get(),memo_.capacity,Memo{});
                used_=2;
                epoch_=0;
                Id zero=1;
                for(unsigned i=64;i--;)zero=intern(i,zero,0);
                Id acc=0;
                for(auto r:ranges){
                    spend();
                    if(r.lo==0&&r.hi==~U(0)&&stride==1){
                        acc=1;
                        break;
                    }
                    Id band=zero;
                    U left=r.hi-r.lo,k=1;
                    while(left){
                        U take=std::min(k,left);
                        next_epoch();
                        Id shift=shifted(band,0,0,take*stride);
                        next_epoch();
                        band=unite(band,shift);
                        left-=take;
                        if(left)k=std::min(k,~U(0)/2)*2;
                    }
                    if(r.lo){
                        next_epoch();
                        band=shifted(band,0,0,r.lo*stride);
                    }
                    next_epoch();
                    acc=unite(acc,band);
                    if(acc==1)break;
                }
                root_=acc;
                compact();
                ready_=true;
                st_.limit_reason=LimitReason::none;
                return true;
            }catch(const Limit&){
            }catch(const std::bad_alloc&){
            }
            discard();
            if(capacity==limit||!fuel_){
                if(st_.limit_reason==LimitReason::node_limit
                    &&limit<std::bit_floor(limits_.effective_max_nodes()))st_.limit_reason
                        =LimitReason::memory;
                return false;
            }
        }
    }
    bool copy_graph(const DecisionIndex& src,U fuel=12000000){
        if(this==&src)return false;
        clear();
        if(!src.ready_)return false;
        if(src.used_>limits_.effective_max_nodes()){
            st_.limit_reason=LimitReason::node_limit;
            return false;
        }
        if(src.used_>fuel){
            st_.limit_reason=LimitReason::fuel;
            return false;
        }
        try{
            nodes_.reserve(src.used_);
            std::copy_n(src.nodes_.p.get(),src.used_,nodes_.p.get());
            used_=src.used_;
            root_=src.root_;
            ready_=true;
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        return false;
    }
    // Fast restoration of a TRUSTED snapshot. Structural validation is not
    // authentication or proof that this graph represents specific weights.
    // Use verify_snapshot(weights, bytes) for untrusted provenance.
    bool restore_trusted_snapshot(std::span<const std::byte> in,U fuel=12000000){
        clear();
        fuel_=fuel;
        if(in.size()<24)return false;
        U tag=get(in,0);
        if(tag!=0x31444442435341ULL&&tag!=0x32444442435341ULL)return false;
        U n=get(in,8),r=get(in,16);
        if(n>limits_.effective_max_nodes()){
            st_.limit_reason=LimitReason::node_limit;
            return false;
        }
        if(n<2||in.size()!=24+24*(n-2)||r>=n)return false;
        try{
            nodes_.reserve(n);
            unique_.reserve(2*std::bit_ceil(n));
            std::fill_n(unique_.p.get(),unique_.capacity,Id(0));
            used_=2;
            nodes_[0]={0,0,64};
            nodes_[1]={1,1,64};
            for(U i=2;i<n;++i){
                U p=24+24*(i-2),lev=get(in,p),lo=get(in,p+8),hi=get(in,p+16);
                spend();
                if(lev>=64||lo>=i||hi>=i||lo==hi||level(Id(lo))<=lev||level(Id(hi))
                    <=lev)throw Limit{};
                if(intern(unsigned(lev),Id(lo),Id(hi))!=i)throw Limit{};
            }
            root_=Id(r);
            std::fill_n(unique_.p.get(),used_,Id(0));
            Id next=2;
            auto check=[&](auto&& self,Id i)->void{
                if(i<2||unique_[i])return;
                spend();
                unique_[i]=1;
                self(self,nodes_[i].lo);
                self(self,nodes_[i].hi);
                if(i!=next++)throw Limit{};
            };
            check(check,root_);
            if(next!=used_)throw Limit{};
            unique_.clear();
            ready_=true;
            if((query(0)==Answer::yes)!=(tag==0x31444442435341ULL))throw Limit{};
            return true;
        }catch(const Limit&){
        }catch(const std::bad_alloc&){
        }
        discard();
        return false;
    }
    bool verify_snapshot(Input a,std::span<const std::byte> in,U fuel=12000000){
        clear();
        if(in.size()<24||get(in,0)!=0x31444442435341ULL)return false;
        U n=get(in,8);
        if(n>limits_.effective_max_nodes()){
            st_.limit_reason=LimitReason::node_limit;
            return false;
        }
        if(n<2||in.size()!=24+24*(n-2)||get(in,16)>=n)return false;
        if(!build(a,fuel))return false;
        bool ok=n==used_&&get(in,16)==root_;
        for(U i=2;ok&&i<n;++i){
            U p=24+24*(i-2);
            const auto& v=nodes_.p[i];
            ok=get(in,p)==v.level&&get(in,p+8)==v.lo&&get(in,p+16)==v.hi;
        }
        if(!ok){
            U peak=st_.peak;
            clear();
            st_.peak=peak;
        }
        return ok;
    }
};
}
