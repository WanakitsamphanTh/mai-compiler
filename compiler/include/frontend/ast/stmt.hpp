#pragma once
#include <cstdint>
#include <variant>
#include "def.hpp"
#include "frontend/ast/def.hpp"
#include "frontend/ast/expr.hpp"
#include "symbol.hpp"

namespace frontend {
    namespace ast {
        struct return_stmt {
            expr_id value;
            expr_id cond;
            explicit return_stmt() : value(reserved_expr_id()), cond(reserved_expr_id()) {}
            explicit return_stmt(expr_id value, expr_id cond)
                : value(value), cond(cond) {}
            bool returns_value() const { return value != reserved_expr_id(); }
            bool conditional() const { return cond != reserved_expr_id(); }
        };

        struct break_stmt {
            expr_id value;
            expr_id cond;
            explicit break_stmt() : value(reserved_expr_id()), cond(reserved_expr_id()) {}
            explicit break_stmt(expr_id value, expr_id cond)
                : value(value), cond(cond) {}
            bool returns_value() const { return value != reserved_expr_id(); }
            bool conditional() const { return cond != reserved_expr_id(); }
        };
        
        struct continue_stmt {
            expr_id cond;
            explicit continue_stmt() : cond(reserved_expr_id()) {}
            explicit continue_stmt(expr_id cond) : cond(cond) {}
            bool conditional() const { return cond != reserved_expr_id(); }
        };

        struct region {
            symbol name;
            block body;
        };

        enum class assign_kind {
            assign, add, sub, mul, div,
            logic_and, logic_or, 
            bitwaise_and, bitwise_or, bitwise_xor,
            shl, shr, 
        };
        struct assignment {
            assign_kind kind;
            expr_id lhs;
            expr_id rhs;
        };
    }
}