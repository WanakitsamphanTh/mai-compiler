#include "frontend/compiler.hpp"
#include "frontend/resolver.hpp"
#include "frontend/resolver_impl.hpp"
#include "defer.hpp"
#include <algorithm>

namespace frontend {
    resolver::resolver(
                        compiler& com, 
                        translation_unit_id id, 
                        parser_output&& ctx
                    )
        : _compiler(com), id(id), ctx(std::move(ctx)), arena(com.get_ast_arena()),
        scope(ast::reserved_scope_id()), global_symbols{0,0} {
            register_globals();
        }
    void resolver::register_imports(){}
    void resolver::register_globals() {
        auto& vec = _compiler.get_scratches().sym_id_seq;
        auto off = vec.size();

        for(auto& id: ctx.globals) {
            switch(id.type) {
                case ast::decl_type::fn: {
                    const auto& node = arena.fn[id.index];
                    ast::symbol entry { node.fn_name, ast::symbol_type::fn };
                    vec.push_back(arena.add_symbol(entry));
                    break;
                }
                case ast::decl_type::data:
                    add_diagnostics(resolver_error::unimplemented(__PRETTY_FUNCTION__, "ast::decl_type::data"));
                    break;
                case ast::decl_type::_const:
                    add_diagnostics(resolver_error::unimplemented(__PRETTY_FUNCTION__, "ast::decl_type::const"));
                    break;
                case ast::decl_type::error: { 
                    break;
                }
                default: {
                    std::unreachable();
                }
            }
        }

        std::sort(vec.begin() + off, vec.end(), [this](auto l, auto r) { 
            auto& arena = this->arena;
            return arena.symbols[l].string_id - arena.symbols[r].string_id; 
        });
        this->global_symbols = arena.add_symbol_seq(std::span<const ast::symbol_id>(vec).subspan(off));
        vec.erase(vec.begin() + off, vec.end());
    }
    
    void resolver::resolve_fn(){}
    void resolver::resolve_stmt(){}
    void resolver::resolve_expr(){}
    void resolver::register_local(){}

    uint32_t resolver::add_diagnostics(resolver_error&& e) {
        return _compiler.add_diagnostics(id, e);
    }
}