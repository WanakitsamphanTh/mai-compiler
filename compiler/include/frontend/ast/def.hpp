#pragma once
#include <cstdint>
#include <limits>
#include <cassert>
#include <string_view>
#include "frontend/def.hpp"

namespace frontend {
    namespace ast {
        using symbol_id = uint32_t;
        using type_id = uint64_t;

        enum class specifier : bool { none = false, pub };

        enum class expr_type : uint8_t {
            // formulaic expression
            binary, unary, 
            call, index, access,
            name, literal,
            instantiation,
            // control expression
            _if, _while, _for, _loop, block, 

            error,
            invalid = 0x7f
        };
         
        enum class stmt_type : uint8_t {
            _return, _break, _continue, block, region, assignment,
            decl, expr,
            error,
            invalid = 0x7f,
        };

        enum class decl_type : uint8_t {
            _let, fn,
            _const, _using, 
            data, impl,
            error,
            invalid = 0x7f,
        };

        struct expr_id {
            expr_type type;
            uint32_t index;  
            bool operator==(expr_id const&) const = default;
            bool operator!=(expr_id const&) const = default;
            constexpr static expr_id from_diagnostics(uint32_t diag_id) {
                return { expr_type::error, diag_id };
            }
        };

        struct decl_id {
            decl_type type;
            uint32_t index; 
            bool operator==(decl_id const&) const = default; 
            bool operator!=(decl_id const&) const = default;
            constexpr static decl_id from_diagnostics(uint32_t diag_id) {
                return { decl_type::error, diag_id };
            }
        };

        struct block_id {
            bool error;
            uint32_t index;
            constexpr static block_id from_diagnostics(uint32_t diag_id) {
                 return { true, diag_id };
            }
        };

        struct stmt_id {
            stmt_type type;
            uint8_t subtype;
            uint32_t index;
            constexpr static stmt_id from_diagnostics(uint32_t diag_id) {
                return { stmt_type::error, 0, diag_id };
            }
            constexpr static stmt_id from_expr_id(expr_id id) {
                return { stmt_type::expr, static_cast<uint8_t>(id.type), id.index};
            }
            constexpr static stmt_id from_decl_id(decl_id id) {
                return { stmt_type::decl, static_cast<uint8_t>(id.type), id.index};
            }
            constexpr expr_id into_expr_id() {
                assert(type == stmt_type::expr);
                return { static_cast<expr_type>(subtype), index };
            }
            constexpr decl_id into_decl_id() {
                assert(type == stmt_type::decl);
                return { static_cast<decl_type>(subtype), index };
            }
            bool operator==(stmt_id const&) const = default;
            bool operator!=(stmt_id const&) const = default;
        };

        enum class name_type {
            symbol, generic, access, error
        };

        struct name_id {
            name_type type;
            uint32_t index;
        public:
            static constexpr name_id from_diagnostics(uint32_t index) {
                return { name_type::error, index };
            }
            constexpr bool is_error() const { return type == name_type::error; }
        };


        constexpr symbol_id reserved_symbol_id() { return std::numeric_limits<uint32_t>::max(); }
        constexpr expr_id reserved_expr_id() { return {expr_type::invalid, 0}; }
        constexpr decl_id reserved_declid() { return {decl_type::invalid, 0}; }
        constexpr stmt_id reserved_stmt_id() { return {stmt_type::invalid, static_cast<uint8_t>(expr_type::invalid), 0}; }

        template<class T>
        struct node_span {
            uint32_t off;
            uint32_t count;
            static constexpr node_span from_diagnostics(uint32_t id) {
                return { std::numeric_limits<uint32_t>::max(), id };
            }
            constexpr bool is_error() const {
                return off == std::numeric_limits<uint32_t>::max();
            }
        };

        constexpr std::string_view get_string(expr_type t) {
            switch(t) {
                using enum expr_type;
                case binary: return "binary";
                case unary: return "unary";
                case call: return "call";
                case index: return "index";
                case access: return "access";
                case name: return "name";
                case instantiation: return "instantiation";
                // control expression
                case _if: return "if";
                case _while: return "while";
                case _for: return "for";
                case _loop: return "loop";
                case block: return "block";
                case literal: return "literal";
                default: return "invalid"; 
            }
        }

        constexpr std::string_view get_string(decl_type t) {
            switch(t) {
                using enum decl_type;
                case _let: return "let";
                case fn: return "fn";
                case _const: return "const";
                case _using: return "using";
                case data: return "data";
                case impl: return "impl";
                default: return "invalid";
            }
        }

        constexpr std::string_view get_string(stmt_type t) {
            switch(t) {
                using enum stmt_type;
                case _return: return "return";
                case _break: return "break";
                case _continue: return "continue";
                case block: return "block";
                case region: return "region";
                case assignment: return "assignment";
                case expr: return "expr";
                case decl: return "decl";
                default: return "invalid";
            }
        }
    }

}