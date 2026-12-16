#pragma once
#include "def.hpp"
#include "frontend/ast/symbol.hpp"
#include "frontend/ast/def.hpp"

namespace frontend {
    namespace ast {
        using scope_id = uint32_t;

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
            node_span<symbol> symbols;
        };

        struct local_scope {
            scope_id parent;
            node_span<symbol_entry> symbols;
        };

    }
}