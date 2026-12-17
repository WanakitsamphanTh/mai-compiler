#include <frontend/compiler.hpp>
#include <print>
#include <malloc.h>
#include <chrono>
#include <memory>

#include <malloc.h>
#include <unistd.h>

using namespace std;

void report_mem() {
    struct mallinfo2 mi = mallinfo2();
    std::println("Heap allocated (uordblks): {} bytes", mi.uordblks);
    std::println("Heap freed (fordblks): {} bytes", mi.fordblks);
}

int main(int argc, char** argv) {
    struct mallinfo2 start_mi = mallinfo2();

    try {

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

        compiler.print_diagnostics();

        const auto end = std::chrono::steady_clock::now();
        const auto elapsed_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        std::println("elapsed time: {}", elapsed_ns);
        std::println("sizeof(compiler): {}", sizeof(frontend::compiler));

        struct mallinfo2 end_mi = mallinfo2();
        std::println("Heap allocated (uordblks): {} bytes", end_mi.uordblks - start_mi.uordblks);
    } catch(const std::unexpected<frontend::parser_error>& err) {
        auto e = err.error();
        std::println(stderr, "catched parser error: ");
        if(e.type == frontend::parser_error_type::unimplemented) {
            std::println(stderr, "unimplemented at {}", e.ctx.where);
        }
    }
    return 0;
}