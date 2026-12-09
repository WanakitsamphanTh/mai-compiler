#pragma once
#include <cstdint>
#include <cstdio>
#include <functional>
#include <limits>
#include <new>
#include <type_traits>
#include <vector>
#include <functional>
#include <cstdlib>
#include <string_view>

namespace memory {
    class arena {
        size_t _cap;
        uint8_t* _buf;      // 8- or 16-bytes guarantee
        size_t _brk_off;
    public:
        static constexpr auto invalid_offset = std::numeric_limits<size_t>::max();
        arena(): _cap(0), _buf(nullptr), _brk_off(0) {}
        arena(arena&& other): _cap(other._cap), _buf(other._buf), _brk_off(other._brk_off) {
            _brk_off = 0;
            _cap = 0;
            _buf = nullptr;
        }
        void reserve(size_t size);
        size_t allocate(size_t size, size_t alignment);
        template<class Ptr = void*>
        Ptr at(size_t off) const {
            return reinterpret_cast<Ptr>(_buf + off);
        }
        ~arena() {
            std::free(_buf);
        }
    };

    struct string_entry {
        size_t offset = arena::invalid_offset;
        size_t length = 0;
        uint64_t hash = 0;
        bool is_empty() const { return offset == arena::invalid_offset; }
    };

    class string_pool {
        arena _arena;                  // 24:8
        std::vector<string_entry> _pool; // 24:8
        std::vector<size_t> _table; // 24:8
        [[no_unique_address]] std::hash<std::string_view> _hasher;
    public:
        static constexpr auto invalid_index = std::numeric_limits<size_t>::max();
        string_pool(arena&& arena): _arena(std::move(arena)), _table(), _pool(), _hasher() {}
        string_pool(string_pool&&) = default;
        string_pool(const string_pool&) = delete;
        ~string_pool() = default;
        size_t add_entry(std::string_view str) { return add_entry(str, _hasher(str)); }
        size_t lookup(std::string_view str) { return lookup(str, _hasher(str)); }

        size_t add_entry(std::string_view str, uint64_t hash);
        size_t lookup(std::string_view str, uint64_t hash);
        void grow();

        std::string_view string(const string_entry& entry) const {
            return std::string_view(_arena.template at<const char*>(entry.offset), entry.length);
        }

        std::string_view string(size_t index) const {
            return string(entry(index));
        }

        const string_entry& entry(size_t index) const { return _pool[index]; }
        template<class Self>
        auto& hasher() const { return this->_hasher; }

        void foreach_entry(auto&& f) const {
            for(const auto& entry: _pool) {
                f(entry);
            }
        }
    };

    template<class Resource>
    void destroy_resource(Resource& r) {
        using R = std::remove_cvref_t<Resource>;
        R(std::move(r));
    }
}