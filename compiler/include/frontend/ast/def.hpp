#pragma once
#include <cstdint>
#include "frontned/def.hpp"

namespace frontend {
    namespace ast {
        using expr_id = uint32_t;
        using stmt_id = uint32_t;
        using symbol_id = uint32_t;
        using type_id = uint32_t;
    }
}