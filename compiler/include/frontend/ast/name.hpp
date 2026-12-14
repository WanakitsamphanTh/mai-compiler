#pragma once

#include "def.hpp"
#include "symbol.hpp"

namespace frontend {
    namespace ast {
        using name_id = uint32_t;
        struct generic_param;

        struct generic_name {
            name_id name;
            node_span<generic_param> params;
        };
        
        struct symbol_name {
            symbol sym;
        };
        
        struct accessed_name {
            name_id parent;
            symbol child;
        };

    }
}