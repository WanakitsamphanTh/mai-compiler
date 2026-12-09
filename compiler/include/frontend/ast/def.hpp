#pragma once
#include <cstdint>
#include <limits>
#include "frontned/def.hpp"

namespace frontend {
    namespace ast {
        using expr_id = uint32_t;
        using stmt_id = uint32_t;
        using symbol_id = uint32_t;
        using type_id = uint32_t;
        using block_id = uint32_t;

        constexpr block_id reserved_symbol_id = std::numeric_limits<symbol_id>::max();
        constexpr block_id reserved_stmt_id = std::numeric_limits<stmt_id>::max();
        constexpr block_id reserved_expr_id = std::numeric_limits<expr_id>::max();
        constexpr block_id reserved_block_id = std::numeric_limits<block_id>::max();
    }
}