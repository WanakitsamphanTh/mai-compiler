#include "ast/arena.hpp"
#include "def.hpp"
#pragma one
#include "frontend/parser.hpp"
#include "frontned/def.hpp"
#include "common.hpp"

namespace frontend {

    struct resolver_error{};
    struct resolver_output {};


    class resolver {
        compiler& _compiler;
        parser_output ctx;
        ast::ast_arena& arena;
        translation_unit_id id;
    public:
        resolver(compiler&, translation_unit_id, parser_output&&, ast::ast_arena&);
        void resolve();
        resolver_output take() &&;
    private:
        auto register_imports();
        auto register_globals();
    };
}