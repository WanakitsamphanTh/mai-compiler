#include "frontend/lexer.hpp"
#include "frontend/compiler.hpp"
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
            uint64_t h = 0;
            for (unsigned char c : view)
                h = c + (h << 6) + (h << 16) - h;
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

    constexpr uint32_t int_suffix_len(integer_type type) {
        switch(type) {
            using enum integer_type;
            case i8:
            case u8:
                return 2;
            case i16:
            case i32:
            case i64:
            case u16:
            case u32:
            case u64:
                return 3;
            default:
                return 0;            
        }
    }

    constexpr uint32_t float_suffix_len(floating_type type) {
        switch(type) {
            using enum floating_type;
            case f32:
            case f64:
                return 3;
            default:
                return 0;            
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

    memory::string_pool& lexer::stringpool() {
        return this->_compiler.get_stringpool();
    }
    std::string& lexer::stringscratch() {
        return this->_compiler.get_scratches().string;
    }

    lexer_output lexer::take() && {
        auto& line_pos = _compiler.get_data_arena().line_pos;
        auto& tmp = _compiler.get_scratches().line_pos;

        auto offset = line_pos.size();
        auto count = tmp.size();

        line_pos.append_range(tmp);
        return lexer_output(offset, count, std::move(tokens));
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

    char lexer::advance(){
        if(cursor >= src.size()) return '\0';
        char c = src[cursor];
        cursor++;
        if(c == '\n') _compiler.get_scratches().line_pos.push_back(cursor);
        return c;
    }

    lexer_result<source_token> lexer::next() {
        while(true) {
            consume_while([this](char c) {
                if(this->newline) return is_one_of<' ', '\n', '\r', '\t'>(c);
                else return is_one_of<' ', '\r', '\t'>(c);
            });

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
        if(!c) return source_token{ off , 0, token_type::eof};
        if(c == '\n') {
            newline = true;
            advance();
            return source_token { off, 1, token_type::newline };
        } else {
            newline = false;
        }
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
                else if(advance_if_string_matches(starts_with_fn("<<")))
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
            case '.': {
                if(match_string(
                    [](std::string_view view){
                        return view.size() > 1 && std::isdigit(view[1]);
                    }
                )) return scan_numeral(); 
                else advance(); return source_token { off, 1, token_type::dot };
            }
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
                    return scan_numeral();
                else if(std::isalpha(c) || c == '_') 
                    return scan_keyword_or_id();
                else return std::unexpected(lexer_error::unknown_character(off));
            }
        }
    }

    auto lexer::scan_keyword_if() -> lexer_result<std::tuple<std::optional<source_token>, uint32_t, uint32_t>> {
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
        std::string_view view = src.substr(off, len);
        
        auto type = keyword_token_table.lookup(view);
        if(type) return std::tuple(source_token { off, len, *type}, off, len);
        else {
            cursor = off;
            return std::tuple(std::nullopt, off, len);
        }
    }

    lexer_result<source_token> lexer::scan_keyword_or_id() {
        auto result = scan_keyword_if();
        if(!result) 
            return std::unexpected(result.error());
        auto [token, off, len] = *result;
        if(token) 
            return *token;
        cursor = off + len;
        auto view = src.substr(off, len);
        auto ref = stringpool().add_entry(view);
        return source_token::identifier(off, len, ref);
    }

    struct decimal_token {
        uint32_t offset;
        uint32_t length;
        static constexpr decimal_token invalid() {
            return decimal_token{0,0};
        }
        constexpr bool is_invalid() const { return length == 0; }
    };


    struct floating_token {
        decimal_token integer;
        decimal_token fraction = decimal_token::invalid();
    };

    enum class sign { nosgn, plus, minus };

    struct sci_notation_token{
        decimal_token integer;
        decimal_token fraction;
        sign sgn;
        decimal_token exponent;

        sci_notation_token(decimal_token i, decimal_token f, sign sgn, decimal_token exp)
            : integer(i), fraction(f), sgn(sgn), exponent(exp) {}
        sci_notation_token(decimal_token i, sign sgn, decimal_token exp)
            : integer(i), fraction(decimal_token::invalid()), sgn(sgn), exponent(exp) {}
    };

    lexer_result<source_token> lexer::scan_bin_literal() {
        auto off = cursor - (sizeof("0b") - 1);

        while(advance_if_match(is_one_of<'0','1'>)){}
        auto len = cursor - off;
        
        if(len <= 2) {
            // TODO: add malformed integer error
            return std::unexpected(lexer_error::unknown());
        } 

        uint64_t val;
        auto view = src.substr(off + 2, len);
        auto [_, ec] = std::from_chars(view.begin(), view.end(), val, 2);
        if(ec != std::errc{}) {
            return std::unexpected(lexer_error::unknown());
        }
        
        auto itype = scan_int_suffix();
        if(!itype) return std::unexpected(itype.error());
    
        return source_token::integer_literal(off, len + int_suffix_len(*itype), *itype, val);
    }
    
    lexer_result<source_token> lexer::scan_hex_literal() {
        auto off = cursor - (sizeof("0x") - 1);
        
        while(advance_if_match([](char c) { return std::isdigit(c) || c >= 'a' && c <= 'f'; })){}
        auto len = cursor - off;
        
        if(len <= 2) {
            // TODO: add malformed integer error
            return std::unexpected(lexer_error::unknown());
        } 

        uint64_t val;
        auto view = src.substr(off + 2, len);
        auto [_, ec] = std::from_chars(view.begin(), view.end(), val, 16);
        if(ec != std::errc{}) {
            return std::unexpected(lexer_error::unknown());
        }
        
        auto itype = scan_int_suffix();
        if(!itype) return std::unexpected(itype.error());
    
        return source_token::integer_literal(off, len + int_suffix_len(*itype), *itype, val);
    }

    lexer_result<source_token> lexer::scan_oct_literal() {
        auto off = cursor - (sizeof("0") - 1);

        while(advance_if_match([](char c) { return c >= '0' && c <= '7'; })){}
        auto len = cursor - off;
        
        if(len < 2) {
            // TODO: add malformed integer error
            return std::unexpected(lexer_error::unknown());
        } 

        uint64_t val;
        auto view = src.substr(off + 1, len);
        auto [_, ec] = std::from_chars(view.begin(), view.end(), val, 8);
        if(ec != std::errc{}) {
            return std::unexpected(lexer_error::unknown());
        }
        
        auto itype = scan_int_suffix();
        if(!itype) return std::unexpected(itype.error());
    
        return source_token::integer_literal(off, len + int_suffix_len(*itype), *itype, val);
    }

    lexer_result<source_token> lexer::scan_float(decimal_token ipart) {
        auto offset = cursor;
        consume_while([](char c) { return std::isdigit(c); });
        auto len = cursor - offset;
        decimal_token fpart { offset, len };
    
        if(advance_if_match(is_one_of<'e'>))
            return scan_scientific(ipart, fpart);
    
        floating_token token { ipart, fpart};

        auto ftype = scan_float_suffix();
        if(!ftype)
            return std::unexpected(ftype.error());
        return parse_float(token, *ftype);
    }
    lexer_result<source_token> lexer::scan_scientific(decimal_token, decimal_token) {
        return std::unexpected(lexer_error::unimplemented(__PRETTY_FUNCTION__));
    }

    lexer_result<integer_type> lexer::scan_int_suffix() {
        if(!std::isalpha(peek())) 
            return integer_type::unspecified;
        auto result = scan_keyword_if();
        if(!result) return std::unexpected(result.error());
        auto [wrapped_token, off, len] = *result;

        if(!wrapped_token)
            return std::unexpected(lexer_error::wrong_numeric_format(cursor, cursor, wrong_numeric_format_reason::not_integer_suffix));
        
        auto token = *wrapped_token;   
        switch(token.type) {
            case token_type::i8: return integer_type::i8;
            case token_type::i16: return integer_type::i16;
            case token_type::i32: return integer_type::i32;
            case token_type::i64: return integer_type::i64;
            case token_type::u8: return integer_type::u8;
            case token_type::u16: return integer_type::u16;
            case token_type::u32: return integer_type::u32;
            case token_type::u64: return integer_type::u64;
            default:
                return std::unexpected(lexer_error::wrong_numeric_format(token.offset, cursor, wrong_numeric_format_reason::not_integer_suffix));
        }
    }
    lexer_result<floating_type> lexer::scan_float_suffix() {
        if(!std::isalpha(peek())) 
            return floating_type::unspecified;
        auto result = scan_keyword_if();
        if(!result) return std::unexpected(result.error());
        auto [wrapped_token, off, len] = *result;

        if(!wrapped_token)
            return std::unexpected(lexer_error::wrong_numeric_format(cursor, cursor, wrong_numeric_format_reason::not_float_suffix));
        
        auto token = *wrapped_token;   
        switch(token.type) {
            case token_type::f32: return floating_type::f32;
            case token_type::f64: return floating_type::f64;
            default:
                return std::unexpected(lexer_error::wrong_numeric_format(token.offset, cursor, wrong_numeric_format_reason::not_float_suffix));
        }
    }

    lexer_result<source_token> lexer::parse_float(floating_token token, floating_type t) {
        size_t off = token.integer.offset;
        size_t len = (token.fraction.offset + token.fraction.length) - off;
        auto view = std::string_view(src).substr(off, len);
        double val;
        auto [_, e] = std::from_chars(view.begin(), view.end(), val);
        if(e != std::errc{}) { 
            // TODO: implement error report
            return std::unexpected(lexer_error::unknown());
        }
        len += float_suffix_len(t);
        return source_token::floating_literal(off, len, t, literal_value(val));
    }

    lexer_result<source_token> lexer::parse_sci_notation(sci_notation_token token, floating_type t) {
        size_t off = token.integer.offset;
        size_t len = (token.exponent.offset + token.exponent.length) - off;
        auto view = std::string_view(src).substr(off, len);
        double val;
        auto [_, e] = std::from_chars(view.begin(), view.end(), val);
        if(e != std::errc{}) { 
            // TODO: implement error report
            return std::unexpected(lexer_error::unknown());
        }
        if(t == floating_type::f32) {
            float f = static_cast<float>(val);
            val = f;
            len += sizeof("f32") - 1;
        } else if(t == floating_type::f64) {
            len += sizeof("f64") - 1;
        }
        return source_token::floating_literal(off, len, t, literal_value(val));
    }

    lexer_result<source_token> lexer::scan_numeral() {
        // binary :: "0b" [0-1]+
        // octal :: "0" [0-7]+
        // hexadecimal :: "0x" [0-9a-f]+
        // (TODO: add capital support)
        // decimal :: [[1-9]digit* | "0"]
        // integer literal 
        // :: [decimal | binary | octal | hexadecimal ] int_suffix

        // floating :: decimal? "." digit+
        // floating scientific notation 
        //  :: [decimal | floating] "e" ["+"|"-"]? decimal
        // floating literal : [floating | floating scientific notation] float_suffix

        // if base prefix parse as non-decimal
        // else parse decimal
        //      if found "." parse as float
        //      if found "e" parse as scientific
        //      parse suffix
        //      return token

        token_type type = token_type::unknown;
        uint32_t subtype = 0;

        if(advance_if_string_matches(starts_with_fn("0x")))
            return scan_hex_literal();
        else if(advance_if_string_matches(
                [](std::string_view view) { return view.size() > 1 && view[0] == '0' && std::isdigit(view[1]); }
            )) return scan_oct_literal();
        else if(advance_if_string_matches(starts_with_fn("0b")))
            return scan_bin_literal();
        
        size_t off = cursor;
        decimal_token int_part { off, 0 };

        char c;
        while(advance_if_match([](char c) { return std::isdigit(c); })){}
        int_part.length =  cursor - off;

        if(advance_if_match(is_one_of<'.'>))
            return scan_float(int_part);

        if(advance_if_match(is_one_of<'e'>))
            return scan_scientific(int_part, decimal_token::invalid());

        auto retract_offset = cursor;
        if(auto ftype = scan_float_suffix(); ftype) {
            if(*ftype != floating_type::unspecified)
                return parse_float(floating_token{int_part, decimal_token::invalid()}, *ftype);
        } else {
            auto& err = ftype.error();
            if(err.type != lexer_error_type::wrong_numeric_format
                || err.ctx.wrong_numeric_format.reason != wrong_numeric_format_reason::not_float_suffix)
            return std::unexpected(err);
        }

        cursor = retract_offset;
        auto itype = scan_int_suffix();
        if(!itype) 
            return std::unexpected(itype.error());

        uint64_t val = 0;
        auto view = std::string_view(src).substr(int_part.offset, int_part.length);
        auto [_, ec] = std::from_chars(view.begin(), view.end(), val);
        if(ec != std::errc{})
            return std::unexpected(lexer_error::unknown());
        
        auto len = int_part.length + int_suffix_len(*itype);
        return source_token::integer_literal(int_part.offset, len, *itype, val);
    }
    
    lexer_result<source_token> lexer::scan_byte_literal() {
        auto cursor = this->cursor;
        advance();
        if(this->peek_at(1) == '\'') {
            auto c = advance();
            advance();
            return source_token { cursor, 3, token_type::unknown };
        } else {
            return source_token { cursor, 1, token_type::apostrophy };
        }        
    }

    lexer_result<source_token> lexer::scan_string_literal() {
        // TODO: add escape character support
        size_t start = cursor;
        auto& scratch = stringscratch();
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
        auto id = this->stringpool().add_entry(view);
        scratch.clear();
        return source_token::string_literal(start, end - start, id);
    }
}