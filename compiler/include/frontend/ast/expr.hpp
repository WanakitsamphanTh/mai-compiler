#pragma once
#include "def.hpp"
#include "frontend/ast/def.hpp"
#include "frontend/def.hpp"
#include "frontend/ast/symbol.hpp"

#include <cstdint>
#include <optional>
#include <variant>

namespace frontend {
    namespace ast {
        enum class binary_op {
            add, sub, mul, div, mod,
            logic_and, logic_or,
            bitwise_and, bitwise_or, bitwise_xor,
            shl, shr,
            eq, neq, gt, ge, lt, le
        };
        
        enum class unary_op {
            minus, logic_not, bitwise_not
        };

        // formulaic
        struct binary_expr {
            binary_op op;
            expr_id lhs, rhs;
        };
        
        struct unary_expr {
            unary_op op;
            expr_id operand;
        };

        struct call_expr {
            expr_id callee;
            node_span<expr_id> args;
        };
        struct name_expr {
            name_id name;
        };
        struct index_expr {
            expr_id indexed;
            expr_id index;
        };
        struct access_expr {
            expr_id lhs;
            name_id member;
        };
        struct instant_expr {
            symbol _typename;
            uint32_t field_offset;
            uint32_t field_count;
        };

        struct literal_expr {
            source_token tok;
            static constexpr literal_expr from_token(const source_token& tok) {
                return { tok };
            }
        };
        
        // non-formulaic
        struct block {
            node_span<stmt_id> body;
            expr_id tail = reserved_expr_id();
        };
        struct if_expr {
            expr_id cond;
            block_id body;
            std::optional<expr_id> else_branch;
        };
        struct while_expr {
            expr_id cond;
            block_id body;
            std::optional<symbol> label;
        };
        struct loop_expr {
            block_id body;
            std::optional<symbol> label;
        };
        struct for_expr {
            // TODO
            std::optional<symbol> label;
        };
    }
}