#pragma once
#include <algorithm>
#include <functional>
#include <type_traits>
#include <vector>
#include <variant>
#include <utility>
#include <span>
#include "def.hpp"
#include "expr.hpp"
#include "frontend/ast/def.hpp"
#include "frontend/ast/decl.hpp"
#include "frontend/ast/stmt.hpp"
#include "frontend/ast/expr.hpp"
#include "frontend/ast/scope.hpp"
#include "frontend/ast/symbol.hpp"
#include "name.hpp"
#include "scope.hpp"
#include "symbol.hpp"
#include "type.hpp"

namespace frontend {
    namespace ast {
        struct ast_arena {
            // formulaic
            std::vector<binary_expr> bin;
            std::vector<unary_expr> un;
            std::vector<call_expr> call;
            std::vector<name_expr> name;
            std::vector<index_expr> index;
            std::vector<access_expr> access;
            std::vector<instant_expr> instant;
            std::vector<literal_expr> lits;
            // non-formulaic
            std::vector<if_expr> _if;
            std::vector<while_expr> _while;
            std::vector<loop_expr> loop;
            std::vector<for_expr> _for;
            std::vector<block> _block;
            // statement
            std::vector<return_stmt> _return;
            std::vector<break_stmt> _break;
            std::vector<continue_stmt> _continue;
            std::vector<region> reg;
            std::vector<assignment> assign;
            // declaration
            std::vector<data_decl> _data;
            std::vector<let_decl> _let;
            std::vector<const_decl> _const;
            std::vector<using_decl> _using;
            std::vector<fn_decl> fn;
            std::vector<impl_decl> impl;
            // name
            std::vector<generic_name> _gen_names;
            std::vector<accessed_name> _acc_names;
            std::vector<symbol_name> _sym_names;
            std::vector<symbol_id> _sym_bindings;

            // type expressions
            std::vector<name_type_expr> _name_types;
            std::vector<slice_type_expr> _slices;
            std::vector<reference_type_expr> _refs;
            std::vector<smart_reference_type_expr> _smart_refs;

            // symbols
            std::vector<symbol> symbols; // side table for name_type_expr

            // others
            std::vector<param> params;
            std::vector<generic_param> gen_params;

            std::vector<symbol_id> symbol_seqs;
            std::vector<stmt_id> stmt_seqs;
            std::vector<expr_id> expr_seqs;

            public:
                ast_arena() = default;
                ast_arena(const ast_arena&) = delete;
                ast_arena(ast_arena&&) = default;

                block_id add_block(block b) {
                    auto index = this->_block.size();
                    this->_block.push_back(b);
                    return { false, index };
                }

                expr_id add_expr(auto&& e) {
                    expr_id id;
                    using T = std::remove_cvref_t<decltype(e)>;
                    if constexpr(std::is_same_v<T, binary_expr>) {
                        id.type = expr_type::binary;
                        id.index = this->bin.size();
                        this->bin.push_back(e);
                    } else if constexpr(std::is_same_v<T, unary_expr>) {
                        id.type = expr_type::unary;
                        id.index = this->un.size();
                        this->un.push_back(e);
                    } else if constexpr(std::is_same_v<T, call_expr>) {
                        id.type = expr_type::call;
                        id.index = this->call.size();
                        this->call.push_back(e);
                    } else if constexpr(std::is_same_v<T, name_expr>) {
                        id.type = expr_type::name;
                        id.index = this->name.size();
                        this->name.push_back(e);
                    } else if constexpr(std::is_same_v<T, index_expr>) {
                        id.type = expr_type::index;
                        id.index = this->index.size();
                        this->index.push_back(e);
                    } else if constexpr(std::is_same_v<T, access_expr>) {
                        id.type = expr_type::access;
                        id.index = this->access.size();
                        this->access.push_back(e);
                    } else if constexpr(std::is_same_v<T, instant_expr>) {
                        id.type = expr_type::instantiation;
                        id.index = this->instant.size();
                        this->instant.push_back(e);
                    } else if constexpr(std::is_same_v<T, if_expr>) {
                        id.type = expr_type::_if;
                        id.index = this->_if.size();
                        this->_if.push_back(e);
                    } else if constexpr(std::is_same_v<T, while_expr>) {
                        id.type = expr_type::_while;
                        id.index = this->_while.size();
                        this->_while.push_back(e);
                    } else if constexpr(std::is_same_v<T, for_expr>) {
                        id.type = expr_type::_for;
                        id.index = this->_for.size();
                        this->_for.push_back(e);
                    } else if constexpr(std::is_same_v<T, loop_expr>) {
                        id.type = expr_type::_loop;
                        id.index = this->loop.size();
                        this->loop.push_back(e);
                    } else if constexpr(std::is_same_v<T, frontend::ast::block>) {
                        id.type = expr_type::block;
                        id.index = this->_block.size();
                        this->_block.push_back(e);
                    } else if constexpr(std::is_same_v<T, frontend::ast::literal_expr>) {
                        id.type = expr_type::literal;
                        id.index = this->lits.size();
                        this->lits.push_back(e);
                    } else {
                        static_assert([]{ return false; }(), ": not an expression or unimplemented");
                    }
                    return id;
                }
                stmt_id add_stmt(auto&& s) {
                    stmt_id id;
                    using T = std::remove_cvref_t<decltype(s)>;
                    if constexpr(std::is_same_v<T, return_stmt>) {
                        id.type = stmt_type::_return;
                        id.index = this->_return.size();
                        this->_return.push_back(s);
                    } else if constexpr(std::is_same_v<T, break_stmt>) {
                        id.type = stmt_type::_break;
                        id.index = this->_break.size();
                        this->_break.push_back(s);
                    } else if constexpr(std::is_same_v<T, continue_stmt>) {
                        id.type = stmt_type::_continue;
                        id.index = this->_continue.size();
                        this->_continue.push_back(s);
                    } else if constexpr(std::is_same_v<T, region>) {
                        id.type = stmt_type::region;
                        id.index = this->reg.size();
                        this->reg.push_back(s);
                    } else if constexpr(std::is_same_v<T, assignment>) {
                        id.type = stmt_type::assignment;
                        id.index = this->assign.size();
                        this->assign.push_back(s);
                    } else if constexpr(std::is_same_v<T, block>) {
                        id.type = stmt_type::block;
                        id.index = this->_block.size();
                        this->_block.push_back(s);
                    } else {
                        static_assert([]{ return false; }(), ": not a statement or unimplemented. Use add_expr_stmt or add_decl_stmt instead.");
                    }
                    return id;
                }
                decl_id add_decl(auto&& d) {
                    decl_id id;
                    using T = std::remove_cvref_t<decltype(d)>;
                    if constexpr(std::is_same_v<T, data_decl>) {
                        id.type = decl_type::data;
                        id.index = this->_data.size();
                        this->_data.push_back(d);
                    }
                    else if constexpr(std::is_same_v<T, fn_decl>) {
                        id.type = decl_type::fn;
                        id.index = this->fn.size();
                        this->fn.push_back(d);
                    }
                    else if constexpr(std::is_same_v<T, const_decl>) {
                        id.type = decl_type::_const;
                        id.index = this->_const.size();
                        this->_const.push_back(d);
                    }
                    else if constexpr(std::is_same_v<T, let_decl>) {
                        id.type = decl_type::_let;
                        id.index = this->_let.size();
                        this->_let.push_back(d);
                    }
                    else if constexpr(std::is_same_v<T, using_decl>) {
                        id.type = decl_type::_using;
                        id.index = this->_using.size();
                        this->_using.push_back(d);
                    }
                    else if constexpr(std::is_same_v<T, impl_decl>) {
                        id.type = decl_type::impl;
                        id.index = this->impl.size();
                        this->impl.push_back(d);
                    } else {
                        static_assert([]{ return false; }(), ": not a declaration or unimplemented");
                    }
                    return id;
                }

                type_expr_id add_type_expr(auto&& e) {
                    type_expr_id id;
                    using T = std::remove_cvref_t<decltype(e)>;
                    if constexpr(std::is_same_v<T, name_type_expr>) {
                        id.kind = type_kind::name;
                        id.index = this->_name_types.size();
                        this->_name_types.push_back(e);
                    }
                    else if constexpr(std::is_same_v<T, slice_type_expr>){
                        id.kind = type_kind::slice;
                        id.index = this->_slices.size();
                        this->_slices.push_back(e);
                    }
                    else if constexpr(std::is_same_v<T, reference_type_expr>){
                        id.kind = type_kind::reference;
                        id.index = this->_refs.size();
                        this->_refs.push_back(e);
                    }
                    else if constexpr(std::is_same_v<T, smart_reference_type_expr>){
                        id.kind = type_kind::smart_reference;
                        id.index = this->_smart_refs.size();
                        this->_smart_refs.push_back(e);
                    }
                    else {
                        static_assert([]{ return false; }(), ": not a type expression or unimplemented.");
                    }
                    return id;
                }

                name_id add_name(auto&& n) {
                    name_id id;
                    using T = std::remove_cvref_t<decltype(n)>;
                    if constexpr(std::is_same_v<T, accessed_name>) {
                        id.type = name_type::access;
                        id.index = this->_acc_names.size();
                        this->_acc_names.push_back(n);
                    } else if constexpr(std::is_same_v<T, generic_name>) {
                        id.type = name_type::generic;
                        id.index = this->_gen_names.size();
                        this->_gen_names.push_back(n);
                    } else if constexpr(std::is_same_v<T, symbol_name>) {
                        id.type = name_type::symbol;
                        id.index = this->_sym_names.size();
                        this->_sym_bindings.push_back(reserved_symbol_id());
                        this->_sym_names.push_back(n);
                    } else {
                        static_assert([]{return false;}(), "not a name object");
                    }
                    return id;
                }

                symbol_id add_symbol(const symbol& sym) {
                    auto id = this->symbols.size();
                    this->symbols.push_back(sym);
                    return id;
                }

                stmt_id add_expr_stmt(auto&& e) {
                    auto e_id = add_expr(e);
                    return { stmt_type::expr, static_cast<uint8_t>(e_id.type), e_id.index };
                }
                stmt_id add_decl_stmt(auto&& d) {
                    auto d_id = add_decl(d);
                    return { stmt_type::decl, static_cast<uint8_t>(d_id.type), d_id.index };
                }

                template<class Self, class F>
                auto visit_all_exprs(this Self& self, F&& visitor) {
                    for(auto& bin: self.bin) visitor(bin);
                    for(auto& un: self.un) visitor(un);
                    for(auto& call: self.call) visitor(call);
                    for(auto& name: self.name) visitor(name);
                    for(auto& index: self.index) visitor(index);
                    for(auto& access: self.access) visitor(access);
                    for(auto& instant: self.instant) visitor(instant);
                    
                    for(auto& _if: self._if) visitor(_if);
                    for(auto& _while: self._while) visitor(_while);
                    for(auto& loop: self.loop) visitor(loop);
                    for(auto& _for: self._for) visitor(_for);
                    for(auto& block: self._block) visitor(block);
                }

                template<class Self, class F>
                auto visit_all_decls(this Self& self, F&& visitor) {
                    for(auto& _data: self._data) visitor(_data);
                    for(auto& _let: self._let) visitor(_let);
                    for(auto& _const: self._const) visitor(_const);
                    for(auto& fn: self.fn) visitor(fn);
                    for(auto& _using: self._using) visitor(_using);
                    for(auto& impl: self.index) visitor(impl);
                }

                template<class Self, class F>
                auto visit_all_stmt(this Self& self, F&& visitor, bool visit_expr, bool visit_decl) {
                    for(auto& _return: self._return) visitor(_return);
                    for(auto& _break: self._break) visitor(_break);
                    for(auto& _continue: self._continue) visitor(_continue);
                    for(auto& assign: self.assign) visitor(assign);
                    for(auto& reg: self.reg) visitor(reg);

                    if(visit_expr) self.visit_all_exprs(visitor);
                    if(visit_decl) self.visit_all_decls(visitor);
                }

                template<class Self, class F>
                auto visit_all_type_exprs(this Self& self, F&& visitor) {
                    for(auto& _name: self._name_types) visitor(_name);
                    for(auto& _slice: self._slices) visitor(_slice);
                    for(auto& _ref: self._refs) visitor(_ref);
                    for(auto& _ref: self._smart_refs) visitor(_ref);
                }

                template<class Self, class F>
                auto visit_all_names(this Self& self, F&& visitor) {
                    for(auto& sym: self._sym_names) visitor(sym);
                    for(auto& gen: self._gen_names) visitor(gen);
                    for(auto& acc: self._acc_names) visitor(acc);
                }

                template<class Self, class F>
                auto visit(this Self& self, expr_id id, F&& visitor) {
                    auto e_index = id.index;
                    switch(id.type) {
                        using enum ast::expr_type;
                        case binary: return std::invoke(std::forward<F>(visitor), self.bin[e_index]);
                        case unary: return std::invoke(std::forward<F>(visitor), self.un[e_index]);
                        case call:  return std::invoke(std::forward<F>(visitor), self.call[e_index]);
                        case index:  return std::invoke(std::forward<F>(visitor), self.index[e_index]);
                        case access:  return std::invoke(std::forward<F>(visitor), self.access[e_index]);
                        case name:  return std::invoke(std::forward<F>(visitor), self.name[e_index]);
                        case instantiation:  return std::invoke(std::forward<F>(visitor), self.instant[e_index]);
                        case _if:  return std::invoke(std::forward<F>(visitor), self._if[e_index]);
                        case _while:  return std::invoke(std::forward<F>(visitor), self._while[e_index]);
                        case _for:  return std::invoke(std::forward<F>(visitor), self._for[e_index]);
                        case _loop:  return std::invoke(std::forward<F>(visitor), self.loop[e_index]);
                        case block:  return std::invoke(std::forward<F>(visitor), self._block[e_index]);
                        case literal:  return std::invoke(std::forward<F>(visitor), self.lits[e_index]);
                        case error: return visitor.visit_error(id);
                        default: {
                            std::unreachable();
                        }
                    }
                }

                template<class Self, class F>
                auto visit(this Self& self, stmt_id id, F&& visitor) {
                    switch(id.type) {
                        using enum ast::stmt_type;
                        case _return:
                            return std::invoke(std::forward<F>(visitor), self._return[id.index]);
                        case _break:
                            return std::invoke(std::forward<F>(visitor), self._break[id.index]);
                        case _continue:
                            return std::invoke(std::forward<F>(visitor), self._continue[id.index]);
                        case block:
                            return std::invoke(std::forward<F>(visitor), self._block[id.index]);
                        case region:
                            return std::invoke(std::forward<F>(visitor), self.reg[id.index]);
                        case assignment:
                            return std::invoke(std::forward<F>(visitor), self.assign[id.index]);
                        case decl: {
                            auto _decl = id.into_decl_id();
                            return self.visit(_decl, std::forward<F>(visitor));
                        }
                        case expr: {
                            auto _expr = id.into_expr_id();
                            return self.visit(_expr, std::forward<F>(visitor));
                        }
                        case error: return visitor.visit_error(id);
                        default:
                            std::unreachable();
                    }
                }
                template<class Self, class F>
                auto visit(this Self& self, decl_id id, F&& visitor) {
                    switch(id.type) {
                        using enum decl_type;
                        case _let: return std::invoke(std::forward<F>(visitor), self._let[id.index]);
                        case fn: return std::invoke(std::forward<F>(visitor), self.fn[id.index]);
                        case _const: return std::invoke(std::forward<F>(visitor), self._const[id.index]);
                        case _using: return std::invoke(std::forward<F>(visitor), self._using[id.index]);
                        case data: return std::invoke(std::forward<F>(visitor), self._data[id.index]);
                        case impl: return std::invoke(std::forward<F>(visitor), self.impl[id.index]);
                        case error: return visitor.visit_error(id);
                        default: std::unreachable();
                    }
                }

                template<class Self, class F>
                auto visit(this Self& self, name_id id, F&& visitor) {
                    switch(id.type) {
                        case name_type::symbol: return std::invoke(std::forward<F>(visitor), self._sym_names[id.index]);
                        case name_type::generic: return std::invoke(std::forward<F>(visitor), self._gen_names[id.index]);
                        case name_type::access: return std::invoke(std::forward<F>(visitor), self._acc_names[id.index]);
                        case name_type::error: return visitor.visit_error(id);
                        default: std::unreachable();
                    }
                }

                template<class Self, class F>
                auto visit(this Self& self, type_expr_id id, F&& visitor) {
                    if(id.is_primitive()) return std::invoke(std::forward<F>(visitor), id.kind);
                    else if(id.is_bad_type()) {
                        return visitor.visit_error(id);
                    }
                    else if(id.is_non_primitive()) {
                        switch(id.kind) {
                            using enum type_kind;
                            case name: return std::invoke(std::forward<F>(visitor), self.slices[id.index]);
                            case slice: return std::invoke(std::forward<F>(visitor),  self._slices[id.index]);
                            case reference: return std::invoke(std::forward<F>(visitor),  self._refs[id.index]);
                            case smart_reference: return std::invoke(std::forward<F>(visitor),  self._smart_refs[id.index]);
                            default: std::unreachable();
                        }
                    }
                }

                template<class Self, class F>
                auto visit_block(this Self& self, block_id id, F&& visitor) {
                    if(id.error) {
                        return visitor.visit_error(id);
                    } else {
                        return std::invoke(std::forward<F>(visitor), self._block[id.index]);
                    }
                }


                fn_param add_params(std::span<const param> params) {
                    auto off = this->params.size();
                    auto len = params.size();
                    this->params.append_range(params);
                    return fn_param { off, len };
                }

                node_span<expr_id> add_expr_seq(std::span<const expr_id> seq) {
                    auto off = this->expr_seqs.size();
                    auto len = seq.size();
                    this->expr_seqs.append_range(seq);
                    return { off, len };
                }

                node_span<stmt_id> add_stmt_seq(std::span<const stmt_id> seq) {
                    auto off = this->stmt_seqs.size();
                    auto len = seq.size();
                    this->stmt_seqs.append_range(seq);
                    return { off, len };
                }

                node_span<symbol_id> add_symbol_seq(std::span<const symbol_id> seq) {
                    auto off = this->symbol_seqs.size();
                    auto len = seq.size();
                    this->symbol_seqs.append_range(seq);
                    return { off, len };
                }

                std::span<const expr_id> get_sequence(node_span<expr_id> seq) const {
                    return std::span<const expr_id>(this->expr_seqs).subspan(seq.off, seq.count);
                }
                std::span<const stmt_id> get_sequence(node_span<stmt_id> seq) const {
                    return std::span<const stmt_id>(this->stmt_seqs).subspan(seq.off, seq.count);
                }
                std::span<const symbol_id> get_sequence(node_span<symbol_id> seq) const {
                    return std::span<const symbol_id>(this->symbol_seqs).subspan(seq.off, seq.count);
                }
                
            };
    }
}