#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>
#include <utility>
#include <format>
#include <bit>
#include <stdfloat>

namespace frontend {
    enum class token_type: uint32_t {
        // declaration keywords
        word_fn, word_kind, word_union, word_data,
        word_let, word_const, word_impl, word_using,

        // ownership
        word_free, word_mut,
        word_own, word_strong, word_weak, word_raw, word_uninit,

        // control keywords
        word_if, word_else, 
        word_for, word_while, word_loop,
        word_match, word_otherwise,
        word_return, word_continue, word_break,
        word_true, word_false, word_nil,
        word_unsafe, word_region,

        // arithmetic keywords
        word_mod, word_and, word_or, word_not, word_xor,

        // operators
        op_add, op_minus, op_star, op_slash,
        op_equal, op_not_equal, op_greater, op_less, op_greater_eq, op_less_eq,
        op_ampersand, op_bar, op_exclamation, op_hat, op_tilde,
        op_assign, op_arrow, op_fat_arrow,

        op_bitwise_left_shift, op_bitwise_right_shift,

        // puntuations
        semicolon, dot, colon, double_colon, comma, apostrophy,

        // brackets and parentheses
        left_paren, right_paren,
        left_bracket, right_bracket,
        left_brace, right_brace,

        // literals
        string_literal, integer_literal, floating_literal, byte_literal,

        // type names
        i8, i16, i32, i64,
        u8, u16, u32, u64,
        f32, f64, string,

        // identifiers
        identifier,

        // newline
        newline,

        // placeholders
        eof, unknown,

        // aliases
        op_bitwise_and = op_ampersand,
        op_bitwise_or = op_bar,
        op_bitwise_not = op_tilde,
        op_bitwise_xor = op_hat,
    };
    
    struct literal_value {
        uint64_t val;
    public:
        literal_value() = default;
        literal_value(uint64_t v): val(v) {}
        literal_value(int64_t v): literal_value(std::bit_cast<uint64_t>(v)) {}
        literal_value(double v): literal_value(std::bit_cast<uint64_t>(v)){}
        literal_value(float v)
            : literal_value(static_cast<uint64_t>(std::bit_cast<uint32_t>(v))){}
        uint64_t as_u64() const { return val; }
        int64_t as_i64() const { return std::bit_cast<int64_t>(val); }
        std::float64_t as_f64() const { return std::bit_cast<std::float64_t>(val); }
        std::float32_t as_f32() const { 
            return std::bit_cast<std::float32_t>(static_cast<uint32_t>(val));
        }
    };
    
    enum class integer_type: uint32_t {
        invalid = 0, i8, i16, i32, i64,
        u8, u16, u32, u64, unspecified
    };

    enum class floating_type: uint32_t {
        invalid = 0, f32, f64, unspecified
    };

    enum class string_ref_type: uint32_t {
        invalid = 0, pool_ref, unspecified
    };

    struct source_token {
        uint32_t offset;        // 4 bytes
        uint32_t length;        // 4 bytes
        token_type type;        // 4 bytes
        uint32_t subtype = 0;   // 4 bytes
        literal_value val = {};      // 8 bytes

        static constexpr source_token make(uint32_t offset, uint32_t length, token_type t) {
            return source_token { offset, length, t, 0, {}};
        }
        static constexpr source_token string_literal(uint32_t offset, uint32_t length, size_t string_id) {
            return source_token { offset, length, token_type::string_literal, static_cast<uint32_t>(string_ref_type::pool_ref), string_id };
        }
        static constexpr source_token integer_literal(uint32_t offset, uint32_t length, integer_type t, literal_value val) {
            return source_token { offset, length, token_type::integer_literal, static_cast<uint32_t>(t), val};
        }
        static constexpr source_token floating_literal(uint32_t offset, uint32_t length, floating_type t, literal_value val) {
            return source_token { offset, length, token_type::floating_literal, static_cast<uint32_t>(t), val};
        }
        static constexpr source_token identifier(uint32_t offset, uint32_t length, size_t string_id) {
            return source_token { offset, length, token_type::identifier, static_cast<uint32_t>(string_ref_type::pool_ref), string_id };
        }

        bool is_eof() const { return type == token_type::eof; }
        bool is_invalid() const { return type == token_type::unknown; }
        bool is_string_literal() const { return type == token_type::string_literal; }
        bool is_integer_literal() const { return type == token_type::integer_literal; }
        bool is_floating_literal() const { return type == token_type::floating_literal; }
        bool is_byte_literal() const { return type == token_type::byte_literal; }
        bool is_id() const { return type == token_type::identifier; }
        bool is_literal() const {
            return type >= token_type::string_literal && type <= token_type::byte_literal;
        }
        bool is_builtin_type() const {
            return type >= token_type::i8 && type <= token_type::string;
        }
        bool is_control_keyword() const {
            return type >= token_type::word_if && type <= token_type::word_break;
        }
        bool is_declaration_keyword() const {
            return type >= token_type::word_fn && type <= token_type::word_const;
        }
    };

    constexpr std::pair<std::string_view, token_type> keyword_pair_list[] = {
            // declaration
            {"fn", token_type::word_fn },
            {"kind", token_type::word_kind },
            {"union", token_type::word_union },
            {"data", token_type::word_data },
            {"free", token_type::word_free },
            {"let", token_type::word_let },
            {"const", token_type::word_const },
            {"impl", token_type::word_impl },
            {"using", token_type::word_using },
            // ownership
            {"mut", token_type::word_mut},
            {"own", token_type::word_own},
            {"strong", token_type::word_strong},
            {"weak", token_type::word_weak},
            {"raw", token_type::word_raw},
            {"uninit", token_type::word_uninit},
            // control
            {"if", token_type::word_if },
            {"else", token_type::word_else },
            {"for", token_type::word_for },
            {"while", token_type::word_while },
            {"loop", token_type::word_loop },
            {"match", token_type::word_match },
            {"otherwise", token_type::word_otherwise },
            {"return", token_type::word_return },
            {"continue", token_type::word_continue },
            {"break", token_type::word_break },
            {"unsafe", token_type::word_unsafe },
            {"region", token_type::word_region },
            // arithematics
            {"mod", token_type::word_mod},
            {"and", token_type::word_and},
            {"or", token_type::word_or},
            {"not", token_type::word_not},
            {"xor", token_type::word_xor},
            // literals
            {"true", token_type::word_true},
            {"false", token_type::word_false},
            {"nil", token_type::word_nil},
            // type names
            {"i8", token_type::i8},
            {"i16", token_type::i16},
            {"i32", token_type::i32},
            {"i64", token_type::i64},
            {"u8", token_type::u8},
            {"u16", token_type::u16},
            {"u32", token_type::u32},
            {"u64", token_type::u64},
            {"f32", token_type::f32},
            {"f64", token_type::f64},
            {"string", token_type::string},
    };

    constexpr size_t keyword_count = sizeof(keyword_pair_list) / sizeof(keyword_pair_list[0]);

    constexpr std::string_view get_string(token_type t) {
        switch(t) {
            using enum token_type;
            // declaration
                case word_fn: return "word_fn";
                case word_union: return "word_union";
                case word_kind: return "word_kind";
                case word_data: return "word_data";
                case word_free: return "word_free";
                case word_let: return "word_let";
                case word_const: return "word_const";
                case word_impl: return "word_impl";
                case word_using: return "word_using";
                // ownership
                case word_mut: return "word_mut";
                case word_own: return "word_own";
                case word_strong: return "word_strong";
                case word_weak: return "word_weak";
                case word_raw: return "word_raw";
                case word_uninit: return "word_uninit";
                // control
                case word_if: return "word_if";
                case word_else: return "word_else"; 
                case word_for: return "word_for";
                case word_while: return "word_while";
                case word_loop: return "word_loop";
                case word_match: return "word_match";
                case word_otherwise: return "word_otherwise";
                case word_return: return "word_return";
                case word_continue: return "word_continue";
                case word_break: return "word_break";
                case word_unsafe: return "word_unsafe";
                case word_region: return "word_region";
                case word_true: return "word_true";
                case word_false: return "word_false";
                case word_nil: return "word_nil";
                // arithmetic
                case word_mod: return "word_mod";
                case word_and: return "word_and";
                case word_or: return "word_or";
                case word_not: return "word_not";
                case word_xor: return "word_xor";
                // operators
                case op_add: return "op_add";
                case op_minus: return "op_minus";
                case op_star: return "op_star";
                case op_slash: return "op_slash";
                case op_equal: return "op_equal";
                case op_not_equal: return "op_not_equal";
                case op_greater: return "op_greater";
                case op_less: return "op_less";
                case op_greater_eq: return "op_greater_eq";
                case op_less_eq: return "op_less_eq";
                case op_ampersand: return "op_ampersand (op_bitwise_and)";
                case op_bar: return "op_bar (op_bitwise_or)";
                case op_exclamation: return "op_exclamation";
                case op_hat: return "op_hat (op_bitwise_xor)";
                case op_tilde: return "op_tilde (op_bitwise_not)";
                case op_assign: return "op_assign";
                case op_arrow: return "op_arrow";
                case op_fat_arrow: return "op_fat_arrow";
                case op_bitwise_left_shift: return "op_bitwise_left_shift";
                case op_bitwise_right_shift: return "op_bitwise_right_shift";
                // punctuations
                case semicolon: return "semicolon";
                case dot: return "dot";
                case colon: return "colon";
                case double_colon: return "double_colon";
                case comma: return "comma";
                case apostrophy: return "apostrophy";
                // parentheses
                case left_paren: return "left_paren";
                case right_paren: return "right_paren";
                case left_bracket: return "left_bracket";
                case right_bracket: return "right_bracket";
                case left_brace: return "left_brace";
                case right_brace: return "right_brace";
                // literals
                case string_literal: return "string_literal";
                case integer_literal: return "integer_literal";
                case floating_literal: return "floating_literal";
                case byte_literal: return "byte_literal";
                // type names
                case i8: return "i8";
                case i16: return "i16";
                case i32: return "i32";
                case i64: return "i64";
                case u8: return "u8";
                case u16: return "u16";
                case u32: return "u32";
                case u64: return "u64";
                case f32: return "f32";
                case f64: return "f64";
                case string: return "string";
                // identifier
                case identifier: return "identifier";
                // eof
                case eof: return "eof";
                case newline: return "newline";
                default:
                    return "invalid token type";
        }
    }

}

template <>
struct std::formatter<frontend::token_type> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }
    auto format(frontend::token_type t, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "{}", get_string(t).data());
    }
};


template<>
struct std::formatter<frontend::integer_type> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }
    auto format(frontend::integer_type type, std::format_context& ctx) const {
        static const std::string_view names[] = {
            "invalid",
            "i8", "i16", "i32", "i64",
            "u8", "u16", "u32", "u64",
            "unspacified",
        };
        auto index = static_cast<uint32_t>(type);
        if(index>= (sizeof(names) / sizeof(std::string_view)))
            index = 0;
        return std::format_to(ctx.out(), "{}", names[index]);
    }
};

template<>
struct std::formatter<frontend::floating_type> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }
    auto format(frontend::floating_type type, std::format_context& ctx) const {
        static const std::string_view names[] = {
            "invalid",
            "f32", "f64",
            "unspacified"
        };
        auto index = static_cast<uint32_t>(type);
        if(index>= (sizeof(names) / sizeof(std::string_view)))
            index = 0;
        return std::format_to(ctx.out(), "{}", names[index]);
    }
};

template<>
struct std::formatter<frontend::source_token> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }
    auto format(const frontend::source_token& token, std::format_context& ctx) const {
        std::format_to(ctx.out(), "(type: {}, type id: {}, offset: {}, length: {}", token.type, static_cast<uint32_t>(token.type), token.offset, token.length);
        switch(token.type) {
            case frontend::token_type::integer_literal:
                std::format_to(ctx.out(), ", subtype: {}", static_cast<frontend::integer_type>(token.subtype));
                std::format_to(ctx.out(), ", value: {}", token.val.as_u64());
                break;
            case frontend::token_type::floating_literal:
                std::format_to(ctx.out(), ", subtype: {}", static_cast<frontend::floating_type>(token.subtype));
                std::format_to(ctx.out(), ", value: {}", token.val.as_f64());
                break;
            case frontend::token_type::string_literal:
            case frontend::token_type::identifier:
                std::format_to(ctx.out(), ", subtype: {}", token.subtype);
                std::format_to(ctx.out(), ", id: {}", token.val.as_u64());
                break;
            default: {}
        }
        return std::format_to(ctx.out(), ")");
    }
};