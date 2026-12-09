#include "frontend/compiler.hpp"
#include "frontend/lexer.hpp"
#include <expected>

inline std::optional<std::string> read_file(const char* name) {
    std::ifstream file(name);
    if(!file) {
        return std::nullopt;
    }
    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

namespace frontend {
    auto add_translation_unit(std::string_view name) -> std::expected<void, file_io_error> {
        auto result = read_file(name);
        if(!result)
            return std::unexpected{file_io_error::file_not_found};
        auto id = str_pool.add_entry(name);
        translation_unit_source src_unit {std::move(*result), id};
        lexical_analysis_unit unit { std::move(src_unit), lexer(src_unit, this->str_pool) };
        units.push_back(std::make_unique<translation_unit>(std::move(unit)));
        return {};
    }
}