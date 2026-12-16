#pragma once
#include "frontend/token.hpp"
#include "common.hpp"
#include "token.hpp"
#include <cstdint>
#include <string_view>
#include <expected>
#include <type_traits>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

namespace frontend {
    class compiler;

    enum class lexer_error_type {
        unknown_character,
        unterminated_string,
        unterminated_comment,
        wrong_numeric_format,
        unimplemented_error,
        unknown
    };

    constexpr std::string_view get_string(lexer_error_type e) {
        switch(e) {
            case lexer_error_type::unknown_character:
                return "unknown character";
            case lexer_error_type::unterminated_string:
                return "unterminated string";
            case lexer_error_type::unterminated_comment:
                return "unterminated comment";
            case lexer_error_type::wrong_numeric_format:
                return "wrong_numeric_format";
            case frontend::lexer_error_type::unimplemented_error:
                return "unimplemented";
            case lexer_error_type::unknown:
                return "unknown";
            default: return "invalid error code";
        }
    }

    enum class wrong_numeric_format_reason {
        no_digits_after_base_prefix,
        no_digits_after_decimal_point,
        not_integer_suffix,
        not_float_suffix,
        floating_suffix_after_nondecimal,
        invalid_suffix
    };

    constexpr std::string_view get_string(wrong_numeric_format_reason reason) {
        switch(reason) {
            case wrong_numeric_format_reason::floating_suffix_after_nondecimal:
                return "floating_suffix_after_nondecimal";
            case wrong_numeric_format_reason::no_digits_after_base_prefix:
                return "no_digits_after_base_prefix";
            case wrong_numeric_format_reason::no_digits_after_decimal_point:
                return "no_digits_after_decimal_point";
            case wrong_numeric_format_reason::not_integer_suffix:
                return "not integer suffix";
            case wrong_numeric_format_reason::not_float_suffix:
                return "not float suffix";
            case wrong_numeric_format_reason::invalid_suffix:
                return "invalid_suffix";
            default: return "ivalid reason code";
        }
    }

    struct wrong_numeric_format_ctx {
        size_t offset;
        size_t cur;
        wrong_numeric_format_reason reason;
    };

    struct source_position {
        uint32_t line; 
        uint32_t pos;
    };

    struct source_file {
        std::string_view src;
        std::vector<size_t> lines;

        source_file(std::string_view src): src(src), lines() {
            lines.push_back(0);
        } 
        
        void add_line(size_t line_offset) {
            lines.push_back(line_offset);
        }

        source_position get_line_and_pos(size_t offset) const {
            size_t low = 0;
            size_t high = lines.size() - 1;
            while(low <= high){
                size_t mid = (low + high) / 2;
                if(offset >= lines[mid]) {
                    if(mid == lines.size() - 1) {
                        return { mid, offset - lines[mid] };
                    }
                    else if(offset < lines[mid + 1]) {
                        return { mid, offset - lines[mid] };
                    } else {
                        low = mid + 1;
                    }
                } else {
                    high = mid - 1;
                }
            }
            return { low, offset - lines[low] };
        }
    };

    struct lexer_error;
    struct src_lexer_error { const source_file& src; const lexer_error& err; };

    struct lexer_error {
        union lexer_error_ctx {
            uint32_t offset;
            wrong_numeric_format_ctx wrong_numeric_format;
            const char* fn;
        } ctx;
        lexer_error_type type;
        static_assert(std::is_trivial_v<lexer_error_ctx>, "lexer_error::lexer_error_ctx is not trivial!");
    
        static constexpr lexer_error unknown() {
            lexer_error err;
            err.type = lexer_error_type::unknown;
            return err;
        }
        
        static constexpr lexer_error unimplemented(const char* fn) {
            lexer_error err;
            err.type = lexer_error_type::unimplemented_error;
            err.ctx.fn = fn;
            return err;
        }
        static constexpr lexer_error unknown_character(size_t off) {
            lexer_error err;
            err.type = lexer_error_type::unknown_character;
            err.ctx.offset = off;
            return err;
        }
        static constexpr lexer_error unterminated_string(size_t off) {
            lexer_error err;
            err.type = lexer_error_type::unterminated_string;
            err.ctx.offset = off;
            return err;
        }
        static constexpr lexer_error unterminated_comment(size_t off) {
            lexer_error err;
            err.type = lexer_error_type::unterminated_comment;
            err.ctx.offset = off;
            return err;
        }
        static constexpr lexer_error wrong_numeric_format(size_t off, size_t cur, wrong_numeric_format_reason reason) {
            lexer_error err;
            err.type = lexer_error_type::wrong_numeric_format;
            err.ctx.wrong_numeric_format = wrong_numeric_format_ctx {
                .offset = off,
                .cur = cur,
                .reason = reason
            };
            return err;
        }

        constexpr src_lexer_error pair_source(const source_file& src) {
            return src_lexer_error { src, *this };
        }
    };


    template<class T>
    using lexer_result = std::expected<T, lexer_error>;

    struct decimal_token;
    struct floating_token;
    struct sci_notation_token;

    struct source_lines {
        uint32_t offset;
        uint32_t count;
    };

    struct lexer_output {
        source_lines lines;
        std::vector<source_token> tokens;
        lexer_output(uint32_t offset, uint32_t count, std::vector<source_token>&& tokens)
            : lines{ offset, count }, tokens(std::move(tokens)) {} 
    };


    class lexer {
        compiler& _compiler;
        std::string_view src;
        std::vector<source_token> tokens;
        size_t cursor;
        bool newline;
    public:
        lexer(std::string_view _src, compiler& com) : src(_src), tokens(), cursor(0), _compiler(com), newline(false) {
            tokens.reserve(std::max<size_t>(_src.size() / 12, 32));
        }

        lexer(lexer&&) = default;
        lexer(const lexer&) = delete;
        ~lexer() = default;

        [[nodiscard]] lexer_result<void> scan() {
            while(true) {
                auto token = next();
                if(!token) return std::unexpected(token.error());
                if(token->is_eof()) return {};
                tokens.push_back(*token);
            }
        }
        [[nodiscard]] recovery recover(const lexer_error& err);

        lexer_output take() &&;

        const auto& source() const {
            return src;
        }

    private:
        memory::string_pool& stringpool();
        std::string& stringscratch();

        lexer_result<source_token> next();
        lexer_result<source_token> scan_symbol();
        auto scan_keyword_if() -> lexer_result<std::tuple<std::optional<source_token>, uint32_t, uint32_t>>;
        lexer_result<source_token> scan_keyword_or_id();
        lexer_result<source_token> scan_numeral();

        lexer_result<source_token> scan_bin_literal();
        lexer_result<source_token> scan_hex_literal();
        lexer_result<source_token> scan_oct_literal();
        lexer_result<integer_type> scan_int_suffix();
        lexer_result<floating_type> scan_float_suffix();
        lexer_result<source_token> scan_float(decimal_token);
        lexer_result<source_token> scan_scientific(decimal_token, decimal_token);

        lexer_result<source_token> parse_float(floating_token, floating_type);
        lexer_result<source_token> parse_sci_notation(sci_notation_token, floating_type);
        

        lexer_result<source_token> scan_string_literal();
        lexer_result<source_token> scan_byte_literal();
        

        char peek() const { 
            return (cursor >= src.size()) ? '\0' : src[cursor]; 
        }

        char peek_at(uint32_t i) const {
            uint32_t _cursor = cursor + i;
            return (_cursor >= src.size()) ? '\0' : src[_cursor]; 
        }

        std::string_view peek_str() const {
            if(cursor >= src.size()) return src.end();
            return src.substr(cursor);
        }

        char advance();

        template<char... C>
        char consume() {
            char c = peek();
            if(((c == C) || ...)) return advance();
            return c;
        }

        template<class Fn>
        char consume_while(Fn&& fn) {
            while(true){
                char c = peek();
                if(c == '\0' || !std::invoke(fn, c)) return c;
                advance();
            }
        }

        template<class Fn>
        char consume_until(Fn&& fn) {
            while(true){
                char c = peek();
                if(c == '\0' || std::invoke(fn, c)) return c;
                advance();
            }
        }

        template<class Fn>
        bool consume_until_string_matches(Fn&& fn) {
            while(!match_string(fn)){
                if(peek() == '\0') return false;
                advance();
            }
            return true;
        }

        template<class F> // F: char -> bool
        bool match_char(F&& pred) {
            return std::invoke(std::forward<F>(pred), peek());
        }

        template<class F> // F: string_view -> convertible_to<bool>
        bool match_string(F&& pred) {
            return static_cast<bool>(std::invoke(std::forward<F>(pred), peek_str()));
        }

        template<class F> // F: char -> bool
        bool advance_if_match(F&& pred) {
            auto result = std::invoke(std::forward<F>(pred), peek());
            if(result) advance();
            return result;
        }

        template<class F> // F: string_view -> size_t
        bool advance_if_string_matches(F&& pred) {
            auto result = std::invoke(std::forward<F>(pred), peek_str());
            if(result) {
                for(int i = 0; i < result; i++) advance();
            }
            return static_cast<bool>(result);
        }
    };

    void _debug_print_keyword_table();
}

template<>
struct std::formatter<frontend::lexer_error_type> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }
    auto format(frontend::lexer_error_type e, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "{}",frontend::get_string(e));
    }
};

template<>
struct std::formatter<frontend::src_lexer_error> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }
    auto format(const frontend::src_lexer_error& err, std::format_context& ctx) const {
        const auto& e = err.err;
        const auto& src = err.src;
        frontend::source_position pos;
        switch(e.type) {
            case frontend::lexer_error_type::unknown_character:
                pos = src.get_line_and_pos(e.ctx.offset);
                return std::format_to(
                    ctx.out(),
                    "(\"{}\", offset: {}, line: {}, pos: {}, \'{}\')",
                    frontend::get_string(e.type),
                    e.ctx.offset,
                    pos.line,
                    pos.pos,
                    src.src[e.ctx.offset]
                );
            case frontend::lexer_error_type::wrong_numeric_format:
                pos = src.get_line_and_pos(e.ctx.wrong_numeric_format.offset);
                return std::format_to(
                    ctx.out(),
                    "(\"{}\", offset: {}, len: {}, line: {}, pos: {} reason: {})",
                    frontend::get_string(e.type),
                    e.ctx.wrong_numeric_format.offset,
                    e.ctx.wrong_numeric_format.cur,
                    pos.line,
                    pos.pos,
                    get_string(e.ctx.wrong_numeric_format.reason)
                );
            case frontend::lexer_error_type::unimplemented_error:
                return std::format_to(
                    ctx.out(),
                    "(\"{}\", function: \"{}\")",
                    frontend::get_string(e.type),
                    e.ctx.fn
                );
            case frontend::lexer_error_type::unterminated_string:
            case frontend::lexer_error_type::unterminated_comment:
            case frontend::lexer_error_type::unknown:
            default:
                pos = src.get_line_and_pos(e.ctx.offset);
                return std::format_to(
                    ctx.out(),
                    "(\"{}\", offset: {}, line: {}, pos: {})",
                    frontend::get_string(e.type),
                    e.ctx.offset,
                    pos.line,
                    pos.pos
                );
        }
    }
};