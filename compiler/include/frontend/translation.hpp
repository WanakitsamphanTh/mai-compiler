#pragma once

#include "token.hpp"
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>
#include "common.hpp"

namespace frontend {

    class translation_unit {
        memory::arena arena;
        std::string filename;
        std::string src;
        std::vector<source_token> token;
        std::vector<string_pool> string_pool;
    };
}