#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <format>
#include <sstream>
#include <string_view>
#include <expected>
#include <optional>
#include "frontend/lexer.hpp"
#include "common.hpp"
#include <print>

using namespace std;

std::optional<std::string> read_file(const char* name) {
    std::ifstream file(name);
    if(!file) {
        return std::nullopt;
    }
    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

int main(int argc, char** argv) {
    if(argc < 2) {
        std::println(stderr, "expected file name");
        std::abort();
    }

    const char* filename = argv[1];
    std::string src = [filename]() -> std::string {
        auto result = read_file(filename);
        if(!result) {
            std::println(stderr, "cannot open file");
            std::abort();
        }
        return std::move(*result);
    }();

    auto clock = std::chrono::steady_clock();
    auto start = clock.now();

    memory::arena arena;
    memory::string_pool pool(arena);
    
    frontend::lexer lexer(src, pool);
    // lexing
    while(1) {
        auto result = lexer.scan();
        if(!result) {
            auto& err = result.error();
            std::println(stderr, "[lexer error]: {}", err.pair_source(lexer.source()));
            if(lexer.recover(err) != recovery::recovered) {
                std::println(stderr, "[lexer] unable to recover");
                std::abort();
            }
        } else break;
    }

    auto end = clock.now();
    auto duration = (end - start).count();

    auto tokens = std::move(lexer).take();

    std::println("source (len: {}):\n{}", src.size(), src);
    std::println("tokens: ");
    for(int i = 0; i < tokens.size(); i++) {
        auto pos = lexer.source().get_line_and_pos(tokens[i].offset);
        std::println("{} {}:{} {}", i, pos.line, pos.pos, tokens[i]);
    }

    pool.foreach_entry([&pool](const auto& entry){
        auto str = pool.string(entry);
        std::println("({},{},{}): \"{}\"", entry.offset, entry.length, entry.hash, str);
    });

    frontend::_debug_print_keyword_table();

    std::println("elapsed time: {} ns", duration);
    return 0;
}