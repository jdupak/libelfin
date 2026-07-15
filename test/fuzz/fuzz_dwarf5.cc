/*
 * DWARF5 Fuzzing Harness
 * 
 * This file provides a fuzzing harness for testing the robustness
 * of the DWARF5 parsing implementation against malformed input.
 * 
 * Build with libFuzzer:
 *   clang++ -fsanitize=fuzzer,address -g \
 *       -I../../ \
 *       fuzz_dwarf5.cc \
 *       -o fuzz_dwarf5 \
 *       -L../../dwarf -ldwarf++ \
 *       -L../../elf -lelf++
 * 
 * Run:
 *   ./fuzz_dwarf5 corpus/ -max_len=1048576 -jobs=4
 */

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <functional>

#include "../../dwarf/dwarf++.hh"
#include "../../elf/elf++.hh"

/**
 * Try to parse the given data as an ELF file with DWARF debug info.
 * Returns 0 regardless of success/failure (for fuzzer).
 */
static int try_parse_dwarf(const uint8_t *data, size_t size) {
    // Minimum ELF header size
    if (size < 52) return 0;
    
    // Write to temp file (required for mmap loader)
    char path[] = "/tmp/fuzz_XXXXXX";
    int fd = mkstemp(path);
    if (fd < 0) return 0;
    
    ssize_t written = write(fd, data, size);
    close(fd);
    
    if (written != (ssize_t)size) {
        unlink(path);
        return 0;
    }
    
    // Try to parse
    try {
        ::elf::elf f(::elf::create_mmap_loader(path));
        ::dwarf::dwarf dw(::dwarf::elf::create_loader(f));
        
        // Iterate through compilation units
        for (const auto& cu : dw.compilation_units()) {
            const auto& root = cu.root();
            
            // Recursively visit DIEs
            std::function<void(const dwarf::die&)> visit;
            visit = [&](const dwarf::die& d) {
                // Try to access tag
                (void)d.tag;
                
                // Try to iterate attributes
                for (const auto& attr : d.attributes()) {
                    // Try to convert to string
                    try { 
                        (void)dwarf::to_string(attr.second); 
                    } catch (...) { }
                }
                
                // Visit children
                for (const auto& child : d) {
                    visit(child);
                }
            };
            visit(root);
            
            // Try line table
            try {
                const auto& lt = cu.get_line_table();
                if (lt.valid()) {
                    for (const auto& e : lt) {
                        (void)e.line;
                        (void)e.address;
                        if (e.file) {
                            (void)e.file->path;
                        }
                    }
                }
            } catch (...) { }
        }
    } catch (...) {
        // Expected for malformed input
    }
    
    unlink(path);
    return 0;
}

#ifdef FUZZING_BUILD_MODE_UNSAFE_FOR_PRODUCTION
// libFuzzer entry point
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    return try_parse_dwarf(data, size);
}
#else
// Standalone mode for testing
int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <file>\n", argv[0]);
        return 1;
    }
    
    FILE* f = fopen(argv[1], "rb");
    if (!f) {
        perror("fopen");
        return 1;
    }
    
    fseek(f, 0, SEEK_END);
    size_t size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    uint8_t* data = new uint8_t[size];
    fread(data, 1, size, f);
    fclose(f);
    
    int result = try_parse_dwarf(data, size);
    
    delete[] data;
    
    printf("Parsed %s (result: %d)\n", argv[1], result);
    return result;
}
#endif
