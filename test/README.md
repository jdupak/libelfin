# libelfin Test Suite

This directory contains the comprehensive test suite for libelfin, including DWARF5 support testing.

## Directory Structure

```
test/
├── README.md                 # This file
├── CMakeLists.txt            # CMake build configuration
├── Makefile                  # Legacy Make build (standalone)
├── test.sh                   # Original test script
├── run_dwarf5_tests.sh       # DWARF5 comprehensive test runner
│
├── fixtures/                 # Test input files
│   ├── dwarf5/               # DWARF5 specific fixtures
│   │   ├── README.md
│   │   ├── minimal.c         # Minimal test source
│   │   └── comprehensive.c   # Comprehensive test source
│   └── riscv/                # RISC-V specific fixtures
│       ├── README.md
│       └── riscv_comprehensive.c
│
├── unit/                     # Unit tests
│   ├── test_cursor.cc        # Cursor/skip_form tests (TC-001, TC-002)
│   ├── test_value.cc         # Value reading tests (TC-005, TC-006, TC-007)
│   ├── test_abbrev.cc        # Abbreviation parsing tests
│   ├── test_rangelist.cc     # DWARF5 range-list decoding
│   └── test_line_table.cc    # Line table tests (TC-004)
│
├── integration/              # Integration tests
│   ├── test_dwarf5_parsing.cc    # Full DWARF5 parsing (TC-008, TC-009, TC-010)
│   └── test_cross_version.cc     # Cross-version compatibility (TC-011, TC-012)
│
├── scripts/                  # Test automation scripts
│   ├── generate_fixtures.sh      # Generate test binaries
│   ├── run_unit_tests.sh         # Run unit tests
│   ├── run_integration_tests.sh  # Run integration tests
│   └── test_riscv_dwarf5.sh      # RISC-V specific tests
│
└── fuzz/                     # Fuzzing infrastructure
    ├── fuzz_dwarf5.cc        # libFuzzer harness
    └── corpus/               # Fuzzing corpus
        └── README.md
```

## Quick Start

### CMake Build (Recommended)

The tests integrate with the libelfin CMake build system:

```bash
# Configure with tests enabled
cd /path/to/libelfin
mkdir build && cd build
cmake .. -DBUILD_TESTING=ON

# Build
cmake --build . -j$(nproc)

# Run tests
ctest --output-on-failure

# Run only unit tests
ctest -L unit --output-on-failure

# Run only integration tests
ctest -L integration --output-on-failure

# Run all DWARF5 tests
ctest -L dwarf5 --output-on-failure
```

### CMake Options

| Option | Default | Description |
|--------|---------|-------------|
| `BUILD_TESTING` | ON | Enable test building |
| `BUILD_EXAMPLES` | OFF | Build example programs |
| `BUILD_FUZZER` | OFF | Build fuzzing harness (requires clang) |

### Standalone Build (Legacy)

```bash
cd test
./run_dwarf5_tests.sh
```

Or manually:

```bash
cd test
make all
```

## Test Categories

### Unit Tests

Unit tests verify individual components in isolation:

| Test File | Test IDs | Description |
|-----------|----------|-------------|
| `test_cursor.cc` | TC-001, TC-002 | DWARF5 form skipping, 3-byte values |
| `test_value.cc` | TC-005, TC-006, TC-007 | strx*/addrx*/implicit_const forms |
| `test_abbrev.cc` | - | Abbreviation parsing with DWARF5 |
| `test_rangelist.cc` | - | `.debug_rnglists` direct and indexed entries |
| `test_line_table.cc` | TC-004 | Line table v5 format parsing |

### Integration Tests

Integration tests verify end-to-end functionality:

| Test File | Test IDs | Description |
|-----------|----------|-------------|
| `test_dwarf5_parsing.cc` | TC-008, TC-009, TC-010 | GCC/Clang/RISC-V output parsing |
| `test_cross_version.cc` | TC-011, TC-012 | Version compatibility, edge cases |

### Fuzz Testing

Fuzz tests find edge cases and crashes:

```bash
# Build fuzz target
make fuzz

# Run fuzzer (requires clang with libFuzzer)
./fuzz/fuzz_dwarf5 fuzz/corpus/ -max_total_time=300
```

## Test Fixtures

### Generating Fixtures

```bash
./scripts/generate_fixtures.sh
```

This creates:
- `fixtures/dwarf5/minimal-gcc` - GCC compiled minimal DWARF5
- `fixtures/dwarf5/minimal-clang` - Clang compiled minimal DWARF5
- `fixtures/dwarf5/comprehensive-gcc` - GCC compiled comprehensive DWARF5
- `fixtures/dwarf5/comprehensive-clang` - Clang compiled comprehensive DWARF5
- `fixtures/riscv/riscv-dwarf5-gcc` - RISC-V cross-compiled DWARF5

### Requirements

- GCC 10+ (for `-gdwarf-5` support)
- Clang 12+ (for `-gdwarf-5` support)
- riscv64-linux-gnu-gcc (for RISC-V fixtures)

## Test Plan Coverage

The DWARF5 test cases are organized as follows:

| ID | Description | Test File(s) |
|----|-------------|--------------|
| TC-001 | skip_form DWARF5 forms | test_cursor.cc |
| TC-002 | 3-byte value reading | test_cursor.cc |
| TC-003 | *(Deprecated)* | - |
| TC-004 | Line Table v5 | test_line_table.cc |
| TC-005 | strx* forms | test_value.cc |
| TC-006 | addrx* forms | test_value.cc |
| TC-007 | implicit_const | test_value.cc, test_abbrev.cc |
| TC-008 | GCC DWARF5 output | test_dwarf5_parsing.cc |
| TC-009 | Clang DWARF5 output | test_dwarf5_parsing.cc |
| TC-010 | RISC-V DWARF5 | test_dwarf5_parsing.cc |
| TC-011 | Cross-version | test_cross_version.cc |
| TC-012 | Edge cases | test_cross_version.cc |

## DWARF5 Features Tested

### New Forms

- `DW_FORM_strx[1-4]` - Indexed string forms
- `DW_FORM_addrx[1-4]` - Indexed address forms
- `DW_FORM_data16` - 16-byte constant
- `DW_FORM_implicit_const` - Implicit constant in abbrev
- `DW_FORM_line_strp` - Line string pointer
- `DW_FORM_loclistx` - Location list index
- `DW_FORM_rnglistx` - Range list index

### New Sections

- `.debug_str_offsets` - String offset table
- `.debug_addr` - Address table
- `.debug_line_str` - Line table strings
- `.debug_loclists` - DWARF5 location lists
- `.debug_rnglists` - DWARF5 range lists

### Compilation Unit Header

- DW_UT_compile unit headers
- Updated header format

### Line Table

- DWARF5 header format
- DW_LNCT entries for directory/file tables
- MD5 checksums support

## Known Limitations

- DWARF5 type, skeleton, split-compile, and split-type unit headers are not decoded.
- Supplementary object files and split DWARF (`.dwo`) are not supported.
- `.debug_loclists` offsets are recognized, but location-list iteration is not exposed by the public API.

## CI/CD Integration

Tests run automatically via GitHub Actions on:
- Push to main/master/develop
- Pull requests
- Manual trigger

See `.github/workflows/dwarf5-tests.yml` for configuration.

### CI Matrix

| OS | GCC | Clang | RISC-V |
|----|-----|-------|--------|
| Ubuntu 22.04 | ✓ | ✓ | ✓ |
| Ubuntu 24.04 | ✓ | ✓ | ✓ |

## Troubleshooting

### Missing Compilers

```bash
# Install GCC 10+
sudo apt install gcc-10

# Install Clang 12+
sudo apt install clang-12

# Install RISC-V cross-compiler
sudo apt install gcc-riscv64-linux-gnu
```

### Build Failures

```bash
# Ensure libelfin is built first
cd .. && make

# Then build tests
cd test && make clean all-tests
```

### Test Failures

Check DWARF version:
```bash
readelf --debug-dump=info <binary> | grep Version
```

Dump DWARF info:
```bash
readelf -wi <binary>       # Full DWARF info
objdump -W <binary>        # Alternative dump
llvm-dwarfdump <binary>    # LLVM tool
```

## Contributing

When adding new tests:

1. Place unit tests in `unit/`
2. Place integration tests in `integration/`
3. Update this README
4. Add appropriate test cases to Makefile
5. Consider adding fuzz corpus seeds
