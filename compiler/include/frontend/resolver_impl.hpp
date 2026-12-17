#pragma once
#include "frontend/resolver.hpp"

namespace frontend {
    class resolver::expr_resolver {
        resolver& owner;
    };
    class resolver::decl_resolver {
        resolver& owner;
    };
}