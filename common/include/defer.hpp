#pragma once
#include <utility>

template<class F>
class defer {
    [[no_unique_address]] F f;
public:
    defer(F&& f): f(std::forward<F>(f)){}
    defer(const defer&) = delete;
    ~defer() { std::invoke(f); }  
};

template<class F>
defer(F&&) -> defer<F>;