#pragma once
#include <cstdint>
#include <variant>
#include "def.hpp"
#include "frontned/def.hpp"

namespace frontend {
    namespace ast {

        struct stmt_span {
            uint32_t offset;
            uint32_t length;
        };

        namespace stmt {
            using id = uint32_t;

            struct let_decl {
                type_id type;
                symbol_id name;
                expr_id initializer;
            };

            struct var_decl {
                type_id type;
                symbol_id name;
                expr_id initializer;
            };

            struct fn_decl {
                symbol_id name;
                uint32_t argc;
                type_id arg_offset;
                type_id ret;
            };

            struct return_stmt {
                expr_id id;
            };

            struct expr {
                expr_id id;
            };
        }

        using statement 
            = std::variant<
                stmt::let_decl, 
                stmt::var_decl,
                stmt::fn_decl,
                stmt::expr,
                stmt::return_stmt
            >;

        class stmt_pool {
            std::vector<statement> _arena;
            std::vector<stmt_id> _stmt_seq_arena;
        public:
            stmt_pool() = default;
            stmt_pool(stmt_pool&&) = default;
            stmt_pool(const stmt_pool&) = delete;
            ~stmt_pool() = default;

            stmt_id add_stmt(const statement& stmt) {
                auto id = _arena.size();
                _arena.push_back(stmt);
                return id;
            }

            stmt_span add_stmt_sequence(std::span<stmt_id> seq) {
                auto off = _stmt_seq_arena.size();
                auto len = seq.size();
                for(auto id: seq) _stmt_seq_arena.push_back(id);
                return { off, len };
            }

            const statement& stmt(stmt_id id) const {
                assert(id != reserved_stmt_id);
                return _arena[id];
            }

            std::span<stmt_id> sequence(stmt_span span) const {
                return std::span<statement>(_stmt_seq_arena).subview(span.offset, span.length);
            }

            const statement& operaotr()(stmt_id id) const { return stmt(id); }
            std::span<stmt_id> operator()(stmt_span span) const {
                return sequence(span);
            }
            
        };
    }
}