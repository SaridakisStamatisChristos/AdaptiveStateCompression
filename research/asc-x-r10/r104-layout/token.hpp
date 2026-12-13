#pragma once
#include "../r104-inline-cache/session.hpp"
namespace ascx::r104ao {
class TokenSpace {
    std::atomic<U> next_;
public:
    explicit TokenSpace(U start=1) noexcept:next_(start){}
    U reserve(size_t limit){if(limit>=(size_t(1)<<30))throw AlgebraResource{};U span=std::max<U>(1,limit),n=next_.load(std::memory_order_relaxed);for(;;){if(span>MAX-n)throw AlgebraResource{};if(next_.compare_exchange_weak(n,n+span,std::memory_order_relaxed))return n;}}
};
inline TokenSpace tokens;
}
