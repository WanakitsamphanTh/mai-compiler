#pragma once

namespace frontend {
    namespace ast {

        type_id add_type(type_expr arg, uint64_t hash) {
            if(auto id = lookup(arg, hash); id != reserved_type_id) 
                return id;

            if(_pool.size() >= _table.size()) grow_pool();
            auto entry_id = type_expression_id(_pool.size());
            _pool.push_back({ arg, hash });

            auto size = _table.size();
            auto index = hash  % size;
            while(_table[index] != reserved_type_id)
                index = (index + 1) % size;
            _table[index] = entry_id;

            return entry_id;
        }

        type_id lookup(type_expr arg, uint64_t hash) const {
            auto start = hash % _table.size();
            auto i = start;
            while(1) {
                auto id = _table[i];
                if(id == reserved_type_id) break;
                const auto& entry = this->entry(id);
                if(entry.hash == hash && entry.type == arg)
                    return id;
                i = (i + 1) % _table.size();
                if(i == start) break;
            }
            return reserved_type_id;
        }

        void type_pool::grow_pool() {
            auto size = _table.size() * 15 / 10;
            size = std::max<size_t>(size, 16);
            std::vector<type_id> new_table(size, reserved_type_id);
            for(auto id: _table) {
                if(id == reserved_type_id) continue;
                auto& entry = this->entry(id);
                auto index = entry.hash % size;
                while(new_table[index] != reserved_type_id) 
                    index = (index + 1) % size;
                new_table[index] = std::move(entry);
            }
            std::swap(_table, new_table);
        }

        type_span_id type_pool::add_type_span(std::span<type_id> src, uint64_t hash) {
            if(auto id = lookup_type_span(src, hash); id != invalid_type_span_id)
                return id;

            if(_type_span_entry_pool.size() >= _type_span_table.size()) 
                grow_type_span_pool();

            auto start = _type_arena.size();
            auto len = src.size();
            for(auto id: src) _type_arena.push_back(id);
            auto entry = {hash, start, length};

            auto entry_id = _type_span_entry_pool.size();
            _pool.push_back(entry);

            auto index = hash % _type_span_table.size();
            while(_type_span_table[index] != invalid_type_span_id)
                index = (index + 1) % _type_span_table.size();
            _type_span_table[index] = entry_id;

            return entry_id;
        }

        type_span_id type_pool::lookup_type_span(std::span<type_id> src, uint64_t hash) const {
            auto size = _type_span_table.size();
            auto start = hash % size;
            auto i = start;
            while(1) {
                auto entry_id = _type_span_table[i];
                if(entry_id == invalid_type_span_id) break;
                auto entry = type_span_entry(entry_id);
                auto cache = this->type_span(entry);
                if(cache.size() == src.size()
                    && std::equal(cache.begin(), cache.end(), src.begin());) 
                        return entry_id;
                i = (i + 1) % size;
                if(i == start) break;
            }
            return invalid_type_span_id;
        }

        void type_pool::grow_type_span_pool() {
            auto size = _type_span_table.size() * 15 / 10;
            size = std::max<size_t>(size, 16);
            std::vector<type_span_id> new_table(size, reserved_type_id);
            for(auto id: _table) {
                if(id == invalid_type_span_id) 
                    continue;
                auto& entry = this->type_span_entry(id);
                auto index = entry.hash % size;
                while(new_table[index] != invalid_type_span_id) 
                    index = (index + 1) % size;
                new_table[index] = std::move(entry);
            }
            std::swap(_type_span_table, new_table);
        }
    }
}