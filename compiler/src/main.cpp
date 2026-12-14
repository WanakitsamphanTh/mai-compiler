#include <frontend/compiler.hpp>
#include <print>
#include <malloc.h>
#include <chrono>
#include <memory>

using namespace std;


int main(int argc, char** argv) {
    if(argc < 2) {
        std::println(stderr, "expected file name");
        std::abort();
    }
    const auto start = std::chrono::steady_clock::now();

    auto compiler_ptr = std::make_unique<frontend::compiler>();
    auto& compiler = *compiler_ptr;
    for(int i = 1; i < argc; i++) {
        const char* filename = argv[i];
        compiler.add_translation_unit(filename);
    }
    compiler.print_sources();
    compiler.process();
    compiler.print_units();
    compiler.print_string_pool();

    const auto end = std::chrono::steady_clock::now();
    const auto elapsed_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
    std::println("elapsed time: {}", elapsed_ns);
    std::println("sizeof(compiler): {}", sizeof(frontend::compiler));

    malloc_stats();
    return 0;
}