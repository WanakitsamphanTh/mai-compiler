#include "common.hpp"
#include <cstddef>
#include <cstring>

namespace memory {
    void arena::reserve(size_t size) {
        auto ptr = reinterpret_cast<uint8_t*>(std::realloc(_buf, _cap + size));
        if(!ptr) throw std::bad_alloc{};
        _buf = ptr;
        _cap = _cap + size;
    }
    size_t arena::allocate(size_t size, size_t alignment) {
        if (alignment == 0 || (alignment & (alignment - 1)) != 0)
            throw std::bad_alloc{};
        if (_brk_off > std::numeric_limits<size_t>::max() - (alignment - 1))
            throw std::bad_alloc{};

        auto off = _brk_off;
        if(off % alignment) {
            off = (off + alignment - 1) & ~(alignment - 1);
        }
        auto end = off + size;
        if(end > _cap) 
            reserve(std::max<size_t>(end - _cap,_cap));
        _brk_off = end;
        return off;
    }

    size_t string_pool::add_entry(std::string_view str, uint64_t hash) {
        if(auto id = lookup(str, hash); id != invalid_index)
            return id;

        size_t entry_id = _pool.size();
        size_t count = entry_id + 1;
        if(count >= _table.size()) 
            grow();
        size_t size = _table.size();
        size_t index =  hash % size;
        while(_table[index] != invalid_index)
            index = (index + 1) % size;
        size_t offset = _arena.allocate(str.size() + 1, 1);
        char* ptr = _arena.template at<char*>(offset);
        memcpy(ptr, str.data(), str.size());
        ptr[str.size()] = '\0';
        _pool.push_back({ offset, str.size(), hash});
        _table[index] = entry_id;
        return entry_id;
    }

    size_t string_pool::lookup(std::string_view str, uint64_t hash) {
        size_t size =  _table.size();
        if(size == 0) return invalid_index;
        size_t i = hash % size;
        size_t start = i;
        while(true) {
            auto entry_id = _table[i];
            if(entry_id == invalid_index) break;
            auto entry = this->entry(entry_id);
            auto stored = _arena.template at<const char*>(entry.offset);
            if(str.size() == entry.length 
                && memcmp(stored, str.data(), str.size()) == 0) 
                return entry_id;
            i = (i + 1) % size;
            if(i == start) break;
        }
        return invalid_index;
    }

    void string_pool::grow() {
        auto size = _table.size() * 15 / 10;
        size = std::max<size_t>(size, 8);
        std::vector<size_t> new_table(size, invalid_index);
        for(auto& entry_id: _table) {
            if(entry_id == invalid_index) 
                continue;
            size_t index = entry(entry_id).hash % size;
            while(new_table[index] != invalid_index)
                index = (index + 1) % size;
            new_table[index] = entry_id;
        }
        _table = std::move(new_table);   
    }
}