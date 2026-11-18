#pragma once
#include <cstddef>
#include <cstdint>
#include "memory.hpp"
#include <concepts>

enum class recovery : bool { recovered, unrecoverable };

template<std::same_as<size_t>... I>
constexpr size_t combine_hash(size_t h1, size_t h2, I... hs) {
    auto hash = h1 ^ (0x9e3779b9) + (h1 << 6) + (h2 >> 2);
    return combine_hash(hash, hs...);
    
}
constexpr size_t combine_hash(size_t h1) {
    return h1;
}