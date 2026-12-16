#pragma once

template<class F...>
struct overload : public F... {
    using F::operator()...;
};

template<class F>
struct overload(F...) -> overload<F...>;