#pragma once

#include "def.hpp"
#include "symbol.hpp"

namespace frontend {
    namespace ast {

        struct symbol_name;
        struct generic_name;
        struct accessed_name;

        struct generic_arg;

        struct generic_name {
            name_id name;
            node_span<generic_arg> args;
        };
        
        struct symbol_name {
            uint32_t string_id;
        };
        
        struct accessed_name {
            name_id parent;
            symbol child;
        };

        enum class generic_arg_type {
            expr, type_expr, ambiguous
        };

        struct generic_arg {
            generic_arg_type type;
            uint64_t index;
        };

    }
}