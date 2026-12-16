#pragma once
#include <cstdint>
#include <cassert>
#include <functional>
#include <utility>
#include <vector>
#include <variant>
#include <type_traits>
#include <concepts>
#include <span>
#include <format>
#include "def.hpp"
#include "frontend/ast/def.hpp"
#include "frontend/ast/symbol.hpp"
#include "name.hpp"

namespace frontend {
    namespace ast {

        enum class type_kind: uint8_t {
            i8, i16, i32, i64,
            u8, u16, u32, u64,
            f32, f64,

            unit,
            never,

            name,
            slice,
            reference,
            smart_reference,

            bad_type,
            reserved
        };

        struct name_type_expr {
            name_id name;
        };

        struct type_expr_id {
            type_kind kind;
            uint32_t index;
            constexpr bool is_primitive() const {
                return !is_non_primitive() && kind != type_kind::bad_type && kind != type_kind::reserved;
            }
            constexpr bool is_non_primitive() const {
                return  kind == type_kind::slice || kind == type_kind::reference || kind == type_kind::name;
            }
            constexpr bool is_bad_type() const {
                return kind == type_kind::bad_type;
            }
            constexpr bool is_reserved() const {
                return kind == type_kind::reserved;
            }
        };

        constexpr type_expr_id reserved_type_expr_id() {
            return { type_kind::reserved, 0 };
        }

        struct slice_type_expr {
            expr_id len;
            type_expr_id target;
        };
        
        enum class ref_qualifier {
            mut, immut, uninit, raw
        };

        enum class ref_kind {
            own, strong, weak
        };
        

        struct reference_type_expr {
            ref_qualifier qualifier;
            type_expr_id target;
        };

        struct symbol_reg_ref{
            name_id name;
        };
        struct heap_ref{};
        struct infer_reg_ref{};
        struct error_reg_ref {
            uint32_t diag_id;
        };

        using ref_region 
            = std::variant<
                heap_ref,           // heap (default)
                infer_reg_ref,     // infered
                symbol_reg_ref,     // region
                error_reg_ref       
            >;

        struct smart_reference_type_expr {
            ref_qualifier qualifier;
            ref_kind kind;
            ref_region reg;
            type_expr_id target;
        };

        constexpr std::string_view get_string(type_kind kind) {
            switch(kind) {
                using enum type_kind;
                case i8:
                    return "i8";
                case i16: 
                    return "i16";
                case i32: 
                    return "i32";
                case i64:
                    return "i64";
                case u8: 
                    return "u8";
                case u16: 
                    return "u16";
                case u32: 
                    return "u32";
                case u64:
                    return "u64";
                case f32: 
                    return "f32";
                case f64:
                    return "f64";

                case slice:
                    return "slice";
                case reference:
                    return "reference";

                case unit:
                    return "() [unit]";
                case never:
                    return "! [never]";
                case bad_type:
                    return "bad type";
                default:
                    return "invalid type kind";
            }
        }
    } 
}

namespace std {
    template<>
    struct formatter<frontend::ast::type_kind> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(frontend::ast::type_kind type, std::format_context& ctx) const {
            return std::format_to(ctx.out(), "{}", frontend::ast::get_string(type));
        }
    };
    template<>
    struct formatter<frontend::ast::type_expr_id> {
        constexpr auto parse(std::format_parse_context& ctx) {
            return ctx.begin();
        }
        auto format(frontend::ast::type_expr_id type, std::format_context& ctx) const {
            std::format_to(ctx.out(), "(type expr kind: {}", frontend::ast::get_string(type.kind));
            if(!type.is_primitive()) 
                std::format_to(ctx.out(), " index: {}", type.index);
            return std::format_to(ctx.out(), ")");
        }
    };
}