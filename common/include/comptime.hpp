#pragma once
#include <algorithm>
#include <cstdint>
#include <string_view>
#include <utility>
#include <optional>

namespace comptime {
    template<class K, class V, class Hasher, size_t N>
    struct dict {
    public:
        static constexpr auto size = N + 2;
        using entry = std::pair<K,V>;
        consteval dict(const entry (&list)[N], const entry& sentinel, Hasher&& hasher)
        : _table{}, _hasher(std::move(hasher)), sentinel(sentinel) {
            for(auto& entry: _table)
                entry = sentinel;
            for(auto [k,v] : list) {
                auto hash = _hasher(k);
                size_t index = hash % (size);
                while(_table[index] != sentinel) 
                    index = (index + 1) % (size);
                _table[index] = { k, v };
            }
        }
        constexpr std::optional<V> lookup(const K& key) const {
            auto hash = _hasher(key);
            auto i = hash % (size);
            while(true){
                if(_table[i] == sentinel) break;
                const auto& entry = _table[i];
                if(entry.first == key) return entry.second;
                i = (i + 1) % (size);
            }
            return std::nullopt;
        }
        const auto& table() const { return _table; }
        const auto& hasher() const { return _hasher; }
    private:
        entry sentinel;
        std::array<entry, size> _table;
        [[no_unique_address]] Hasher _hasher;
    };
}