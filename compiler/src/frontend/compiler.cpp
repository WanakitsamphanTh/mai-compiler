#include "frontend/compiler.hpp"
#include "frontend/lexer.hpp"
#include <fstream>
#include <sstream>
#include <optional>
#include <print>
#include <expected>
#include <variant>
#include <type_traits>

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
    auto compiler::add_translation_unit(std::string_view name) -> std::expected<translation_unit_id, compile_file_error> {
        std::ifstream file(name.data());
        if(!file)
            return std::unexpected(compile_file_error::file_not_found);
        std::ostringstream stream;
        stream << file.rdbuf();
        auto src_id = this->sources.size();
        this->sources.push_back(stream.str());
        auto name_id = this->strings.add_entry(name);
        auto unit_id = this->units.size();
        this->units.push_back(translation_unit(*this, src_id, name_id)); 
        return unit_id;
    }

    void compiler::tokenize() {
        for(auto& unit: units) {
            if(std::holds_alternative<std::monostate>(unit.phase)) {
                unit.phase.emplace<lexer>(lexer(sources[unit.source_id], *this));
            } 
            if(std::holds_alternative<lexer>(unit.phase)) {
                auto& _lexer = std::get<lexer>(unit.phase);
                auto result = _lexer.scan();
                if(!result) {
                    std::println(stderr, "Error in {}", strings.string(unit.name_id));
                    std::abort();
                }
                auto output = std::move(_lexer).take();
                unit.phase.emplace<lexer_output>(output);
                std::println(stderr, "Finished lexing {}", strings.string(unit.name_id));
            }
        }
    }

    void compiler::print_string_pool() const {
        this->strings.foreach_entry([this](auto entry){
            std::println("{}\t{}", entry.hash, this->strings.string(entry));
        });
    } 
    void compiler::print_sources() const {
        for(auto& unit: this->units) {
            std::println("file: {}", this->strings.string(unit.name_id));
            std::println("=============================================================");
            std::println("{}", this->sources[unit.source_id]);
            std::println("=============================================================");
        }
    }

    void compiler::print_units() const {
        auto visitor = [](const auto& variant) {
            using T = std::remove_cvref_t<decltype(variant)>;
            if constexpr(std::is_same_v<T, lexer_output>) {
                for(auto& token: variant.tokens) {
                    std::println("{}", token);
                }
            }
        };
        for(auto& unit: units) {
            std::println("name: {}", strings.string(unit.name_id));
            std::visit(visitor, unit.phase);
        }
    }
}
