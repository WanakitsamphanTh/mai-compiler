#pragma once
#include <cstdint>
#include <cassert>
#include <functional>
#include <utility>
#include <vector>
#include <variant>
#include <type_traits>
#include <concepts>
#include <span>
#include "frontend/ast/def.hpp"
#include "frontend/ast/symbol.hpp"

namespace frontend {
    namespace ast {
        
        enum class type_kind: uint8_t {
            i8, i16, i32, i64,
            u8, u16, u32, u64,
            f32, f64,
            slice,
            reference,

            unit,
            never,

            bad_type,
            reserved = 0xff
        };

        constexpr type_id reserved_type_id() { return 0xffffffffffffffff; };
        constexpr type_id new_type_id(type_kind kind, uint64_t index) {
            assert(index >> 56 == 0);
            return (static_cast<uint64_t>(kind) << 56) & index;
        }
        constexpr type_id primitive_type_id(type_kind kind) {
            return new_type_id(kind, 0);
        }
        constexpr type_id bad_type(uint32_t diag) { 
            return new_type_id(type_kind::bad_type, diag);
        }
        constexpr bool is_bad_type(type_id type) {
            return type == primitive_type_id(type_kind::bad_type);
        }
    }
}
