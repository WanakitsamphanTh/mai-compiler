#pragma once 
#include "ast/def.hpp"
#include "ast/expr.hpp"
#include "ast/stmt.hpp"
#include "ast/type.hpp"
#include "frontend/ast.hpp"
#include "common.hpp"
#include "token.hpp"
#include <utility>

namespace frontend {
    class compiler;

    struct parser_ctx {
        ast::expr_pool expr_pool;
        ast::stmt_pool stmt_pool;
        ast::type_pool type_pool;
        std::vector<ast::stmt_id> globals;
    };

    struct parser_src {
        compiler& compiler;
        std::vector<source_token> stream;
    };

    struct parser_error {};

    template<class T>
    using parser_result = std::expected<T, parser_error>;

    class parser {
        parser_src src;
        parser_ctx ctx;
        size_t cursor;
    public:
        parser(parser_src&& src): src(std::move(src)), ctx{}, cursor{0} {}
        parser(parser&&) = default;
        parser(const parser&) = delete;
        ~parser() = default;

        parser_result<void> parse();
        recovery recover();
        parser_ctx take() && {
            return std::move(this->src);
        }
    private:
        parser_result<ast::stmt_id> parse_statement();
        parser_result<ast::stmt_id> parse_let_decl();
        parser_result<ast::stmt_id> parse_var_decl();
        parser_result<ast::stmt_id> parse_fn_decl();
        parser_result<ast::stmt_id> parse_block();
        parser_result<ast::expr_id> parse_expression();

        const source_token* peek() const;
        std::optional<token_type> peek_type() const;
        const source_token* advance();
    };
}