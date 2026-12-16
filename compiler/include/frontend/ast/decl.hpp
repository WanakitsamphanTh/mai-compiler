#pragma once
#include "def.hpp"
#include "frontend/ast/def.hpp"
#include "frontend/ast/stmt.hpp"
#include "frontend/def.hpp"
#include "type.hpp"
#include <cstdint>
#include <variant>

namespace frontend {
    namespace ast {
        struct data_prop {
            bool free = false;
            node_span<type_expr_id> free_cond {0,0};
        };

        struct data_decl {
            uint32_t name;
            data_prop prop;
            uint32_t def_id;
        };

        struct struct_field {
            uint32_t name;
            type_expr_id type;
        };

        struct enum_variant {
            uint32_t name;
            type_expr_id type;
        };

        struct enum_decl {
            node_span<enum_decl> variants;
        };

        struct struct_decl {
            node_span<struct_field> fields;
        };

        struct let_decl {
            uint32_t name;
            type_expr_id type;
            expr_id init;
            bool mut = false;
        };
        struct const_decl {
            uint32_t name;
            type_expr_id type;
            expr_id init;
        };

        struct fn_param {
            uint32_t argoff = 0;
            uint32_t argc = 0;
            static constexpr fn_param from_diagnostics(uint32_t id) {
                return { id, 0xffffffff };
            }
            constexpr bool is_error() const {
                return argc == 0xffffffff; 
            }
        };
        
        struct param {
            uint32_t param_name;
            type_expr_id type;
            static constexpr param from_diagnostics(uint32_t id) {
                return { id, reserved_type_expr_id() };
            }
        };

        struct using_decl {};

        struct fn_decl {
            uint32_t fn_name;
            fn_param params;
            type_expr_id return_type;
            expr_id body;
        };

        struct impl_decl {};

        
        struct const_generic_param {
            uint32_t string_id;
            expr_id type;
        };

        struct type_generic_param { uint32_t string_id; };
        using generic_param = std::variant<type_generic_param, const_generic_param>;

        struct generic{
            node_span<generic_param> param;
        };
    }
}