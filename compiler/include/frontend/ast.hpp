#pragma once
#include "token.hpp"
#include <cstdint>
#include <variant>
#include <vector>

namespace frontend {
    namespace ast {
        enum class symbol_type {
            var_name, fn_name, type_name
        };
        struct symbol {
            symbol_type type;
            uint32_t string_id;
        };
        
        using symbol_id = uint32_t;
        class symbol_table {
            std::vector<symbol> _table;
        public:
            symbol_table() = default;
            symbol_table(symbol_table&&) = default;
            ~symbol_table() = default;
        };
    }

    namespace ast {
        enum class primitive_type : uint8_t {
            i8, i16, i32, i64,
            u8, u16, u32, u64,
            f32, f64
        };

        constexpr uint64_t auto_type = (0xff << 56);
        constexpr uint64_t type_symbol_prefix = (0x80ull << 56);
        constexpr uint64_t primitive_type_prefix = (0x40ull << 56);

        struct type_id {
            uint64_t type;
            static constexpr type_id non_primitive_type(uint64_t id) {
                assert((id | 0x00ffffffffffffff) == 0);
                return { id };
            }
            static constexpr type_id non_primitive_type(primitive_type t) {
                return type_id { primitive_type_prefix | static_cast<uint64_t>(t) };
            }
            static constexpr type_id type_symbol(symbol_id id) {
                return type_id { type_symbol_prefix | static_cast<uint64_t>(id) };
            }
        };
    
        struct reference_type {
            bool mutability: 1;
            bool uinit: 1;
            type_id ref;
        };

        struct callable_type;
        struct pointer;

        using non_primitive_type = std::variant<reference_type, callable_type>;
    }
}

namespace frontend {
    namespace ast {
        enum class binary_operator { 
            add, sub, mult, div, mod, 
            bitwise_and, bitwise_or, bitwise_xor,
            bitwise_left_shift, bitwise_righ_shift,
            bool_and, bool_or, bool_xor,
        };
        enum class unary_operator {
            minus, bitwise_not
        }
        namespace expr {
            using id = uint32_t;
            struct binary {
                id lhs;
                id lrs;
                binary_operator op;
            };
            struct unary {
                unary_operator op;
                id operand;
            };
            struct group {
                id body;
            };
            struct variable {
                id body;
            };
            struct call {
                id callee;
                uint32_t arg_count;
                uint32_t arg_offset;                
            };
            struct subscript {
                id accessee;
                id arg;
            };
            struct literal { source_token id; };
        }
        using expression 
            = std::variant<
                expr::binary, 
                expr::unary,
                expr::group,
                expr::primary,
                expr::variable,
                expr::call,
                expr::subscript,
                expr::literal
            >;
    }
}

namespace frontend {
    namespace ast {
        namespace stmt {
            using id = uint32_t;
            struct let_decl {
                symbol_id name;
                symbol_id type;
                id initializer;
            };
            struct var_decl {
                symbol_id name;
                symbol_id type;
                id initializer;
            };
        };
        using statement = std::variant<stmt::let_decl, stmt::var_decl>;
    }
}