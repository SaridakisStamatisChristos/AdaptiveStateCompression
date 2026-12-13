#pragma once
#include "offset_dag_r1.hpp"
#include <memory>
namespace ascx {
// Single-threaded persistent manager. Handles keep their arena alive; raw refs
// never cross the public API. Logical resource ceilings, not allocator limits.
class SharedDag {
    std::shared_ptr<od::Arena> arena_;
public:
    class Handle {
        std::shared_ptr<od::Arena> arena_; od::Ref ref_;
        Handle(std::shared_ptr<od::Arena> a,od::Ref r):arena_(std::move(a)),ref_(r){}
        friend class SharedDag;
    public:
        bool query(od::U x)const{if(!arena_)throw std::logic_error("moved handle");return arena_->query(ref_,x); }
        od::W count()const{if(!arena_)throw std::logic_error("moved handle");return arena_->count(ref_); }
        bool same(const Handle& b)const{return arena_==b.arena_&&ref_==b.ref_;}
    };
    explicit SharedDag(std::size_t nodes=2000000,std::size_t memo=4000000):arena_(std::make_shared<od::Arena>(nodes,memo)){}
    Handle build(const std::vector<od::U>& w,od::U fuel=100000000){arena_->budget(fuel);return Handle(arena_,arena_->build(w));}
    Handle values(std::vector<od::U> w,od::U fuel=100000000){arena_->budget(fuel);return Handle(arena_,arena_->from_values(std::move(w)));}
    Handle compose(const Handle&a,const Handle&b,unsigned op,od::U fuel=100000000){if(a.arena_!=arena_||b.arena_!=arena_)throw std::invalid_argument("foreign handle");arena_->budget(fuel);return Handle(arena_,arena_->compose(a.ref_,b.ref_,op));}
    Handle import(const Handle& h,od::U fuel=100000000){if(!h.arena_)throw std::invalid_argument("invalid handle");arena_->budget(fuel);return Handle(arena_,arena_->import(*h.arena_,h.ref_));}
    void clear_memo(){arena_->clear_memo();}
    std::size_t nodes()const{return arena_->allocated();}
    std::size_t memo()const{return arena_->cached();}
};
}
