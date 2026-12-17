#pragma once
#include <cstdint>
#include <cassert>
#include <limits>
#include <optional>
#include "frontend/token.hpp"
#include "frontend/ast/def.hpp"
#include <print>

namespace frontend {
    namespace ast {
        enum class symbol_type {
            variable,
            constant,
            data,
            fn,
            field,
            method
        };

        enum class binding_type {
            local_binding,
            global_binding,
            imported_binding,
            alias_binding
        };
    
        struct symbol {
            uint32_t string_id;
            symbol_type type;
        };
    }
}