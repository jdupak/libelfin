#!/bin/bash
#
# Generate DWARF5 Test Fixtures
#
# This script generates test fixture binaries with DWARF5 debug information
# using GCC, Clang, and optionally RISC-V cross-compilers.
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/.."

echo "=== DWARF5 Fixture Generation ==="
echo ""

# DWARF5 fixtures directory
DWARF5_DIR="fixtures/dwarf5"
RISCV_DIR="fixtures/riscv"

mkdir -p "$DWARF5_DIR"
mkdir -p "$RISCV_DIR"

# Check for compilers
check_compiler() {
    local cmd="$1"
    if command -v "$cmd" &> /dev/null; then
        echo "  Found: $cmd"
        return 0
    else
        echo "  Not found: $cmd"
        return 1
    fi
}

echo "Checking for compilers..."
echo ""

GCC_AVAILABLE=0
CLANG_AVAILABLE=0
RISCV32_AVAILABLE=0
RISCV64_AVAILABLE=0
RISCV64_LINUX_AVAILABLE=0

check_compiler "gcc" && GCC_AVAILABLE=1
check_compiler "clang" && CLANG_AVAILABLE=1
check_compiler "riscv32-unknown-elf-gcc" && RISCV32_AVAILABLE=1
check_compiler "riscv64-unknown-elf-gcc" && RISCV64_AVAILABLE=1
check_compiler "riscv64-linux-gnu-gcc" && RISCV64_LINUX_AVAILABLE=1

echo ""

# Generate DWARF5 fixtures
generate_dwarf5() {
    local src="$1"
    local base="$2"
    local gcc_opt="$3"
    local clang_opt="$4"
    
    if [ ! -f "$src" ]; then
        echo "  Source not found: $src"
        return
    fi
    
    echo "Generating DWARF5 fixtures for $base..."
    
    # GCC
    if [ "$GCC_AVAILABLE" -eq 1 ]; then
        echo "  GCC..."
        if gcc -gdwarf-5 "$gcc_opt" "$src" -o "$DWARF5_DIR/$base-gcc" 2>/dev/null; then
            echo "    Created: $DWARF5_DIR/$base-gcc"
        else
            echo "    Failed (GCC may not support -gdwarf-5)"
        fi
    fi
    
    # Clang
    if [ "$CLANG_AVAILABLE" -eq 1 ]; then
        echo "  Clang..."
        if clang -gdwarf-5 "$clang_opt" "$src" -o "$DWARF5_DIR/$base-clang" 2>/dev/null; then
            echo "    Created: $DWARF5_DIR/$base-clang"
        else
            echo "    Failed (Clang may not support -gdwarf-5)"
        fi
    fi
}

# Generate minimal fixtures
generate_dwarf5 "$DWARF5_DIR/minimal.c" "minimal" "-O0" "-O0"

# Generate comprehensive fixtures
generate_dwarf5 "$DWARF5_DIR/comprehensive.c" "comprehensive" "-O2" "-O1"

echo ""

# Generate RISC-V fixtures
generate_riscv() {
    local src="$RISCV_DIR/riscv_comprehensive.c"
    
    if [ ! -f "$src" ]; then
        echo "  RISC-V source not found: $src"
        return
    fi
    
    echo "Generating RISC-V fixtures..."
    
    # RV32
    if [ "$RISCV32_AVAILABLE" -eq 1 ]; then
        echo "  RV32..."
        if riscv32-unknown-elf-gcc -gdwarf-5 -O0 -march=rv32imac -mabi=ilp32 \
            -c "$src" -o "$RISCV_DIR/riscv32-comprehensive.o" 2>/dev/null; then
            echo "    Created: $RISCV_DIR/riscv32-comprehensive.o"
        else
            echo "    Failed"
        fi
    fi
    
    # RV64 bare-metal
    if [ "$RISCV64_AVAILABLE" -eq 1 ]; then
        echo "  RV64 (bare-metal)..."
        if riscv64-unknown-elf-gcc -gdwarf-5 -O0 -march=rv64gc -mabi=lp64d \
            -c "$src" -o "$RISCV_DIR/riscv64-comprehensive.o" 2>/dev/null; then
            echo "    Created: $RISCV_DIR/riscv64-comprehensive.o"
        else
            echo "    Failed"
        fi
    fi
    
    # RV64 Linux
    if [ "$RISCV64_LINUX_AVAILABLE" -eq 1 ]; then
        echo "  RV64 (Linux)..."
        if riscv64-linux-gnu-gcc -gdwarf-5 -O0 \
            -c "$src" -o "$RISCV_DIR/riscv64-linux-comprehensive.o" 2>/dev/null; then
            echo "    Created: $RISCV_DIR/riscv64-linux-comprehensive.o"
        else
            echo "    Failed"
        fi
    fi
}

generate_riscv

echo ""
echo "=== Fixture Generation Complete ==="
echo ""

# Verify fixtures
echo "Verifying generated fixtures..."
echo ""

verify_dwarf5() {
    local file="$1"
    
    if [ ! -f "$file" ]; then
        return
    fi
    
    echo -n "  $file: "
    
    # Check DWARF version using readelf
    if command -v readelf &> /dev/null; then
        version=$(readelf --debug-dump=info "$file" 2>/dev/null | grep -m1 "Version:" | awk '{print $2}')
        if [ "$version" = "5" ]; then
            echo "OK (DWARF version $version)"
        else
            echo "WARNING (DWARF version $version, expected 5)"
        fi
    else
        echo "OK (cannot verify version - readelf not available)"
    fi
}

for file in "$DWARF5_DIR"/*-gcc "$DWARF5_DIR"/*-clang; do
    verify_dwarf5 "$file"
done

for file in "$RISCV_DIR"/*.o; do
    verify_dwarf5 "$file"
done

echo ""
echo "Done."
