#pragma once
#include "frontend/lexer.hpp"
#include "def.hpp"
#include "lexer.hpp"
#include "memory.hpp"
#include "string_view"
#include <expected>
#include <cstdint>
#include <variant>
#include <string>

namespace frontend {

    enum class compile_file_error {
        file_not_found
    };

    using translation_unit_phase
        = std::variant <
            std::monostate,
            lexer,
            lexer_output
        >;

    struct translation_unit {
        size_t source_id;
        size_t name_id;
        compiler& _compiler;
        translation_unit_phase phase;
    public:
        translation_unit(compiler& _compiler, size_t source_id, size_t name_id)
            : _compiler(_compiler), source_id(source_id), name_id(name_id), phase() {}
    };

    struct compiler_scratches {
        std::vector<size_t> line_pos;
        std::string string;
    };

    struct compiler_data_arena {
        std::vector<size_t> line_pos;
    };

    class compiler {
        std::vector<std::string> sources;
        std::vector<translation_unit> units;
        memory::string_pool strings;
        
        compiler_scratches scratches;
        compiler_data_arena data_arena;

    public:
        compiler(): sources(), strings(memory::arena()), units() {}
        auto add_translation_unit(std::string_view name) -> std::expected<translation_unit_id, compile_file_error>;

        void tokenize();


        compiler_scratches& get_scratches() { return scratches; }
        template<class Self>
        auto& get_stringpool(this Self& self) { return self.strings; }
        template<class Self>
        auto& get_data_arena(this Self& self) { return self.data_arena; }
        

        /* debug*/
        void print_sources() const;
        void print_string_pool() const;
        void print_units() const;

    };
}