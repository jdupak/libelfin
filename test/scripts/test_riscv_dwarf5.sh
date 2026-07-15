#!/bin/bash
#
# Test RISC-V DWARF5 Fixtures
#
# This script tests DWARF5 parsing with RISC-V cross-compiled binaries.
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$SCRIPT_DIR/.."
cd "$TEST_DIR"
EXAMPLES_DIR="${LIBELFIN_EXAMPLES_DIR:-../examples}"

echo "=== RISC-V DWARF5 Tests ==="
echo ""

# Build examples if needed
echo "Building examples..."
if [ -z "${LIBELFIN_EXAMPLES_DIR:-}" ]; then
    (cd "$EXAMPLES_DIR" && make --quiet) || {
        echo "Failed to build examples"
        exit 1
    }
elif [ ! -x "$EXAMPLES_DIR/dump-tree" ]; then
    echo "CMake-built examples not found in $EXAMPLES_DIR"
    exit 1
fi

FAILED=0
PASSED=0

RISCV_DIR="fixtures/riscv"

# Check if RISC-V fixtures exist
if [ ! -d "$RISCV_DIR" ]; then
    echo "RISC-V fixtures directory not found: $RISCV_DIR"
    echo "Run scripts/generate_fixtures.sh first"
    exit 1
fi

# Test each RISC-V fixture
test_fixture() {
    local fixture="$1"
    local name=$(basename "$fixture")
    
    echo ""
    echo "--- Testing $name ---"
    
    if [ ! -f "$fixture" ]; then
        echo "  SKIP (fixture not found)"
        return
    fi
    
    # Test dump-tree
    echo -n "  dump-tree: "
    if "$EXAMPLES_DIR/dump-tree" "$fixture" > /dev/null 2>&1; then
        echo "OK"
    else
        echo "FAIL"
        FAILED=$((FAILED + 1))
        return
    fi
    
    # Test dump-lines
    echo -n "  dump-lines: "
    if "$EXAMPLES_DIR/dump-lines" "$fixture" > /dev/null 2>&1; then
        echo "OK"
    else
        echo "FAIL"
        FAILED=$((FAILED + 1))
        return
    fi
    
    # Test dump-syms
    echo -n "  dump-syms: "
    if "$EXAMPLES_DIR/dump-syms" "$fixture" > /dev/null 2>&1; then
        echo "OK"
    else
        echo "FAIL"
        FAILED=$((FAILED + 1))
        return
    fi
    
    # Verify content
    echo -n "  Content verification: "
    
    local output=$("$EXAMPLES_DIR/dump-tree" "$fixture" 2>&1)
    local errors=""
    
    # Check for compile_unit
    if ! echo "$output" | grep -q "DW_TAG_compile_unit"; then
        errors="$errors compile_unit"
    fi
    
    # Check for subprogram (functions)
    if ! echo "$output" | grep -q "DW_TAG_subprogram"; then
        errors="$errors subprogram"
    fi
    
    # Check for DW_AT_name
    if ! echo "$output" | grep -q "DW_AT_name"; then
        errors="$errors DW_AT_name"
    fi
    
    if [ -z "$errors" ]; then
        echo "OK"
        PASSED=$((PASSED + 1))
    else
        echo "FAIL (missing:$errors)"
        FAILED=$((FAILED + 1))
    fi
}

# Test RV32 fixture
test_fixture "$RISCV_DIR/riscv32-comprehensive.o"

# Test RV64 bare-metal fixture
test_fixture "$RISCV_DIR/riscv64-comprehensive.o"

# Test RV64 Linux fixture
test_fixture "$RISCV_DIR/riscv64-linux-comprehensive.o"

# Check line table content
echo ""
echo "=== Line Table Verification ==="

for fixture in "$RISCV_DIR"/*.o; do
    [ -f "$fixture" ] || continue
    
    name=$(basename "$fixture")
    echo -n "  $name: "
    
    output=$("$EXAMPLES_DIR/dump-lines" "$fixture" 2>&1)
    
    if echo "$output" | grep -q "riscv_comprehensive.c"; then
        echo "OK (found source file)"
    else
        echo "WARNING (source file not found)"
    fi
done

# Summary
echo ""
echo "=== RISC-V Test Summary ==="
echo "Passed: $PASSED"
echo "Failed: $FAILED"

if [ "$FAILED" -ne 0 ]; then
    echo ""
    echo "$FAILED RISC-V test(s) failed"
    exit 1
fi

echo ""
echo "All RISC-V tests passed!"
exit 0
