#pragma once
#include <cstdint>
#include "ast/def.hpp"

namespace frontend {
    namespace ast {
        enum class symbol_type {
            var_name, fn_name, type_name
        };
        
        struct symbol {
            symbol_type type;
            uint32_t string_id;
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