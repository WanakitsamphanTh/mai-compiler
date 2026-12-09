#pragma once
#include <cstdint>
#include <variant>
#include <vector>
#include "frontend/lexer.hpp"


namespace frontend {
    using compiler_error = std::variant<lexer_error>;

    struct error_context {
        compiler_error error;
        uint32_t src_id;
    };
    
    class diagnostics {
        std::vector<error_context> errs;
    public:
        diagnostics(): errs{} {}
        diagnostics(diagnostics&&) = default;
        diagnostics(const diagnostics&) = delete;
        ~diagnostics() = default;
        void add(compiler_error&& err, uint32_t src_id) {
            errs.push_back({std::move(err), src_id});
        }
        error_context& operator[](uint32_t index) {
            return errs[index];
        }
        const error_context& operator[](uint32_t index) const {
            return errs[index];
        }
        template<class Self>
        auto begin(this Self& self) { return self.errs.begin(); }
        template<class Self>
        auto end(this Self& self) { return self.errs.end(); }
        auto size() const { return errs.size(); }
        auto empty() const { return errs.empty(); }
    };
}