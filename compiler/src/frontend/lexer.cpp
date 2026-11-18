#include "frontend/lexer.hpp"
#include <cctype>
#include <cstdint>
#include <expected>
#include <functional>
#include <limits>
#include <utility>
#include <print>

#include "comptime.hpp"

namespace frontend {

    struct comptime_string_hasher {
        constexpr uint64_t operator()(std::string_view view) const { 
            uint32_t h = 0;
            for (unsigned char c : view) {
                h += c;
                h += h << 10;
                h ^= h >> 6;
            }
            h += h << 3;
            h ^= h >> 11;
            h += h << 15;
            return h;

        }
    };

    constexpr auto keyword_token_table 
        = comptime::dict<std::string_view, token_type, comptime_string_hasher, keyword_count>
            (
                keyword_pair_list,
                { std::string_view{} , token_type::unknown },
                comptime_string_hasher{}
            );

    void _debug_print_keyword_table() {
        std::println("keyword table: ");
        int i = 0;
        for(const auto& pair: keyword_token_table.table()) {
            std::println("{} {} : \"{}\" {} ({})", i, keyword_token_table.hasher()(pair.first) % (decltype(keyword_token_table)::size), pair.first, static_cast<uint32_t>(pair.second), pair.second);
            i++;
        }
    } 

    template<char... C>
    constexpr bool is_one_of(char c) {
        return ((c == C) || ...);
    }

    constexpr auto starts_with_fn(const char* str) { 
        return [str = std::string_view(str)](std::string_view view) -> size_t { return view.starts_with(str.data()) ? str.size() : 0; };
    };

    consteval uint64_t _tenof(uint64_t x) {
        if(x == 0) return 1;
        else return 10 * _tenof(x - 1);
    }
    constexpr uint64_t tenof(uint64_t x) {
        static constexpr uint64_t arr[20] 
            = {_tenof(0), _tenof(1), _tenof(2), _tenof(3), _tenof(4),
            _tenof(5), _tenof(6), _tenof(7), _tenof(8), _tenof(9),
            _tenof(10), _tenof(11), _tenof(12), _tenof(13), _tenof(14),
            _tenof(15), _tenof(16), _tenof(17), _tenof(18), _tenof(19)};
        if(x > 19)
            return 10 * tenof(x - 1);
        else 
            return arr[x];
    }

    recovery lexer::recover(const lexer_error& err) {
        switch(err.type) {
            using enum lexer_error_type;
            case wrong_numeric_format:
            case unknown_character: 
                advance(); 
                break;
            default:
                return recovery::unrecoverable;
        }
        return recovery::recovered;
    }
    lexer_result<source_token> lexer::next() {
        while(true) {
            consume_while(is_one_of<' ', '\n', '\r', '\t'>);

            if(match_string(starts_with_fn("//"))) {
                consume_until(is_one_of<'\n'>);
                continue;    
            }

            if(match_string(starts_with_fn("/*"))) {
                size_t offset = cursor;
                if(!consume_until_string_matches(starts_with_fn("*/")))
                    return std::unexpected{lexer_error::unterminated_comment(offset)};
                advance();
                advance();
                continue;
            }

            break;
        }

        size_t off = cursor;
        char c = peek();
        if(!c) return source_token{cursor, 0, token_type::eof};
        switch(c) {
            // arithemtics
            case '+': advance(); return source_token { off, 1, token_type::op_add };
            case '-': {
                if(advance_if_string_matches(starts_with_fn("->")))
                    return source_token { off, 2, token_type::op_arrow };
                else {
                    advance(); 
                    return source_token { off, 1, token_type::op_minus };
                }
            }
            case '*': advance(); return source_token { off, 1, token_type::op_star };
            case '/': advance(); return source_token { off, 1, token_type::op_slash };
            case '=': {
                if(advance_if_string_matches(starts_with_fn("=>")))
                    return source_token { off, 2, token_type::op_fat_arrow };
                else if(advance_if_string_matches(starts_with_fn("==")))
                    return source_token { off, 2, token_type::op_equal };
                else {
                    advance(); 
                    return source_token { off, 1, token_type::op_assign };
                }
            }
            case '>': { // >, >>, >=
                if(advance_if_string_matches(starts_with_fn(">>")))
                    return source_token { off, 2, token_type::op_bitwise_right_shift };
                else if(advance_if_string_matches(starts_with_fn(">=")))
                    return source_token { off, 2, token_type::op_greater_eq };
                else {
                    advance(); 
                    return source_token { off, 1, token_type::op_greater };
                }
            }
            case '<': { // <, <<, <=
                if(advance_if_string_matches(starts_with_fn("<=")))
                    return source_token { off, 2, token_type::op_bitwise_left_shift };
                else if(advance_if_string_matches(starts_with_fn("<")))
                    return source_token { off, 2, token_type::op_less_eq };
                else {
                    advance(); 
                    return source_token { off, 1, token_type::op_less };
                }
            }
            case '&': advance(); return source_token { off, 1, token_type::op_ampersand };
            case '|': advance(); return source_token { off, 1, token_type::op_bar };
            case '!': {
                if(advance_if_string_matches(starts_with_fn("!=")))
                    return source_token { off, 2, token_type::op_not_equal };
                else {
                    advance(); 
                    return source_token { off, 1, token_type::op_exclamation };
                }
            }
            case '^': advance(); return source_token { off, 1, token_type::op_hat };
            case '~': advance(); return source_token { off, 1, token_type::op_tilde };
            case ';': advance(); return source_token { off, 1, token_type::semicolon };
            case '.': advance(); return source_token { off, 1, token_type::dot };
            case ':': {
                if(advance_if_string_matches(starts_with_fn("::")))
                    return source_token { off, 2, token_type::double_colon };
                else {
                    advance(); 
                    return source_token { off, 1, token_type::colon };
                }
            }
            case ',': advance(); return source_token { off, 1, token_type::comma };
            case '(': advance(); return source_token { off, 1, token_type::left_paren };
            case ')': advance(); return source_token { off, 1, token_type::right_paren };
            case '{': advance(); return source_token { off, 1, token_type::left_brace };
            case '}': advance(); return source_token { off, 1, token_type::right_brace };
            case '[': advance(); return source_token { off, 1, token_type::left_bracket };
            case ']': advance(); return source_token { off, 1, token_type::right_bracket };
            case '\'': return scan_byte_literal();
            case '\"': return scan_string_literal();
            default: {
                if(std::isdigit(c))
                    return scan_numeric();
                else if(std::isalpha(c) || c == '_') 
                    return scan_keyword();
                else return std::unexpected(lexer_error::unknown_character(off));
            }
        }
    }

    lexer_result<source_token> lexer::scan_keyword() {
        size_t off = cursor;
        /*
        for(const auto& pair: keyword_pair_list) {
            auto [word, type] = pair;
            if(advance_if_string_matches(starts_with_fn(word.data()))) {
                return source_token { off, word.size(), type };
            }
        }*/
        consume_while([](char c) { return std::isalnum(c) || c == '_'; });
        size_t len = cursor - off;
        std::string_view view = src.src.substr(off, len);
        
        auto type = keyword_token_table.lookup(view);
        if(type) return source_token { off, len, *type};
        
        auto ref = pool.add_entry(view);
        return source_token::identifier(off, len, ref);
    }

    lexer_result<source_token> lexer::scan_numeric() {
        return std::unexpected(lexer_error::unimplemented());
    }
    
    /*lexer_result<source_token> scan_numeric() {
        // decimal integer [[1-9][digit+]* | "0"] int_type_suffix*
        // binary: "0b" [0-1]+ int_type_suffix*
        // octal: "0o" [0-7]+ int_type_suffix*
        // binary: "0x" [0-9a-f]+ int_type_suffix*
        // floating: [[1-9][digit+]* | "0"]["." digit+] float_type_suffix*
        // scientific notation: [[1-9][digit+]* | "0"]["." digit+] "e" ["-"]?  [1-9][digit+]* float_type_suffix

        // if starts with 0b -> parse binary -> parse integer suffix
        // elif starts with 0o -> parse octal -> parse integer suffix
        // elif starts with 0x -> parse hexadecimal -> parse integer suffix
        // else: (needs integer part, fraction part, exponential part)
        //      parse integer
        //      if contains ".":
        //          parse digits
        //          if contains "e":
        //              parse minus -> parse digits
        //          parse floating point
        //      else -> parse integer suffix or floating suffix

        size_t off = cursor;
        size_t end = off;
        token_type type = token_type::unknown;

        auto parse_non_decimal_integer = 
            [&](auto&& f) -> lexer_result<source_token>
            {
                auto start = cursor;
                literal_value lit{};
                consume_while(std::bind(f, lit));
                end = cursor;
                if(end == start) return std::unexpected(
                            lexer_error::wrong_numeric_format(
                                off,
                                cursor,
                                wrong_numeric_format_reason::no_digits_after_base_prefix 
                            )
                        );
                type = token_type::integer_literal;
                integer_type suffix = integer_type::invalid;
                if( advance_if_string_matches(starts_with_fn("i8")))
                    suffix = integer_type::i8;
                else if(advance_if_string_matches(starts_with_fn("i16")))
                    suffix = integer_type::i16;
                else if(advance_if_string_matches(starts_with_fn("i32")))
                    suffix = integer_type::i32;
                else if(advance_if_string_matches(starts_with_fn("i64")))
                    suffix = integer_type::i64;
                else if(advance_if_string_matches(starts_with_fn("u8")))
                    suffix = integer_type::u8;
                else if(advance_if_string_matches(starts_with_fn("u16")))
                    suffix = integer_type::u16;
                else if(advance_if_string_matches(starts_with_fn("u32")))
                    suffix = integer_type::u32;
                else if(advance_if_string_matches(starts_with_fn("u64")))
                    suffix = integer_type::u64;
                else if(advance_if_string_matches(starts_with_fn("f32"))
                    || advance_if_string_matches(starts_with_fn("f64")))
                        return std::unexpected(
                            lexer_error::wrong_numeric_format(
                                off,
                                cursor,
                                wrong_numeric_format_reason::floating_suffix_after_nondecimal 
                            )
                        );
                return source_token::integer_literal(off, cursor - off, suffix, lit);
            };

        if(advance_if_string_matches(starts_with_fn("0x"))) {
            auto _hex = [](literal_value& lit, char c) -> bool {
                if(std::isdigit(c)) {
                    lit = lit.val * 16 + (c - '0');
                    return true;
                } else if(is_one_of<'a','b','c','d','e','f'>(c)) {
                    lit = lit.val * 16 + (c - 'a' + 10);
                    return true;
                } else return false;
            };
            return parse_non_decimal_integer(_hex);
        }
        else if (advance_if_string_matches(starts_with_fn("0o"))) {
            auto _oct = [](literal_value& lit, char c) {
                if(c >= '0' && c < '8') {
                    lit = lit.val * 8 + (c - '0');
                    return true;
                } else return false;
            };
            return parse_non_decimal_integer(_oct);
        }
        else if (advance_if_string_matches(starts_with_fn("0b"))) {
            auto _bin = [](literal_value& lit, char c) {
                if(c == '0' || c == '1') {
                    lit = lit.val * 2 + (c - '0');
                    return true;
                } else return false;
            };
            return parse_non_decimal_integer(_bin);
        }
        else {
            type = token_type::integer_literal;
            uint64_t integer_part = 0; 
            uint64_t fraction_part = 0;
            uint64_t precision = 0;
            constexpr auto invalid_exp_part = std::numeric_limits<uint64_t>::max();
            uint64_t exponential_part = invalid_exp_part;
            bool neg_exp = false;
            // TODO: make the lexer reject a decimal starting with 0
            while(true) {
                char c = peek();
                if(!std::isdigit(c)) break;
                integer_part = integer_part * 10 + static_cast<uint64_t>(c - '0');
                advance();
            }
            if(peek() == '.'){
                advance();
                type = token_type::floating_literal;
                while(true) {
                    char c = peek();
                    if(!std::isdigit(c)) break;
                    fraction_part = fraction_part * 10 + static_cast<uint64_t>(c - '0');
                    precision++;
                    advance();
                }
                // TODO: make the lexer reject a literal with nothing after floating point
            }
            if(peek() == 'e') {
                advance();
                type = token_type::floating_literal;
                exponential_part = 0;
                if(peek() == '-') {
                    neg_exp = true;
                    advance();
                }
                //TODO: make the lexer reject an empty exponent
                while(true) {
                    char c = peek();
                    if(!std::isdigit(c)) break;
                    exponential_part = exponential_part * 10 + static_cast<uint64_t>(c - '0');
                    advance();
                }
            }

            // parsing suffix
            auto parse_f64 = [&]() -> std::float64_t {
                double f64 = static_cast<double>(integer_part);
                double fraction;
                if(precision) {
                    uint64_t tens = 1;
                    fraction = static_cast<double>(fraction_part) / tenof(precision);;
                } else {
                    fraction = 0;
                }
                if(exponential_part != invalid_exp_part) {
                    double sgn = neg_exp ? -1 : 1;
                    return std::float64_t((f64 + fraction) * (sgn * tenof(exponential_part)));
                } else return std::float64_t(f64 + fraction);
            };
            
            if(advance_if_string_matches(starts_with_fn("f32"))){
                suffix = integer_type::f32;
                auto f = static_cast<std::float32_t>(parse_f64());
                return source_token::floating_literal(off, cursor - off, floating_type::f32, f);
            }
            else if(advance_if_string_matches(starts_with_fn("f64"))){
                auto f = parse_f64();
                return source_token::floating_literal(off, cursor - off, floating_type::f64, f);
            } 
            else if( advance_if_string_matches(starts_with_fn("i8")))
                suffix = integer_type::i8;
            else if(advance_if_string_matches(starts_with_fn("i16")))
                suffix = integer_type::i16;
            else if(advance_if_string_matches(starts_with_fn("i32")))
                suffix = integer_type::i32;
            else if(advance_if_string_matches(starts_with_fn("i64")))
                suffix = integer_type::i64;
            else if(advance_if_string_matches(starts_with_fn("u8")))
                suffix = integer_type::u8;
            else if(advance_if_string_matches(starts_with_fn("u16")))
                suffix = integer_type::u16;
            else if(advance_if_string_matches(starts_with_fn("u32")))
                suffix = integer_type::u32;
            else if(advance_if_string_matches(starts_with_fn("u64")))
                suffix = integer_type::u64;
            // TODO: make lexer raise error when encounter a floating point literal with integer suffix
            if(type == token_type::integer_literal)
                return source_token::integer_literal(off, cursor - off, suffix, integer_part);
            else {
                auto f = parse_f64();
                return source_token::floating_literal(off, cursor - off, floating_type::invalid, f);
            }
        }
    }*/

    lexer_result<source_token> lexer::scan_byte_literal() {
        return source_token { cursor, 0, token_type::unknown };
    }

    lexer_result<source_token> lexer::scan_string_literal() {
        // TODO: add escape character support
        size_t start = cursor;
        advance();
        size_t end;
        while(true){
            char c = advance();
            if(c == '\0') 
                return std::unexpected {lexer_error::unterminated_string(start)}; 
            else if(c == '\"') {
                end = cursor; 
                break;
            } if(c == '\\') {
                char c = advance();
                // TODO: implement wrong escape character error
                switch(c) {
                    case 't': scratch.push_back('\t'); break;
                    case 'n': scratch.push_back('\n'); break;
                    case '"': scratch.push_back('\"'); break;
                    case '\\': scratch.push_back('\\'); break;
                    default: scratch.push_back(c); break;
                }
            } else {
                scratch.push_back(c);
            }
        }
        std::string_view view = scratch;
        auto id = pool.add_entry(view);
        scratch.clear();
        return source_token::string_literal(start, end - start, id);
    }
}