#pragma once
#include "ast/def.hpp"
#include "def.hpp"
#include <cstdint>
#include <variant>

namespace frontend {
    namespace ast {
        enum class binary_operator { 
            add, sub, mult, div, mod, 
            bitwise_and, bitwise_or, bitwise_xor,
            bitwise_left_shift, bitwise_righ_shift,
            bool_and, bool_or, bool_xor,
        };
        enum class unary_operator {
            minus, bitwise_not
        };

        struct expr_span {
            uint32_t offset;
            uint32_t length;
            static constexpr expr_span null_span {0 , 0};
        };

        namespace expr {
            struct binary {
                expr_id lhs;
                expr_id lrs;
                binary_operator op;
            };

            struct unary {
                unary_operator op;
                expr_id operand;
            };

            struct group {
                expr_id body;
            };

            struct variable {
                expr_id body;
            };
            
            struct call {
                expr_id callee;
                expr_span args;              
            };

            struct subscript {
                expr_id accessee;
                expr_id arg;
            };

            struct access {
                expr_id accessee;
                symbol_id field;
            };

            struct literal { uint32_t id; };

            struct typecast {
                expr_id src;
                type_id target;
            };

            // control flow
            struct if_expr {
                expr_id cond;
                block_id then_branch;
                block_id else_branch;

                static constexpr if_expr no_else_branch(expr_id con, block_id then) {
                    return { con, then, reserved_block_id};
                }
            };

            struct while_expr {
                expr_id con;
                block_id block;
            };

            struct loop {
                block_id block;
            };

            struct block {
                uint32_t stmt_off;
                uint32_t stmt_len;
                expr_id tail;
            
                static constexpr block no_tail(uint32_t stmt_off, uint32_t stmt_len) {
                    return { stmt_off, stmt_len, reserved_expr_id };
                }
            };
            

        }

        using expression 
            = std::variant<
                expr::binary, 
                expr::unary,
                expr::group,
                expr::variable,
                expr::call,
                expr::subscript,
                expr::access,
                expr::typecast,
                expr::literal,
                expr::if_expr,
                expr::while_expr,
                expr::loop
            >;

        class expr_pool {
            std::vector<expression> _arena;
            std::vector<expr_id> _expr_seq_arena;
        public:
            expr_pool() = default;
            expr_pool(expre_pool&&) = default;
            expr_pool(const expr_pool&) = delete;
            ~expr_pool() = default;

            expr_id add_expr(const expression& expr) {
                auto id = _arena.size();
                _arena.push_back(expr);
                return id;
            }

            expr_span add_expr_sequence(std::span<expr_id> span) {
                auto off = _expr_seq_arena.size();
                auto len = span.size();
                for(auto id: span) _expr_seq_arena.push_back(id);
                return { off, len };
            }

            const expression& expr(expr_id id) const {
                assert(id != reserved_expr_id);
                return _arena[id];
            }

            std::span<expr_id> sequence(expr_span span) const {
                return std::span<expr_id>(_expr_seq_arena).subview(span.offset, span.length);
            }

            const expression& operaotr()(expr_id id) const { return expr(id); }
            std::span<expr_id> operator()(expr_span span) const {
                return sequence(span);
            }
            
        };
    }
}

