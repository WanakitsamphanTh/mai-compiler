#pragma once

#include "arena.hpp"
#include "decl.hpp"
#include "def.hpp"
#include "expr.hpp"
#include "frontend/ast/def.hpp"
#include "type.hpp"
#include <print>

namespace std {
    template<>
    struct formatter<frontend::ast::expr_type> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(frontend::ast::expr_type type, std::format_context& ctx) const {
            return std::format_to(ctx.out(), "{}", frontend::ast::get_string(type));
        }
    };

    template<>
    struct formatter<frontend::ast::decl_type> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(frontend::ast::decl_type type, std::format_context& ctx) const {
            return std::format_to(ctx.out(), "{}", frontend::ast::get_string(type));
        }
    };

    template<>
    struct formatter<frontend::ast::stmt_type> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(frontend::ast::stmt_type type, std::format_context& ctx) const {
            return std::format_to(ctx.out(), "{}", frontend::ast::get_string(type));
        }
    };


    template<>
    struct formatter<frontend::ast::expr_id> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(frontend::ast::expr_id id, std::format_context& ctx) const {
            return std::format_to(ctx.out(), "expr({},{})", id.type, id.index);
        }
    }; 

    template<>
    struct formatter<frontend::ast::decl_id> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(frontend::ast::decl_id id, std::format_context& ctx) const {
            return std::format_to(ctx.out(), "decl({},{})", id.type, id.index);
        }
    }; 

    template<>
    struct formatter<frontend::ast::stmt_id> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(frontend::ast::stmt_id id, std::format_context& ctx) const {
            std::format_to(ctx.out(), "stmt({}", id.type, id.index);
            switch(id.type) {
                using enum frontend::ast::stmt_type;
                case expr:
                    return std::format_to(ctx.out(), "={}", id.into_expr_id());
                case decl:
                    return std::format_to(ctx.out(), "={}", id.into_decl_id());
                default: {}
            }
            return std::format_to(ctx.out(), ")");
        }
    }; 
}

namespace frontend {
    namespace ast {
        enum class debug_type { flat, deep };
        template<debug_type T>
        struct node_debug {
            const ast_arena& arena;
            size_t indent;
        public:
            node_debug(const ast_arena& arena): arena(arena), indent(0) {}
            // decl
            void operator()(const fn_decl& f) {
                write_indent(); std::println("[function declaration]");
                add_indent(); {
                    write_indent(); std::println("name: {}", f.fn_name);
                    write_indent(); std::println("params: {}:{} (count={})", f.params.argoff, f.params.argoff + f.params.argc, f.params.argc);
                    write_indent(); std::print("return type: ");
                    if(!f.return_type.is_reserved()) {
                        std::println("{}", f.return_type);
                    }
                    else std::println("unspecified");
                    write_indent(); std::println("body: ");
                    add_indent();
                        arena.visit(f.body, *this);
                    sub_indent();
                } sub_indent();
            }
            void operator()(const let_decl& decl) {
                write_indent(); std::println("[let declaration]");
                add_indent(); {
                    write_indent(); std::println("name: {}", decl.name);
                    write_indent(); std::print("type:");
                    if(!decl.type.is_reserved()) {
                        std::println(" {}:{}", static_cast<uint8_t>(decl.type.kind), decl.type.index);
                    } else {
                        std::println("unspecified");
                    }
                    write_indent(); std::print("init:");
                    if(decl.init == reserved_expr_id()) {
                        std::println("unspecified");
                    } else {
                        std::println("");
                        add_indent();
                        arena.visit(decl.init, *this);
                        sub_indent();
                    }
                }
                sub_indent();
            }
            void operator()(const block& b) {
                auto range = arena.get_sequence(b.body);
                write_indent(); std::println("[block]");
                add_indent();
                    write_indent(); std::println("offset: {}", b.body.off);
                    write_indent(); std::println("count: {}", b.body.count);
                    write_indent(); std::println("children: ");
                    add_indent();
                        for(auto& id: range) {
                            write_indent(); std::println("({:#x})", *reinterpret_cast<const uint64_t*>(&id));
                            arena.visit(id, *this);
                        }
                    sub_indent();
                    if(b.tail != reserved_expr_id()) {
                        write_indent(); std::println("tail: ");
                        add_indent();
                            arena.visit(b.tail, *this);
                        sub_indent();
                    }
                sub_indent();
            }
            // expr
            void operator()(const call_expr& e) {
                write_indent(); std::println("[call expression]");
                write_indent(); std::println("callee:");
                add_indent();
                    arena.visit(e.callee, *this);
                sub_indent();
                write_indent(); std::print("args: ");
                if(e.args.is_error()) std::println("[error]");
                else {
                    std::println("{}:{} (count={})", e.args.off, e.args.off + e.args.count, e.args.count);
                    auto seq = arena.get_sequence(e.args);
                    add_indent();
                        for(auto i = 0; i < seq.size(); i++) {
                            write_indent(); std::println("arg[{}]:", i);
                            add_indent();
                                arena.visit(seq[i], *this);
                            sub_indent();
                        }
                    sub_indent();
                }
            }
            void operator()(const access_expr& e) {
                write_indent(); std::println("[access]");
                write_indent(); std::println("accessee: ");
                add_indent();
                    arena.visit(e.lhs, *this);
                sub_indent();
                write_indent(); std::print("member: ");
                if(e.member.is_error()) std::println("[error symbol]");
                else {
                    std::println("{}:{}", static_cast<uint8_t>(e.member.type), e.member.index);
                }
            }
            void operator()(const if_expr& e){
                write_indent(); std::println("[if]");
                add_indent();
                write_indent(); std::println("cond:");
                add_indent();
                    arena.visit(e.cond, *this);
                sub_indent();
                write_indent(); std::println("then branch:");
                add_indent();
                    arena.visit_block(e.body, *this);
                sub_indent();
                if(e.else_branch) {
                    write_indent(); std::println("else branch:");
                    add_indent();
                        arena.visit(*e.else_branch, *this);
                    sub_indent();
                }
                sub_indent();
            }
            void operator()(const while_expr& e){
                write_indent(); std::println("[while]");
                add_indent();
                write_indent(); std::println("cond:");
                add_indent();
                    arena.visit(e.cond, *this);
                sub_indent();
                write_indent(); std::println("body:");
                add_indent();
                    arena.visit_block(e.body, *this);
                sub_indent();
                sub_indent();
            }
            void operator()(const loop_expr& e){
                write_indent(); std::println("[loop]");
                add_indent();
                write_indent(); std::println("body:");
                add_indent();
                    arena.visit_block(e.body, *this);
                sub_indent();
                sub_indent();
            }
            void operator()(const name_expr& n) {
                write_indent(); std::println("[name]");
            }
            void operator()(const literal_expr& _) {
                write_indent(); std::println("literal value");
            }
            void operator()(const binary_expr& e) {
                write_indent();std::println("[binary expression]");
                add_indent();
                    write_indent(); std::println("op: {}", static_cast<uint8_t>(e.op));
                    write_indent(); std::println("lhs: {}", e.lhs);

                    add_indent();
                        arena.visit(e.lhs, *this);
                    sub_indent();

                    write_indent(); std::println("rhs: {}", e.rhs);
                    add_indent();
                        arena.visit(e.rhs, *this);
                    sub_indent();
                sub_indent();
            }
            void operator()(const unary_expr& e) {
                write_indent(); std::println("[unary expression]");
                add_indent();
                    write_indent(); std::println("op: {}", static_cast<uint8_t>(e.op));
                    write_indent(); std::println("operand: {}", e.operand);
                    add_indent();
                        arena.visit(e.operand, *this);
                    sub_indent();
                sub_indent();
            }
            void operator()(const auto& _) {
                write_indent(); std::println("[unknown node]");
            }

            void visit_error(auto id) {
                write_indent(); std::println("[error node]");
            }

            void write_indent() {
                for(auto i = 0; i < indent * 4; i++) 
                    putchar(' ');
            }
            auto add_indent() { indent += 1; }
            auto sub_indent() { indent -= 1; }
        };
    }
}