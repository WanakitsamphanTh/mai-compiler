#include "frontend/parser.hpp"

namespace frontend {
    parser_result<void> parser::parse() {
        while(true) {
            auto token_ptr = advance();
            if(!token_ptr || token_ptr->type == token_type::eof) 
                break;
            const auto& token = *token_ptr;
            switch(token.type) {
                default:
                    return std::unexpected(parser_error{});
            }
        }
        return {};
    }

    recovery parser::recover() {
        return recovery::unrecoverable;
    }
    parser_result<ast::stmt_id> parser::parse_statement();
    parser_result<ast::stmt_id> parser::parse_let_decl();
    parser_result<ast::stmt_id> parser::parse_var_decl();
    parser_result<ast::stmt_id> parser::parse_fn_decl();
    parser_result<ast::stmt_id> parser::parse_block();
    parser_result<ast::expr_id> parser::parse_expression();

    const source_token* parser::peek() const {
        if(cursor >= src.stream.size()) return nullptr;
        else {
            auto ptr = &src.stream.size[cursor];
            return ptr;
        }
    }
    std::optional<token_type> parser::peek_type() const {
        auto _peek = peek();
        if(_peek) return _peek->type;
        else return std::nullopt;
    }
    const source_token* parser::advance() {
        auto cur = peek();
        cursor++;
        return cur;
    }
}