#include "frontend/parser.hpp"
#include "frontend/compiler.hpp"
#include "defer.hpp"
#include <cstdint>
#include <cstdio>
#include <expected>
#include <print>

namespace frontend {

    std::optional<ast::assign_kind> get_assign_op(token_type type) {
        switch(type) {
            case token_type::op_assign:
                return ast::assign_kind::assign;
            default: return std::nullopt;
        }
    }

    std::optional<ast::binary_op> get_comp_op(token_type type) {
        switch(type) {
            case token_type::op_greater:
                return ast::binary_op::gt;
            case token_type::op_greater_eq:
                return ast::binary_op::ge;
            case token_type::op_less:
                return ast::binary_op::lt;
            case token_type::op_less_eq:
                return ast::binary_op::le;
            default: return std::nullopt;
        }
    }
    std::optional<ast::binary_op> get_term_op(token_type type) {
        switch(type) {
            case token_type::op_add:
                return ast::binary_op::add;
            case token_type::op_minus:
                return ast::binary_op::sub;
            default: return std::nullopt;
        }
    }
    std::optional<ast::binary_op> get_factor_op(token_type type) {
        switch(type) {
            case token_type::op_star:
                return ast::binary_op::mul;
            case token_type::op_slash:
                return ast::binary_op::div;
            case token_type::word_mod:
                return ast::binary_op::mod;
            default: return std::nullopt;
        }
    }

    std::optional<ast::unary_op> get_unary_op(token_type type) {
        switch(type) {
            case token_type::op_minus:
                return ast::unary_op::minus;
            case token_type::op_exclamation:
                return ast::unary_op::logic_not;
            case token_type::op_bitwise_not:
                return ast::unary_op::bitwise_not;
            default: return std::nullopt;
        }
    }

    parser::parser(compiler& _compiler, uint32_t uint_id, lexer_output&& ctx)
            : _compiler(_compiler), unit_id(uint_id), ctx(std::move(ctx)), arena(_compiler.get_ast_arena()), cursor(0), in_panic_mode(false) {}

    uint32_t parser::add_diagnostics(const parser_error& e) {
        return _compiler.add_diagnostics(unit_id, e);
    }

    parser_result<void> parser::parse() {
        while(cursor < ctx.tokens.size()) {
            if(auto decl = parse_global(); decl) {
                globals.push_back(*decl);
            } else return std::unexpected(decl.error());
        }
        return {}; 
    }

    recovery parser::recover() {
        std::println(stderr, "parser::recover() unimplemented");
        std::abort();
    }

    auto parser::parse_global() -> parser_result<ast::decl_id>{
        auto token = *advance();
        switch(token.type) {
            case token_type::word_fn:
                return parse_fn();
            case token_type::word_using:
                return std::unexpected(parser_error::unimplemented(cursor - 1, __PRETTY_FUNCTION__));
            case token_type::word_data:
                return parse_data();
            case token_type::word_const: 
                return std::unexpected(parser_error::unimplemented(cursor - 1, __PRETTY_FUNCTION__));
            default: {
                return std::unexpected(parser_error::invalid_token(cursor - 1));
            }
        }
    }

    auto parser::parse_data() -> parser_result<ast::decl_id>{
        auto name = consume(token_type::identifier);
        if(!name) return std::unexpected(name.error());
        auto data_name = *name;
        
        // TODO add free(...) | union parsing
        ignore_newline();

        // data type body
        switch(peek_type()) {
            case token_type::left_paren: {
                advance();
                return std::unexpected(parser_error::unimplemented(cursor - 1, __PRETTY_FUNCTION__));
            }
            case token_type::op_assign: {
                advance();
                return std::unexpected(parser_error::unimplemented(cursor - 1, __PRETTY_FUNCTION__));
            }
            default: {
                return std::unexpected(parser_error::unexpected_token(cursor));
            }
        }

        if(auto result = consume_newline(); !result)
            return std::unexpected(result.error());

        return std::unexpected(parser_error::unimplemented(cursor - 1, __PRETTY_FUNCTION__));
    }

    auto parser::parse_fn() -> parser_result<ast::decl_id> {
        /* parse name */
        auto name = consume(token_type::identifier);
        if(!name) 
            return std::unexpected(name.error());
        auto fn_name = static_cast<uint32_t>(name->val.as_u64());

        /* TODO: add generics */
        /* parse parameters */
        auto param = [this]{
            auto result = parse_fn_parameter();
            if(result) return *result;
            else return ast::fn_param::from_diagnostics(add_diagnostics(result.error()));
        }();
        ignore_newline();

        /* parse return types*/
        ast::type_id return_type = ast::reserved_type_id();
        if(match_and_advance(token_type::op_arrow)) {
            return_type = [this]{
                auto result = parse_type_expr();
                if(result) return *result;
                else  return ast::bad_type(add_diagnostics(result.error()));
            }();
        }

        /* parse body: "=" expr | block */
        ignore_newline();
        ast::expr_id body = [this]{
            if(this->match_and_advance(token_type::op_assign)) {
                if(auto result = this->parse_expr(); result) {
                    return *result;
                } else return ast::expr_id::from_diagnostics(this->add_diagnostics(result.error()));
            } else {
                if(auto result = this->parse_block(); result) {
                    return this->arena.add_expr(*result);
                } else return ast::expr_id::from_diagnostics(this->add_diagnostics(result.error()));
            }
        }();
        
        ignore_newline();
        ast::fn_decl fn { fn_name, param, return_type, body };
        return arena.add_decl(fn);
    }

    auto parser::parse_fn_parameter() -> parser_result<ast::fn_param> {
        // use shared scratches vector
        auto& param_vec = _compiler.get_scratches().params;
        auto scratch_offset = param_vec.size();
        defer cleanup([&] { param_vec.erase(param_vec.begin() + scratch_offset, param_vec.end()); });

        if(auto result = consume(token_type::left_paren); !result)
            return std::unexpected(result.error());
        
        while(!match(token_type::right_paren)) {
            return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
        }

        if(auto result = consume(token_type::right_paren); !result)
            return std::unexpected(result.error());

        auto param = arena.add_params(std::span(param_vec).subspan(scratch_offset));
        return param;
    }

    auto parser::parse_block() -> parser_result<ast::block> {
        auto& stmt_seq = _compiler.get_scratches().stmt_seq;
        auto stmt_off = stmt_seq.size();

        defer cleanup([stmt_seq, stmt_off] mutable { stmt_seq.erase(stmt_seq.begin() + stmt_off, stmt_seq.end()); });

        if(auto result = consume(token_type::left_brace); !result)
            return std::unexpected(result.error());

        ast::expr_id tail = ast::reserved_expr_id();

        while(true) {
            ignore_newline();
            if(match(token_type::right_brace) || !peek()) 
                break;

            // TODO: handle multiple tail expressions?
            if(match_and_advance(token_type::op_assign)) {
                tail = [this]{
                    auto e = this->parse_expr();
                    if(!e) return ast::expr_id::from_diagnostics(this->add_diagnostics(e.error()));
                    else return *e;
                }();
                ignore_newline();
                break;
            }

            auto stmt = [this]{
                auto stmt = this->parse_stmt();
                if(!stmt) 
                    return ast::stmt_id::from_diagnostics(this->add_diagnostics(stmt.error()));
                else return *stmt;
            }();
            stmt_seq.push_back(stmt);
        }

        if(auto result = consume(token_type::right_brace); !result)
            return std::unexpected(result.error());

        auto span = arena.add_stmt_seq(std::span<const ast::stmt_id>(stmt_seq).subspan(stmt_off));
        ast::block _block { span, tail };

        return _block;
    }

    auto parser::parse_stmt() -> parser_result<ast::stmt_id> {
        auto tok = *peek_type();
        switch(tok) {
            case token_type::word_let: return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_const: return std::unexpected(parser_error::unimplemented(cursor,__PRETTY_FUNCTION__));
            case token_type::word_using: return std::unexpected(parser_error::unimplemented(cursor,__PRETTY_FUNCTION__));

            case token_type::word_return: return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_break: return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_continue: return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_region: return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::left_brace: 
                return parse_block().transform([this](const auto& b) { return this->arena.add_stmt(b); });

            default: return parse_assignment();
        }
    }

    auto parser::parse_assignment() -> parser_result<ast::stmt_id> {
        auto e = parse_expr();   
        auto assign_op = this->peek_type().and_then(get_assign_op);
        if(assign_op){
            advance();
            auto lhs = [this, &e]{
                if(e) return *e;
                else return ast::expr_id::from_diagnostics(this->add_diagnostics(e.error()));
            }();
            auto rhs = [this](){
                auto result = parse_expr();
                if(result) return *result;
                else return ast::expr_id::from_diagnostics(this->add_diagnostics(result.error()));
            }();
            ast::assignment assign { *assign_op, lhs, rhs };
            return this->arena.add_stmt(assign);
        }
        else return e.transform([](auto id) { return ast::stmt_id::from_expr_id(id); });
    }

    auto parser::parse_type_expr() -> parser_result<ast::type_id>{
        if(match_and_advance(token_type::op_exclamation)) 
            return ast::primitive_type_id(ast::type_kind::never);
        else if(match_and_advance(token_type::left_paren)) {
            if(match_and_advance(token_type::right_paren)) {
                return ast::primitive_type_id(ast::type_kind::unit);
            }
            else {
                auto cursor = this->cursor;
                while(peek().has_value() && !match(token_type::right_paren)) {
                    advance();
                }
                if(auto result = consume(token_type::right_paren); !result)
                    return std::unexpected(result.error());
                return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            }
        }
        else return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
    }    

    auto parser::parse_expr() -> parser_result<ast::expr_id> {
        auto tok = *peek_type();
        switch(tok) {
            case token_type::word_if:
                return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_while:
                return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_for:
                return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_loop:
                return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::left_brace:
                return parse_block().transform([this](const auto& b) { return this->arena.add_expr(b); });
            default:
                return parse_formula_expr();
        }
    }
    auto parser::parse_formula_expr() -> parser_result<ast::expr_id> {
        return parse_or();
    }
    
    auto parser::parse_or() -> parser_result<ast::expr_id> { 
        return parse_and()
                .and_then([this](auto left) -> parser_result<ast::expr_id> {
                    while(true) {
                        auto op = peek_past_newline();
                        if(!op) break;
                        auto [tok, off] = *peek_past_newline();
                        if(tok.type == token_type::word_or) {
                            this->advance_past(off);
                            auto right = [this]{
                                auto result = parse_and();
                                if(!result) return ast::expr_id::from_diagnostics(add_diagnostics(result.error()));
                                else return *result;
                            }();

                            auto e = ast::binary_expr {
                                        ast::binary_op::logic_or,
                                        left,
                                        right
                                    };
                            left = this->arena.add_expr(e);
                        } else break;
                    }
                    return left;
                });
    }

    auto parser::parse_and() -> parser_result<ast::expr_id> {
        return parse_eq()
                .and_then([this](auto left) -> parser_result<ast::expr_id> {
                    while(true) {
                        auto op = peek_past_newline();
                        if(!op) break;
                        auto [tok, off] = *peek_past_newline();
                        if(tok.type == token_type::word_and) {
                            this->advance_past(off);
                            auto right = [this]{
                                auto result = parse_eq();
                                if(!result) return ast::expr_id::from_diagnostics(add_diagnostics(result.error()));
                                else return *result;
                            }();
                            auto e = ast::binary_expr {
                                        ast::binary_op::logic_and,
                                        left,
                                        right
                                    };
                            left = this->arena.add_expr(e);
                        } else
                            break;
                    }
                    return left;
                });
    }
    auto parser::parse_eq() -> parser_result<ast::expr_id> {
        return parse_comp()
                .and_then([this](auto left) -> parser_result<ast::expr_id> {
                    while(true) {
                        auto op = peek_past_newline();
                        if(!op) break;
                        auto [tok, off] = *peek_past_newline();
                        if(tok.type == token_type::op_equal || tok.type == token_type::op_not_equal) {
                            auto op = tok.type == token_type::op_equal ? ast::binary_op::eq : ast::binary_op::neq;
                            this->advance_past(off);
                            auto right = [this]{
                                auto result = parse_comp();
                                if(result) return *result;
                                else return ast::expr_id::from_diagnostics(add_diagnostics(result.error()));
                            }();
                            auto e = ast::binary_expr {
                                        op,
                                        left,
                                        right
                                    };
                            left = this->arena.add_expr(e);
                        } else
                            break;
                    }
                    return left;
                });
    }
    auto parser::parse_comp() -> parser_result<ast::expr_id> {
        return parse_bw_or()
                .and_then([this](auto left) -> parser_result<ast::expr_id> {
                    while(true) {
                        auto op = peek_past_newline();
                        if(!op) break;
                        auto [tok, off] = *peek_past_newline();
                        if(auto op = get_comp_op(tok.type)) {
                            this->advance_past(off);
                            auto right = [this]{
                                auto result = parse_bw_or();
                                if(result) return *result;
                                else return ast::expr_id::from_diagnostics(add_diagnostics(result.error()));
                            }();
                            auto e = ast::binary_expr {
                                        *op,
                                        left,
                                        right    
                                    };
                            left = this->arena.add_expr(e);
                        } else
                            break;
                    }
                    return left;
                });
    }
    auto parser::parse_bw_or() -> parser_result<ast::expr_id> {
        return parse_bw_and()
                .and_then([this](auto left) -> parser_result<ast::expr_id> {
                    while(true) {
                        auto op = peek_past_newline();
                        if(!op) break;
                        auto [tok, off] = *peek_past_newline();
                        if(tok.type == token_type::op_bitwise_or) {
                            this->advance_past(off);
                            auto right = [this]{
                                auto result = parse_bw_and();
                                if(result) return *result;
                                else return ast::expr_id::from_diagnostics(add_diagnostics(result.error()));
                            }();
                            auto e = ast::binary_expr {
                                        ast::binary_op::bitwise_or,
                                        left,
                                        right
                                    };
                            left = this->arena.add_expr(e);
                        } else
                            break;
                    }
                    return left;
                });
    }
    auto parser::parse_bw_and() -> parser_result<ast::expr_id> {
        return parse_term()
                .and_then([this](auto left) -> parser_result<ast::expr_id> {
                    while(true) {
                        auto op = peek_past_newline();
                        if(!op) break;
                        auto [tok, off] = *peek_past_newline();
                        if(tok.type == token_type::op_bitwise_and) {
                            this->advance_past(off);
                            auto right = [this]{
                                auto result = parse_term();
                                if(result) return *result;
                                else return ast::expr_id::from_diagnostics(add_diagnostics(result.error()));
                            }();
                            auto e = ast::binary_expr {
                                        ast::binary_op::bitwise_and,
                                        left,
                                        right
                                    };
                            left = this->arena.add_expr(e);
                        } else
                            break;
                    }
                    return left;
                });
    }
    auto parser::parse_term() -> parser_result<ast::expr_id> {
        return parse_factor()
                .and_then([this](auto left) -> parser_result<ast::expr_id> {
                    while(true) {
                        auto entry = peek_past_newline();
                        if(!entry) break;
                        auto [tok, off] = *entry;
                        if(auto op = get_term_op(tok.type)) {
                            this->advance_past(off);
                            auto right = [this]{
                                auto result = parse_factor();
                                if(result) return *result;
                                else return ast::expr_id::from_diagnostics(add_diagnostics(result.error()));
                            }();
                            auto e = ast::binary_expr {
                                        *op,
                                        left,
                                        right
                                    };
                            left = this->arena.add_expr(e);
                        } else break;
                    }
                    return left;
                });
    }

    auto parser::parse_factor() -> parser_result<ast::expr_id> {
        return parse_unary()
                .and_then([this](auto left) -> parser_result<ast::expr_id> {
                    while(true) {
                        auto entry = peek_past_newline();
                        if(!entry) break;
                        auto [tok, off] = *entry;
                        if(auto op = get_factor_op(tok.type)) {
                            this->advance_past(off);
                            auto right = [this]{
                                auto result = parse_unary();
                                if(result) return *result;
                                else return ast::expr_id::from_diagnostics(add_diagnostics(result.error()));
                            }();
                            auto e = ast::binary_expr {
                                *op,
                                left,
                                right
                            };
                            left = this->arena.add_expr(e);
                        } else break;
                    }
                    return left;
                });
    }
    
    auto parser::parse_unary() -> parser_result<ast::expr_id> {
        auto op = peek_type()
            .and_then([this](auto type){
                return get_unary_op(type)
                    .transform([this](auto op) {
                        this->advance();
                        return op;
                    });
            });
        auto operand = parse_call();

        if(op) {
            auto _operand = [this, operand, op]{ 
                if(operand) return *operand;
                else return ast::expr_id::from_diagnostics(add_diagnostics(operand.error()));
            }();
            ast::unary_expr e {
                *op,
                _operand
            };
            return this->arena.add_expr(e);
        } else return operand;
    }

    auto parser::parse_call() -> parser_result<ast::expr_id> {
        auto callee = parse_primary();
        while(true) {
            if(match(token_type::left_paren)){
                auto param = [this]{
                    auto result = parse_fn_arg();
                    if(result) return *result;
                    else return ast::node_span<ast::expr_id>::from_diagnostics(this->add_diagnostics(result.error()));
                }();

                auto callee_e = [this, &callee] mutable {
                    if(callee) return *callee;
                    else return ast::expr_id::from_diagnostics(this->add_diagnostics(callee.error()));
                }(); 

                ast::call_expr call { callee_e, param};
                callee.emplace(this->arena.add_expr(call));
            } else if(this->match_and_advance(token_type::left_bracket)) {
                auto index = [this]{
                    auto result = this->parse_formula_expr();
                    if(result) return *result;
                    else return ast::expr_id::from_diagnostics(this->add_diagnostics(result.error()));
                }();
                if(auto result = consume(token_type::right_bracket); !result) {
                    return std::unexpected(result.error());
                }
                auto callee_e = [this, &callee] mutable {
                    if(callee) return *callee;
                    else return ast::expr_id::from_diagnostics(this->add_diagnostics(callee.error()));
                }();
                auto e = ast::index_expr { callee_e, index };
                callee = this->arena.add_expr(e);
            } else if(match_and_advance(token_type::dot)) {
                auto name = [this]{
                    auto result = this->parse_name();
                    if(result) return *result;
                    else return ast::symbol::error_symbol(this->add_diagnostics(result.error()));
                }();
                auto callee_e = [this, &callee] mutable {
                    if(callee) return *callee;
                    else return ast::expr_id::from_diagnostics(this->add_diagnostics(callee.error()));
                }();
                auto e = ast::access_expr { callee_e, name };
                callee = this->arena.add_expr(e);
            } else break;
        }
        return callee;
    }


    auto parser::parse_primary() -> parser_result<ast::expr_id> {
        // TODO add others
        if(match(token_type::identifier)) {       // parse name
            return parse_name_expr();
        } else if(match_and_advance(token_type::left_paren)) {  // parse group "(" formula-expr ")"
            ignore_newline();
            auto e = parse_formula_expr();
            ignore_newline();
            if(auto result = consume(token_type::right_paren); !result) 
                return std::unexpected(result.error());
            return e;
        } else if(auto lit = match_and_advance(token_type::integer_literal)) {
            auto e = ast::literal_expr::from_token(*lit);
            return arena.add_expr(e);
        } else if(auto lit = match_and_advance(token_type::floating_literal)) {
            auto e = ast::literal_expr::from_token(*lit);
            return arena.add_expr(e);
        } else if(auto lit = match_and_advance(token_type::string_literal)) {
            auto e = ast::literal_expr::from_token(*lit);
            return arena.add_expr(e);
        }
        else {
            return std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
        }
    }

    auto parser::parse_fn_arg() -> parser_result<ast::node_span<ast::expr_id>> {
        if(auto result = consume(token_type::left_paren); !result)
            return std::unexpected(result.error());

        auto vec = _compiler.get_scratches().args;
        auto off = vec.size();
        defer cleanup([vec, off] mutable { vec.erase(vec.begin() + off, vec.end()); });

        while(peek() && !match(token_type::right_paren)) {
            ignore_newline();
            ast::expr_id arg = [this]{
                auto result = this->parse_formula_expr();
                if(result) return *result;
                else return ast::expr_id::from_diagnostics(this->add_diagnostics(result.error()));
            }();
            vec.push_back(arg);
            if(match_and_advance(token_type::comma)) {
                ignore_newline();
            } else break;
        }

        if(auto result = consume(token_type::right_paren); !result)
            return std::unexpected(result.error());
        auto fn_arg = this->arena.add_expr_seq(std::span(vec).subspan(off));
        return fn_arg;
    }

    auto parser::parse_name_expr() -> parser_result<ast::expr_id>{
        auto id = consume(token_type::identifier);
        auto e = ast::name_expr { ast::symbol::from_token(*id) };
        return arena.add_expr(e);
    }

    auto parser::parse_name() -> parser_result<ast::symbol> {
        return consume(token_type::identifier)
                .transform([this](auto id) { return ast::symbol::from_token(id); });
    }

    
}