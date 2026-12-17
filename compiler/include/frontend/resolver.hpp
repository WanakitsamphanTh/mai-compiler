#pragma once

#include "ast/arena.hpp"
#include "ast/def.hpp"
#include "ast/scope.hpp"
#include "def.hpp"
#include <cstdint>
#pragma one
#include "frontend/parser.hpp"
#include "frontend/def.hpp"
#include "common.hpp"

namespace frontend {

    enum class resolver_error_type {
        unimplemented
    };
    struct resolver_error {
        resolver_error_type type;
        union {
            struct {
                const char* where;
                const char* info;
            } unimplemented;
        } ctx;
        static constexpr resolver_error unimplemented(const char* where, const char* info) {
            return { resolver_error_type::unimplemented, { .unimplemented { where, info }} };
        }
    };

    class resolver {
        // contexts
        compiler& _compiler;
        parser_output ctx;
        ast::ast_arena& arena;
        translation_unit_id id;
        
        //data
        ast::scope_id scope;
        ast::node_span<ast::symbol_id> global_symbols;
    public:
        resolver(compiler&, 
                translation_unit_id, 
                parser_output&& 
            );
        void resolve();
    private:
        void register_imports();
        void register_globals();
        void resolve_fn();
        void resolve_stmt();
        void resolve_expr();
        void register_local();
        uint32_t add_diagnostics(resolver_error&&);

    private:
        class expr_resolver;
        class stmt_resolver;
        class decl_resolver;
    };

    
}