#pragma once
#include "ast/def.hpp"
#include "ast/scope.hpp"
#include "frontend/ast/arena.hpp"
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "frontend/ast.hpp"
#include "frontend/def.hpp"
#include "frontend/resolver.hpp"
#include "memory.hpp"
#include "parser.hpp"
#include "resolver.hpp"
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
            lexer_output,
            parser,
            parser_output,
            resolver
        >;

    struct translation_unit {
        uint32_t source_id;
        size_t name_id;
        compiler& _compiler;
        translation_unit_phase phase;
    public:
        translation_unit(compiler& _compiler, uint32_t source_id, size_t name_id)
            : _compiler(_compiler), source_id(source_id), name_id(name_id), phase(std::monostate{}) {}
    };

    struct compiler_scratches {
        std::vector<ast::expr_id> args;
        std::vector<ast::stmt_id> stmt_seq;
        std::vector<ast::param> params;
        std::vector<size_t> line_pos;
        std::vector<ast::symbol_id> sym_id_seq;
        std::string string;
    };

    
    struct global_decl {
        uint32_t source_id;
        ast::decl_id decl;
    };

    using compiler_error
        = std::variant<
            lexer_error,
            parser_error,
            resolver_error
        >;
    
    struct diagnostic_info {
        translation_unit_id unit;
        compiler_error err;
    };


    struct compiler_data_arena {
        std::vector<size_t> line_pos;
    };

    class compiler {
        // memory
        std::vector<std::string> sources;
        std::vector<translation_unit> units;
        
        std::vector<parser_output> parsed;

        memory::string_pool strings;
        
        compiler_scratches scratches;
        compiler_data_arena data_arena;

        ast::ast_arena ast_arena;

        std::vector<diagnostic_info> diagnostics;

    public:
        compiler(): sources(), strings(memory::arena()), units(), ast_arena() {}
        auto add_translation_unit(std::string_view name) -> std::expected<translation_unit_id, compile_file_error>;

        void process();
        void parse();

        auto& get_ast_arena() { return this->ast_arena; }

        compiler_scratches& get_scratches() { return scratches; }
        template<class Self>
        auto& get_stringpool(this Self& self) { return self.strings; }
        template<class Self>
        auto& get_data_arena(this Self& self) { return self.data_arena; }
        

        /* debug*/
        void print_sources() const;
        void print_string_pool() const;
        void print_units() const;
        void print_diagnostics() const;

        uint32_t add_diagnostics(translation_unit_id id, auto&& e) {
            compiler_error err = std::forward<decltype(e)>(e);
            diagnostic_info diag = { id, std::move(err) };
            auto diag_id = diagnostics.size();
            diagnostics.push_back(std::move(diag));
            return diag_id;
        }

        const diagnostic_info& get_diagnostics(uint32_t id) const {
            return diagnostics[id];
        }

        void replace_diagnostics(uint32_t id, auto&& e) {
            diagnostics[id].err.emplace(std::forward<decltype(e)>(e));
        }
    };
}