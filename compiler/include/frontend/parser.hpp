#pragma once
#include "ast/arena.hpp"
#include "ast/decl.hpp"
#include "ast/def.hpp"
#include "ast/expr.hpp"
#include "frontend/lexer.hpp"
#include "frontend/ast.hpp"
#include <cstdint>
#include <optional>
#include "token.hpp"
#include <expected>
#include <format>

namespace frontend {

    enum class parser_error_type {
        unimplemented,
        invalid_token,
        unexpected_token
    };

    constexpr std::string_view get_string(parser_error_type type) {
        switch(type) {
            using enum parser_error_type;
            case unimplemented: return "unimplemented";
            case invalid_token: return "invalid token";
            case unexpected_token: return "unexpected token";
            default: return "unknown parser error";
        }
    }

    struct parser_error {
        size_t token_index;
        parser_error_type type;
        union {
            struct {} none;
            token_type expected;
            const char* where;
        } ctx;
        
        static constexpr parser_error unimplemented(size_t id, const char* where) {
            return { id, parser_error_type::unimplemented, {.where = where} };
        }
        static constexpr parser_error invalid_token(size_t id) {
            return { id, parser_error_type::invalid_token, {.none{}} };
        }
        static constexpr parser_error unexpected_token(size_t id, token_type expected) {
            return { id, parser_error_type::unexpected_token, {.expected = expected} };
        }
    };

    template<class T>
    using parser_result [[nodiscard]] = std::expected<T, parser_error>;

    struct parser_output {
        source_lines lines;
        std::vector<source_token> tokens;
        std::vector<ast::decl_id> globals;  
    };

    class parser {
        compiler& _compiler;   
        uint32_t unit_id;
        lexer_output ctx;
        ast::ast_arena& arena;
        std::vector<ast::decl_id> globals;

        size_t cursor;
        bool in_panic_mode;
    public:
        parser(compiler& _compiler, uint32_t uint_id, lexer_output&& ctx);
        parser_result<void> parse();
        recovery recover();
        const lexer_output& get_ctx() const { return ctx; }
        parser_output take() && {
            return {
                ctx.lines,
                std::move(ctx.tokens),
                std::move(globals)
            };
        }
        
        std::optional<source_token> advance() {
            auto token = peek();
            if(token) cursor++;
            return token;
        }

        std::optional<source_token> advance_by(size_t off) {
            cursor += off - 1;
            return advance();
        }

        std::optional<source_token> advance_past(size_t off) {
            cursor = off;
            return advance();
        }

        std::optional<source_token> peek() {
            if(cursor < ctx.tokens.size()) {
                auto token = ctx.tokens[cursor];
                return token;
            } else return std::nullopt;
        }

        std::optional<source_token> peek_at(size_t off) {
            if(cursor + off < ctx.tokens.size()) {
                auto token = ctx.tokens[cursor + off];
                return token;
            } else return std::nullopt;
        }

        std::optional<std::tuple<source_token, size_t>> peek_past_newline() {
            auto cursor = this->cursor;
            while(cursor < ctx.tokens.size()) {
                auto token = ctx.tokens[cursor];
                if(token.type != token_type::newline) 
                    return std::tuple(token, cursor);
                cursor++;
            }
             return std::nullopt;
        }

        std::optional<token_type> peek_type() {
            return peek().transform([](auto tok) { return tok.type; });
        }

        bool match(token_type type) {
            if(auto token = peek(); token.has_value() && token->type == type) return true;
            else return false;
        }
        std::optional<source_token> match_and_advance(token_type type) {
            if(match(type)) return advance();
            else return std::nullopt;
        }

        template<class F>
        bool match_with(F&& f) {
            if(auto token = peek(); token.has_value() && std::invoke(std::forward<F>(f), *token)) return true;
            else return false;
        }
        template<class F>
        std::optional<source_token> match_and_advance_with(F&& f) {
            if(match_with(std::forward<F>(f))) return advance();
            else return std::nullopt;
        }

        parser_result<source_token> consume(token_type type) {
            if(auto token = match_and_advance(type))
                return *token;
            else return std::unexpected(parser_error::unexpected_token(cursor, type));
        }
        void ignore_newline() {
            match_and_advance(token_type::newline);
        }
        
        void consume_newline() {
            consume(token_type::newline);
        }

    private:
        uint32_t add_diagnostics(const parser_error& e);

        auto parse_global() -> parser_result<ast::decl_id>;
        auto parse_fn() -> parser_result<ast::decl_id>;
        auto parse_fn_parameter() -> parser_result<ast::fn_param>;
        auto parse_data() -> parser_result<ast::decl_id>;
        auto parse_struct_def() -> parser_result<ast::decl_id>;
        auto parse_enum_def() -> parser_result<ast::decl_id>;
        
    
        auto parse_type_expr() -> parser_result<ast::type_id>;
        auto parse_expr() -> parser_result<ast::expr_id>;
        auto parse_formula_expr() -> parser_result<ast::expr_id>;
        auto parse_block() -> parser_result<ast::block>;
        auto parse_stmt() -> parser_result<ast::stmt_id>;
        auto parse_assignment() -> parser_result<ast::stmt_id>;

        auto parse_or() -> parser_result<ast::expr_id>;
        auto parse_and() -> parser_result<ast::expr_id>;
        auto parse_eq() -> parser_result<ast::expr_id>;
        auto parse_comp() -> parser_result<ast::expr_id>;
        auto parse_bw_or() -> parser_result<ast::expr_id>;
        auto parse_bw_and() -> parser_result<ast::expr_id>;
        auto parse_term() -> parser_result<ast::expr_id>;
        auto parse_factor() -> parser_result<ast::expr_id>;
        auto parse_unary() -> parser_result<ast::expr_id>;
        auto parse_call() -> parser_result<ast::expr_id>;
        auto parse_primary() -> parser_result<ast::expr_id>;
        auto parse_name_expr() -> parser_result<ast::expr_id>;
        auto parse_name() -> parser_result<ast::symbol>;

        auto parse_fn_arg() -> parser_result<ast::node_span<ast::expr_id>>;
    };
}

namespace std {
    template<>
    struct formatter<frontend::parser_error_type> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(frontend::parser_error_type e, std::format_context& ctx) const {
            return std::format_to(ctx.out(), "{}",frontend::get_string(e));
        }
    };

    template<>
    struct formatter<frontend::parser_error> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(const frontend::parser_error& e, std::format_context& ctx) const {
            std::format_to(ctx.out(), "error(type: \"{}\" token_index: {}", e.type, e.token_index);
            switch(e.type) {
                using enum frontend::parser_error_type;
                case unimplemented: 
                    std::format_to(ctx.out(), " location: \"{}\"", e.ctx.where);
                    break;
                case unexpected_token: std::format_to(ctx.out(), " expected: \"{}\"", e.ctx.expected);
                    break;
                default: {}
            }
            return std::format_to(ctx.out(), ")");
        }
    };
}