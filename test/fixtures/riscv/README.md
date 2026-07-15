# RISC-V Test Fixtures

This directory contains RISC-V specific test fixtures for DWARF5 testing.
These are used to verify that libelfin correctly parses debug information
from RISC-V binaries, which is critical for QtRvSim integration.

## Source Files

- `riscv_comprehensive.c` - Comprehensive test source with various C constructs

## Pre-built Fixtures

| File | Toolchain | Description |
|------|-----------|-------------|
| `riscv64-comprehensive.o` | riscv64-linux-gnu-gcc | RV64GC Linux object file |

**Note:** 32-bit RISC-V fixtures require `riscv32-unknown-elf-gcc` which is not
commonly available in package managers. Use 64-bit fixtures for most testing.

## Generation Commands

### RV64 (Linux) - Recommended
```bash
riscv64-linux-gnu-gcc -gdwarf-5 -O0 \
    -c riscv_comprehensive.c -o riscv64-comprehensive.o
```

### RV32 (bare-metal) - Optional
```bash
riscv32-unknown-elf-gcc -gdwarf-5 -O0 -march=rv32imac -mabi=ilp32 \
    -c riscv_comprehensive.c -o riscv32-comprehensive.o
```

### RV64 (bare-metal) - Optional
```bash
riscv64-unknown-elf-gcc -gdwarf-5 -O0 -march=rv64gc -mabi=lp64d \
    -c riscv_comprehensive.c -o riscv64-comprehensive.o
```

## Verification

Check DWARF version:
```bash
readelf --debug-dump=info riscv32-comprehensive.o | head -20
# Should show: Version: 5
```

Check architecture:
```bash
file riscv32-comprehensive.o
# Should show: ELF 32-bit LSB relocatable, UCB RISC-V
```

## Required Toolchains

Install RISC-V toolchains:

### Ubuntu/Debian
```bash
sudo apt-get install gcc-riscv64-unknown-elf gcc-riscv64-linux-gnu
```

### macOS (Homebrew)
```bash
brew tap riscv-software-src/riscv
brew install riscv-tools
```

### From source
See: https://github.com/riscv-collab/riscv-gnu-toolchain

## Verification Checklist

After parsing these fixtures, verify:

- [ ] DIE tree contains `DW_TAG_compile_unit`
- [ ] DIE tree contains `DW_TAG_subprogram` for each function
- [ ] DIE tree contains `DW_TAG_variable` for globals
- [ ] Line table contains source file path
- [ ] Line table addresses are valid
- [ ] Function names resolve correctly via `DW_AT_name`
- [ ] Type information present for structs
