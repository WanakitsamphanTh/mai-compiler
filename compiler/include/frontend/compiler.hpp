#pragma once
#include <cstdint>
#include <variant>
#include <vector>
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "memory.hpp"

namespace frontend {
    using source_id = uint32_t;

    class translation_source {
        source_id file_id;
        string_id name_id;
    };

    using translation_unit = std::variant<
        translation_source,
        lexer,
        parser
    >;

    struct compiler_diagnostics {
        std::vector<lexer_error> _lexer;
        std::vector<parser_error> _parser;
    };

    using declaration 
        = std::variant<
            const_decl,
            static_decl,
            import_decl,
            struct_decl,
            fn_decl
        >;

    struct global_decl {
        source_id source;
        declaration body;
    };

    struct decl_ref {
        bool global;    // true: search from global declaration vector
                        // false: search from translation unit local AST
        decl_id id;
    };

    struct resolved_symbol {
        decl_ref ref;
        symbol_kind kind;
    };

    class semantic_compiler {
        std::vector<std::string> source_files;
        string_pool strings;

        std::vector<translation_unit> units;
        compiler_diagnostics diagnostics;

        // output
        symbol_table resolved_symbols;
        type_pool types;
        ast_arena<resolved> ast_arena;
        std::vector<global_decl> global_decls;
    
    };

    class ir_compiler {
        std::vector<std::string> source_files;
        string_pool strings;
        type_table type_identities;
        std::vector<global_decl> global_decls;
        ast_arena<resolved> ast_arena;
        symbol_table resolved_symbols;

        ir_diagnostics diagnostics;
    };

    template<class Phase>
    class ast_arena {
        std::vector<expression<Phase>> exprs;
        std::vector<declaration<Phase>> decls;
        std::vector<statement<Phase>> stmts;

        // arena
        std::vector<param> params;
        std::vector<decl_span> bodies;
      
    };
}
/* resolver procedure
1. register public declarared name
2. resolve symbols
3. register types
4. resolve symbol type (may retract to 3)
*/

/* ir procedure (since IR, everything is done in central arena)
- resolve type identitty
- fold constants
- instantiate generics
*/