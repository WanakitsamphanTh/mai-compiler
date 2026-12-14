#pragma once
#include <cstdint>
#include <cassert>
#include <limits>
#include <optional>
#include "frontend/token.hpp"
#include "frontend/ast/def.hpp"

namespace frontend {
    namespace ast {
        enum class symbol_type {
            var_name, fn_name, type_name
        };

        enum class binding_type {
            local, global
        };

        struct resolved_info {
            symbol_type sym_type;
            binding_type bind_type;
        };
        
        enum class symbol_state {
            unresolved,
            resolved,
            error
        };


        struct symbol {
            symbol_state state;
            uint32_t string_id;
            std::optional<resolved_info> resolved;

            static constexpr symbol unresolved(uint32_t id) {
                return { symbol_state::unresolved, id, std::nullopt };
            }
            static constexpr symbol error_symbol(uint32_t diag_id) {
                return { symbol_state::error , diag_id, std::nullopt };
            }
            static constexpr symbol from_token(const source_token& token) {
                assert(token.type == token_type::identifier);
                return { symbol_state::unresolved, static_cast<uint32_t>(token.val.as_u64()), std::nullopt };
            }
            constexpr bool is_error() const {
                return state == symbol_state::error;
            }
        };
        
        using symbol_id = uint32_t;
        class symbol_table {
            std::vector<symbol> _table;
        public:
            symbol_table() = default;
            symbol_table(symbol_table&&) = default;
            ~symbol_table() = default;
        };
    }
}