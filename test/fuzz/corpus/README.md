# Fuzzing Corpus

This directory contains seed files for fuzzing the DWARF5 parser.

## Recommended Seeds

Copy the following files here to seed the fuzzer:

1. `fixtures/dwarf5/minimal-gcc` - GCC DWARF5 output
2. `fixtures/dwarf5/minimal-clang` - Clang DWARF5 output
3. `golden-gcc-4.9.2/example` - DWARF4 output
4. Any other valid ELF files with debug info

## Usage

```bash
# Build fuzzer (from test/fuzz directory)
cd test/fuzz
clang++ -fsanitize=fuzzer,address -g \
    -DFUZZING_BUILD_MODE_UNSAFE_FOR_PRODUCTION \
    -I../../ \
    fuzz_dwarf5.cc \
    -o fuzz_dwarf5 \
    ../../dwarf/libdwarf++.a \
    ../../elf/libelf++.a

# Seed corpus
cp ../fixtures/dwarf5/minimal-* corpus/
cp ../golden-gcc-4.9.2/example corpus/

# Run fuzzer
./fuzz_dwarf5 corpus/ -max_len=1048576 -jobs=4
```

## Options

- `-max_len=1048576` - Maximum input size (1MB)
- `-jobs=4` - Number of parallel workers
- `-timeout=60` - Timeout per input (seconds)
- `-dict=dwarf.dict` - Optional dictionary file
