#pragma once
#include "def.hpp"
#include "frontend/ast/symbol.hpp"
#include "frontend/ast/def.hpp"
#include <cstdint>

namespace frontend {
    namespace ast {
        using symbol_entry_id = uint32_t;

        struct symbol_entry {
            symbol_type type;
            uint32_t string_id;
            uint32_t gen;
        };

        struct global_symbol_entry {
            symbol_type type;
            uint32_t string_id;
        };

        struct exported_symbol_entry {
            translation_unit_id unit;
            symbol_entry_id id;
        };

        enum class scope_type {
            global_scope,
            unit_global_scope,
            local_scope,
            reserved
        };

        struct scope_id {
            scope_type type;
            uint32_t index;
        };

        constexpr scope_id reserved_scope_id() {
            return { scope_type::reserved, 0 };
        }

        struct local_symbol_id {
            uint32_t generation;
            uint32_t index;
        };

        struct local_symbol {
            uint32_t generation;
            uint32_t string_id;
            decl_id binding;
            symbol_type kind;
        };


        struct global_scope {
            node_span<symbol_id> symbols;
        };

        struct unit_global_scope {
            node_span<symbol_entry> symbols;
        };

        struct local_scope {
            scope_id parent;
            node_span<symbol_entry> symbols;
        };
    }
}