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

    std::optional<ast::binary_op> get_binary_op(token_type type) {
        switch(type) {
            case token_type::op_greater:
                return ast::binary_op::gt;
            case token_type::op_greater_eq:
                return ast::binary_op::ge;
            case token_type::op_less:
                return ast::binary_op::lt;
            case token_type::op_less_eq:
                return ast::binary_op::le;
            case token_type::op_add:
                return ast::binary_op::add;
            case token_type::op_minus:
                return ast::binary_op::sub;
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

    std::optional<uint32_t> operator_precedence(ast::binary_op op) {
        switch(op){
            using enum ast::binary_op;
            case logic_or:
                return 1;
            case logic_and:
                return 2;

            case eq:
            case neq:
                return 4;

            case gt:
            case ge:
            case lt:
            case le:
                return 5;
            
            case bitwise_or:
                return 6;
            case bitwise_and:
                return 7;
            
            case add:
            case sub:
                return 8;

            case mul:
            case div:
            case mod:
                return 9;

            default: {
                return std::nullopt;
            }
        }
        std::unreachable();
    }

    parser::parser(compiler& _compiler, uint32_t uint_id, lexer_output&& ctx)
            : _compiler(_compiler), unit_id(uint_id), ctx(std::move(ctx)), arena(_compiler.get_ast_arena()), cursor(0), in_panic_mode(false) {}

    uint32_t parser::add_diagnostics(const parser_error& e) {
        return _compiler.add_diagnostics(unit_id, e);
    }

    void parser::parse() {
        while(cursor < ctx.tokens.size()) {
            auto decl = parse_global();
            globals.push_back(decl);
        }
    }

    auto parser::parse_global() -> ast::decl_id{
        auto token = *advance();
        switch(token.type) {
            case token_type::word_fn:
                return parse_fn();
            case token_type::word_using:
                throw std::unexpected(parser_error::unimplemented(cursor - 1, __PRETTY_FUNCTION__));
            case token_type::word_data:
                return parse_data();
            case token_type::word_const: 
                throw std::unexpected(parser_error::unimplemented(cursor - 1, __PRETTY_FUNCTION__));
            default: {
                throw std::unexpected(parser_error::invalid_token(cursor - 1));
            }
        }
    }

    auto parser::parse_data() -> ast::decl_id{
        throw std::unexpected(parser_error::unimplemented(cursor - 1, __PRETTY_FUNCTION__));
    }

    auto parser::parse_fn() -> ast::decl_id {
        /* parse name */
        auto name = consume(token_type::identifier);
        if(!name) {
            auto id = this->add_diagnostics(name.error());
            skip_until_newline();
            return ast::decl_id::from_diagnostics(id);
        }
        uint32_t fn_name = name->val.as_u64();

        /* TODO: add generics */
        /* parse parameters */
        auto param = parse_fn_parameter();
        ignore_newline();

        /* parse return types*/
        ast::type_expr_id return_type = ast::reserved_type_expr_id();
        if(match_and_advance(token_type::op_arrow))
            return_type = parse_type_expr();

        /* parse body: "=" expr | block */
        ignore_newline();
        ast::expr_id body = [this]{
            if(this->match_and_advance(token_type::op_assign)) {
                return this->parse_expr();
            } else {
                auto _block = this->parse_block();
                return ast::expr_id { 
                    _block.error ? ast::expr_type::error : ast::expr_type::block, 
                    _block.index
                };
            }
        }();
        
        ignore_newline();
        ast::fn_decl fn { fn_name, param, return_type, body };
        return arena.add_decl(fn);
    }

    auto parser::parse_fn_parameter() -> ast::fn_param {
        // use shared scratches vector
        auto& param_vec = _compiler.get_scratches().params;
        auto scratch_offset = param_vec.size();
        defer cleanup([&] { param_vec.erase(param_vec.begin() + scratch_offset, param_vec.end()); });

        if(auto result = consume(token_type::left_paren); !result)
            throw std::unexpected(result.error());
        
        while(!match(token_type::right_paren)) {
            throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
        }

        if(auto result = consume(token_type::right_paren); !result)
            throw std::unexpected(result.error());

        auto param = arena.add_params(std::span(param_vec).subspan(scratch_offset));
        return param;
    }

    auto parser::parse_block() -> ast::block_id {
        auto& stmt_seq = _compiler.get_scratches().stmt_seq;
        auto stmt_off = stmt_seq.size();

        defer cleanup([&stmt_seq, stmt_off] mutable { stmt_seq.erase(stmt_seq.begin() + stmt_off, stmt_seq.end()); });

        if(auto result = consume(token_type::left_brace); !result) {
            auto id = this->add_diagnostics(result.error());
            return ast::block_id::from_diagnostics(id);
        }

        ast::expr_id tail = ast::reserved_expr_id();

        while(true) {
            ignore_newline();
            if(match(token_type::right_brace) || !peek()) 
                break;

            // TODO: handle multiple tail expressions?
            if(match_and_advance(token_type::op_assign)) {
                tail = this->parse_expr();
                ignore_newline();
                break;
            }

            auto stmt = this->parse_stmt();
            stmt_seq.push_back(stmt);
        }

        if(auto result = consume(token_type::right_brace); !result) {
            this->add_diagnostics(result.error());
            skip_until_newline();
        }

        auto span = arena.add_stmt_seq(std::span<const ast::stmt_id>(stmt_seq).subspan(stmt_off));

        return this->arena.add_block({ span, tail });
    }

    auto parser::parse_stmt() -> ast::stmt_id {
        auto tok = *peek_type();
        switch(tok) {
            case token_type::word_let: {
                return ast::stmt_id::from_decl_id(parse_let());
            }
            case token_type::word_const: throw std::unexpected(parser_error::unimplemented(cursor,__PRETTY_FUNCTION__));
            case token_type::word_using: throw std::unexpected(parser_error::unimplemented(cursor,__PRETTY_FUNCTION__));

            case token_type::word_return: throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_break: throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_continue: throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_region: throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::left_brace: {
                auto id = parse_block();
                return ast::stmt_id { 
                    id.error ? ast::stmt_type::error : ast::stmt_type::block, 
                    id.index 
                };
            }

            default: return parse_assignment();
        }
    }

    auto parser::parse_let() -> ast::decl_id {
        advance();
        bool mut = static_cast<bool>(match_and_advance(token_type::word_mut));
        
        auto id_result = consume(token_type::identifier);
        if(!id_result) {
            auto id = add_diagnostics(id_result.error());
            skip_until_newline();
            return ast::decl_id::from_diagnostics(id);
        }

        uint32_t name = id_result->val.as_u64();
        ast::type_expr_id type = ast::reserved_type_expr_id();

        if(match_and_advance(token_type::colon)) {
            type = parse_type_expr();
        }

        ast::expr_id init = ast::reserved_expr_id();
        if(match_and_advance(token_type::op_assign)) {
            init = parse_expr();
        }

        if(auto result = consume_newline(); !result) {
            add_diagnostics(result.error());
            skip_until_newline();
        }
        
        ast::let_decl decl { name, type, init, mut };
        return arena.add_decl(decl);
    }

    auto parser::parse_assignment() -> ast::stmt_id {
        auto e = parse_expr();   
        auto assign_op = this->peek_type().and_then(get_assign_op);
        if(assign_op){
            advance();
            auto rhs = parse_expr();
            ast::assignment assign { *assign_op, e, rhs };
            return this->arena.add_stmt(assign);
        }
        else return ast::stmt_id::from_expr_id(e);;
    }

    auto parser::parse_type_expr() -> ast::type_expr_id {
        if(auto tok = peek_type()) {
            switch(*tok) {
                case token_type::i8: advance(); return { ast::type_kind::i8 };
                case token_type::i16: advance();  return { ast::type_kind::i16 };
                case token_type::i32: advance();  return { ast::type_kind::i32 };
                case token_type::i64: advance();  return { ast::type_kind::i64 };
                case token_type::u8: advance(); return { ast::type_kind::u8 };
                case token_type::u16: advance();  return { ast::type_kind::u16 };
                case token_type::u32: advance(); return { ast::type_kind::u32 };
                case token_type::u64: advance(); return { ast::type_kind::u64 };
                case token_type::f32: advance(); return { ast::type_kind::f32 };
                case token_type::f64: advance(); return { ast::type_kind::f64 };
                default: {}
            }
        }
        if(match_and_advance(token_type::op_exclamation)) 
            return ast::type_expr_id { ast::type_kind::never, 0 };
        else if(match_and_advance(token_type::left_paren)) {
            if(match_and_advance(token_type::right_paren))
                return ast::type_expr_id { ast::type_kind::unit, 0 };
            else {
                cursor--;
                return parse_type_tuple();
            }
        }
        else {
            if(match_and_advance(token_type::op_ampersand)) return parse_ref_type_expr();
            throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
        }
    }    

    auto parser::parse_type_tuple() -> ast::type_expr_id {
        throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
    }

    auto parser::parse_ref_type_expr() -> ast::type_expr_id {
        std::optional<ast::ref_kind> ref_kind;
        std::optional<ast::ref_region> ref_reg;

        auto qualifier = [this] {
            if(this->match_and_advance(token_type::word_mut)) {
                return ast::ref_qualifier::mut;;
            } else if(this->match_and_advance(token_type::word_uninit)) {
                return ast::ref_qualifier::uninit;;
            } else if(this->match_and_advance(token_type::word_raw)) {
                return ast::ref_qualifier::raw;;
            } else {
                return ast::ref_qualifier::immut;
            }
        }();

        
        if(this->match_and_advance(token_type::word_strong)) {
            ref_kind = ast::ref_kind::strong;
        }
        else if(this->match_and_advance(token_type::word_weak)) {
            ref_kind = ast::ref_kind::weak;
        }
        else if(this->match_and_advance(token_type::word_own)) {
            ref_kind = ast::ref_kind::own;
        } 
        

        if(this->match_and_advance(token_type::apostrophy)) {
            auto reg_name = this->consume(token_type::identifier);
            if(!reg_name) ref_reg = ast::error_reg_ref { this->add_diagnostics(reg_name.error()) };
            else {
                auto txt = this->_compiler.get_stringpool().string(static_cast<uint32_t>(reg_name->val.as_u64()));
                if(txt.compare("_") == 0) {
                    ref_reg = ast::infer_reg_ref{};
                } if(txt.compare("heap") == 0) {
                    ref_reg = ast::heap_ref{};
                } else {
                    auto name_id = this->arena.add_name(ast::symbol_name { reg_name->val.as_u64() });
                    ref_reg = ast::symbol_reg_ref { name_id };
                }
            }
        }

        auto target = parse_type_expr();

        if(ref_kind) {
            auto reg = [&ref_reg] -> ast::ref_region { if(ref_reg) return *ref_reg; else return ast::heap_ref{}; }();
            ast::smart_reference_type_expr e { qualifier, *ref_kind, reg, target };
            auto id = this->arena.add_type_expr(e);
            return id;
        }
        else {
            // TODO: add error handling for invalid reference
            ast::reference_type_expr e { qualifier, target };
            auto id = this->arena.add_type_expr(e);
            return id;
        }

    }
    
    auto parser::parse_slice_type_expr() -> ast::type_expr_id {
        throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
    }
    auto parser::parse_name_type_expr() -> ast::type_expr_id {
        throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
    }

    auto parser::parse_expr() -> ast::expr_id {
        auto tok = *peek_type();
        switch(tok) {
            case token_type::word_if:
                advance();
                return parse_if();
            case token_type::word_while:
                advance();
                return parse_while();
            case token_type::word_for:
                throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
            case token_type::word_loop:
                return parse_loop();
            case token_type::left_brace: {
                    auto id = parse_block();
                    return ast::expr_id {
                        id.error ? ast::expr_type::error : ast::expr_type::block,
                        id.index
                    };
                }
            default:
                return parse_formula_expr();
        }
    }

    auto parser::parse_if() -> ast::expr_id {
        auto cond = parse_formula_expr();
        auto then_branch = parse_block();
        auto else_branch = 
            match_and_advance(token_type::word_else)
                .transform([this](auto&& _) -> ast::expr_id {
                    if(match_and_advance(token_type::word_if)) return parse_if();
                    else {
                        auto branch = parse_block();
                        return ast::expr_id { ast::expr_type::block, branch.index };
                    }
                });
        auto e = ast::if_expr { cond, then_branch, else_branch };
        return arena.add_expr(e);
    }
    auto parser::parse_while() -> ast::expr_id {
        auto cond = parse_formula_expr();
        auto body = parse_block();
        ast::while_expr e { cond, body };
        return arena.add_expr(e);
    }
    auto parser::parse_loop() -> ast::expr_id {
        auto body = parse_block();
        ast::loop_expr e { body };
        return arena.add_expr(e);
    }

    auto parser::parse_formula_expr() -> ast::expr_id {
        return parse_binary(0);
    }

    auto parser::parse_binary(uint32_t min_prec) -> ast::expr_id {
        auto lhs = parse_unary();
        while(true){
            auto op = peek_type().and_then(get_binary_op);
            auto prec = op.and_then(operator_precedence);
            if(!prec.has_value() || *prec < min_prec) {
                break;
            }
            advance();
            ignore_newline();
            auto rhs = parse_binary(*prec + 1);
            auto e = ast::binary_expr { *op, lhs, rhs };
            lhs = this->arena.add_expr(e);
        }
        return lhs;
    }
        
    auto parser::parse_unary() -> ast::expr_id {
        auto op = peek_type()
            .and_then([this](auto type){
                ignore_newline();
                return get_unary_op(type)
                    .transform([this](auto op) {
                        this->advance();
                        return op;
                    });
            });

        if(op) {
            auto operand = parse_unary();
            ast::unary_expr e {
                *op,
                operand
            };
            return this->arena.add_expr(e);
        } else return parse_call();
    }

    auto parser::parse_call() -> ast::expr_id {
        auto callee = parse_primary();
        while(true) {
            if(match(token_type::left_paren)){
                auto param = parse_fn_arg_or_tuple();
                ast::call_expr call { callee, param};
                callee = this->arena.add_expr(call);
            } else if(this->match_and_advance(token_type::left_bracket)) {
                auto index = this->parse_formula_expr();
                ignore_newline();
                if(auto result = consume(token_type::right_bracket); !result) {
                    this->add_diagnostics(result.error());
                    skip_until_newline();
                }
                auto e = ast::index_expr { callee, index };
                callee = this->arena.add_expr(e);
            } else if(match_and_advance(token_type::dot)) {
                auto name = this->parse_name();
                auto e = ast::access_expr { callee, name };
                callee = this->arena.add_expr(e);
            } else break;
        }
        return callee;
    }


    auto parser::parse_primary() -> ast::expr_id {
        // TODO add others
        if(match(token_type::identifier)) {       // parse name
            return parse_name_expr();
        } else if(match_and_advance(token_type::left_paren)) {  // parse group "(" formula-expr ")"
            ignore_newline();
            auto e = parse_formula_expr();
            ignore_newline();
            if(auto result = consume(token_type::right_paren); !result) {
                this->add_diagnostics(result.error());
                skip_until_newline();
            }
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
            throw std::unexpected(parser_error::unimplemented(cursor, __PRETTY_FUNCTION__));
        }
    }

    auto parser::parse_fn_arg_or_tuple() -> ast::node_span<ast::expr_id> {
        if(auto result = consume(token_type::left_paren); !result) {
            auto id = this->add_diagnostics(result.error());
            return ast::node_span<ast::expr_id>::from_diagnostics(id);
        }

        auto vec = _compiler.get_scratches().args;
        auto off = vec.size();
        defer cleanup([&vec, off] mutable { vec.erase(vec.begin() + off, vec.end()); });

        while(peek() && !match(token_type::right_paren)) {
            ignore_newline();
            ast::expr_id arg = this->parse_formula_expr();
            vec.push_back(arg);
            if(match_and_advance(token_type::comma)) {
                ignore_newline();
            } else break;
        }

        if(auto result = consume(token_type::right_paren); !result) {
            auto id = this->add_diagnostics(result.error());
            skip_until_newline();
            return ast::node_span<ast::expr_id>::from_diagnostics(id);
        }

        auto fn_arg = this->arena.add_expr_seq(std::span(vec).subspan(off));
        return fn_arg;
    }

    auto parser::parse_name_expr() -> ast::expr_id{
        auto name = parse_name();
        ast::name_expr e { name };
        return arena.add_expr(e);
    }

    auto parser::parse_name() -> ast::name_id {
         // TODO: add generics and ::
        auto result = consume(token_type::identifier);
        if(result) {
            //auto sym = ast::symbol::from_token(*result); 
            return this->arena.add_name(ast::symbol_name { static_cast<uint32_t>(result->val.as_u64()) });
        } else {
            auto id = this->add_diagnostics(result.error());
            return ast::name_id::from_diagnostics(id);
        }
    }

    
}