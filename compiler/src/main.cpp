#include <frontend/compiler.hpp>
#include <print>

using namespace std;

int main(int argc, char** argv) {
    if(argc < 2) {
        std::println(stderr, "expected file name");
        std::abort();
    }
    frontend::compiler compiler;
    for(int i = 1; i < argc; i++) {
        const char* filename = argv[i];
        compiler.add_translation_unit(filename);
    }
    compiler.print_sources();
    compiler.tokenize();
    compiler.print_units();
    compiler.print_string_pool();
    return 0;
}