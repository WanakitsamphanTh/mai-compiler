#include "frontend/compiler.hpp"
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "frontend/ast.hpp"
#include "frontend/ast/debug.hpp"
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
        //this->data.stacks.to_lex(unit_id);
        return unit_id;
    }

    void compiler::process() {
        for(auto i = 0; i < units.size(); i++) {
            auto& unit = units[i];
            if(std::holds_alternative<std::monostate>(unit.phase)) {
                unit.phase.emplace<lexer>(lexer(sources[unit.source_id], *this));
            } 
            if(std::holds_alternative<lexer>(unit.phase)) {
                auto& _lexer = std::get<lexer>(unit.phase);
                auto result = _lexer.scan();
                if(!result) {
                    std::println(stderr, "Lexer error in {}", strings.string(unit.name_id));
                    std::abort();
                }
                auto output = std::move(_lexer).take();
                unit.phase.emplace<lexer_output>(output);
                std::println(stderr, "Finished lexing {}", strings.string(unit.name_id));
            }
            if(std::holds_alternative<lexer_output>(unit.phase)) {
                auto& output =  std::get<lexer_output>(unit.phase);
                parser _parser(*this, i, std::move(output));
                unit.phase.emplace<parser>(std::move(_parser));
                std::println(stderr, "Entered parser {}", strings.string(unit.name_id));
            }
            if(std::holds_alternative<parser>(unit.phase)) {
                auto& _parser = std::get<parser>(unit.phase);
                _parser.parse();
                auto output = std::move(_parser).take();
                unit.phase.emplace<parser_output>(std::move(output));
                std::println(stderr, "Finished parsing");
            }
            if(std::holds_alternative<parser_output>(unit.phase)) {
                auto& ctx = std::get<parser_output>(unit.phase);
                resolver _resolver(*this, i, std::move(ctx));
                unit.phase.emplace<resolver>(std::move(_resolver));
                std::println(stderr, "Entered resolver {}", strings.string(unit.name_id));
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
        auto visitor = [this](const auto& variant) mutable {
            using T = std::remove_cvref_t<decltype(variant)>;
            if constexpr(std::is_same_v<T, lexer_output>) {
                std::println("Number of tokens: {}", variant.tokens.size());
                for(auto& token: variant.tokens) {
                    std::println("{}", token);
                }
            } else if constexpr(std::is_same_v<T, parser>) {
                auto& ctx = variant.get_ctx();
                std::println("[Parsing] Number of tokens: {}", ctx.tokens.size());
                int i = 0;
                for(auto& token: ctx.tokens) {
                    std::println("[{}] {}", i, token);
                }
            } else if constexpr(std::is_same_v<T, parser_output>) {
                std::println("[Parsing] Number of tokens: {}", variant.tokens.size());
                int i = 0;
                for(auto& token: variant.tokens) {
                    std::println("[{}] {}", i, token);
                    i++;
                }
                std::println("AST: ");
                for(auto& decl: variant.globals) {
                    std::println("{}", decl);
                    i++;
                }
                auto debugger = ast::node_debug<ast::debug_type::flat>(this->ast_arena);
                for(auto& decl: variant.globals) {
                    this->ast_arena.visit(decl, debugger);
                }
            }
        };
        for(auto& unit: units) {
            std::println("name: {}", strings.string(unit.name_id));
            std::visit(visitor, unit.phase);
        }
    }

    void compiler::print_diagnostics() const {
        auto indent = 0;
        auto write_indent = [&indent]{
            for(auto i = 0; i < indent; i++)
                putchar('\t');
        };

        auto visitor = [&](auto err) {
            using T = std::remove_cvref_t<decltype(err)>;
            if constexpr(std::is_same_v<parser_error, T>) {
                write_indent();
                switch(err.type) {
                    case parser_error_type::invalid_token: {
                        std::println("invalid token : {}", err.token_index);
                        break;
                    }
                    case parser_error_type::unexpected_token: {
                        std::println("expected {} at index {}", err.ctx.expected, err.token_index);
                        break;
                    }
                    case parser_error_type::unimplemented: {
                        std::println("unimplemented at {}", err.ctx.where);
                        break;
                    }
                    default: std::println("unknown parser error");
                }
            } else if constexpr(std::is_same_v<resolver_error, T>) {
                write_indent();
                switch(err.type) {
                    case resolver_error_type::unimplemented:{
                        const auto& e = err.ctx.unimplemented;
                        std::println("unimplemented {} at {}", e.info, e.where);
                        break;
                    }
                    default: std::println("unknown resolver error");
                }
            } else {
                std::println("unknown error");
            }
        };

        std::println("diagnostics: ");
        for(auto& diag: this->diagnostics){
            auto& unit = units[diag.unit];
            indent++;
            std::println("from unit {} ({})", diag.unit, this->strings.string(unit.name_id));
            std::visit(visitor, diag.err);
            indent--;
        }
    }
}
