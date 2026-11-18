#pragma once
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>
#include <variant>
#include <visit>
#include <type_traits>
#include <concept>
#include <span>
#include "ast/def.hpp"
#include "symbol.hpp"

namespace frontend {
    namespace ast {
        using type_id = uint64_t;

        enum class primitive_type: uint8_t {
            i8, i16, i32, i64,
            u8, u16, u32, u64,
            f32, f64,
        };

        using type_span_id = uint32_t;

        struct type_symbol {
            symbol_id id;
            constexpr bool operator==(const type_symbol&) const = default;
        };

        using ref_type_kind_underlying = uint8_t;
        enum class ref_type_kind: ref_type_kind_underlying { mut, immut, uninit };
        struct ref_type {
            ref_type_kind kind;
            type_id target;
            constexpr bool operator==(const ref_type&) const = default;
        };

        struct array_type {
            struct {
                expr_id expr;
                translation_unit_id src;
            } len;
            type_id target; 
            constexpr bool operator==(const array_type&) const = default;
        };

        struct tuple_type {
            type_span_id id;
            constexpr bool operator==(const tuple_type&) const = default;
        };

        struct callable_type {
            type_id return_type;
            type_span_id args_span;       // args
            constexpr bool operator==(const callable_type&) const = default;
        };

        using type_expr 
            = std::variant<
                array_type, 
                ref_type, 
                type_symbol, 
                tuple_type, 
                callable_type
            >;

        constexpr type_id reserved_type_id = 0xffffffffffffffff;
        constexpr type_id primitive_type_prefix = (type_id{0b1000} << (sizeof(type_id) * 8 - 4));
        constexpr type_id type_expr_prefix = (type_id{0b0000} << (sizeof(type_id) * 8 - 4));

        static constexpr type_id primitive_type_id(primitive_type t) {
            return primitive_type_prefix | static_cast<type_id>(t);
        }
        static constexpr type_id type_expression_id(type_id pool_index) {
            return pool_index;
        }

        struct type_entry {
            type_expr type;
            uint64_t hash;
        };

        struct type_span_entry {
            uint64_t hash;
            uint32_t start;
            uint32_t length;
        };

        constexpr uint64_t invalid_type_span_id = 0xffffffffffffffff;
        class type_pool {
            std::vector<type_entry> _pool;
            std::vector<type_id> _table;

            std::vector<type_id> _type_arena;
            std::vector<type_span_entry> _type_span_entry_pool;    // contiguous array of type id for structs, functions, etc.
            std::vector<type_span_id> _type_span_table;

            [[no_unique_address]] std::hash<type_expr> _hasher;
            [[no_unique_address]] std::hash<std::span<type_id>> _type_span_hasher;
        public:
            type_pool() = default;
            type_pool(type_pool&&) = default;
            type_pool(const type_pool&) = delete;
            ~type_pool() = default;

            auto add_type(type_expr arg) { return add_type(arg, _hasher(arg)); }
            auto lookup(type_expr arg) { return lookup(arg, _hasher(arg)); }

            type_id add_type(type_expr arg, uint64_t hash);
            type_id lookup(type_expr arg, uint64_t hash) const;

            const auto& entry(type_id id) const {
                assert((id & primitive_type_prefix) == 0);
                assert(id != reserved_type_id);
                return _pool[id & ~type_expr_prefix];
            }


            type_span_id add_type_span(std::span<type_id> src) {
                return add_type_span(src, _type_span_hasher(src));
            }
            type_span_id lookup_type_span(std::span<type_id> src) const {
                return lookup_type_span(src, _type_span_hasher(src));
            }
            
            type_span_id add_type_span(std::span<type_id>, uint64_t hash);
            type_span_id lookup_type_span(std::span<type_id>, uint64_t hash) const;

            type_span type_span_entry(type_span_id id) const {
                return _type_span_entry_pool[id];
            } 
            std::span<type_id> type_span(type_span span) const {
                return std::span(_type_arena).subview(span.offset, span.len);
            }

        private:
            void grow_pool();
            void grow_type_span_pool();
        };
    }
}


namespace std {
    template<>
    class hash<frontend::ast::type_symbol> {
    public:
        constexpr std::size_t operator()(const frontend::ast::type_symbol& target) {
            return hash<frontend::ast::symbol_id>{}(target.id);
        }
    }
    template<>
    class hash<frontend::ast::array_type> {
    public:
        constexpr std::size_t operator()(const frontend::ast::array_type& target) const noexcept {
            auto h1 = std::hash<frontend::translation_unit_id>{}(target.len.src);
            auto h1 = std::hash<frontend::ast::expr_id>{}(target.len.expr);
            auto h2 = std::hash<frontend::ast::symbol_id>{}(target.target);
            return combine_hash(h1, h2);
        }
    }
    template<>
    class hash<frontend::ast::ref_type> {
    public:
        constexpr std::size_t operator()(const frontend::ast::ref_type& target) const noexcept {
            auto h1 = std::hash<frontend::ast::type_id>{}(target.target);
            auto h2 = std::hash<uint8_t>{}(static_cast<frontend::ast::ref_type_kind_underlying>(target.kind));
            return combine_hash(h1, h2);
        }
    }

    template<>
    class hash<frontend::ast::tuple_type> {
    public:
        constexpr std::size_t operator()(const frontend::ast::tuple_type& target) const noexcept {
            auto h1 = std::hash<frontend::ast::type_span_id>{}(target.id);
            return combine_hash(h1, h2);
        }
    }

    template<>
    class hash<frontend::ast::callable_type> {
    public:
        constexpr std::size_t operator()(const frontend::ast::callable_type& target) const noexcept {
            auto h1 = std::hash<frontend::ast::type_id>{}(target.return_type);
            auto h2 = std::hash<frontend::ast::type_span_id>{}(target.args_span);
            return combine_hash(h1, h2);
        }
    }
    
    template<>
    class hash<std::span<frontend::ast::type_id>> {
    public:
        constexpr std::size_t operator()(const std::span<frontend::ast::type_id>& span) {
            assert(span.size() > 0);
            auto hasher = std::hash<frontend::ast::type_id>{};
            auto h1 = hasher(span[0]);
            for(int i = 1; i < span.size(); i++)
                h1 = combine_hash(h1, hasher(span[i]));
            return h1;
        }
    }
}