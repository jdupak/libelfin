#!/bin/bash
#
# DWARF5 Test Runner for libelfin
#
# This script tests DWARF5 parsing functionality against test fixtures.
# It verifies that DWARF5 binaries can be parsed without crashing and
# optionally compares output against golden files.
#
# Usage:
#   ./run_dwarf5_tests.sh [--all] [--unit] [--integration] [--riscv]
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

die() {
    echo "FAIL: $@" >&2
    exit 1
}

EXAMPLES_DIR="${LIBELFIN_EXAMPLES_DIR:-../examples}"

# Parse arguments
RUN_UNIT=0
RUN_INTEGRATION=0
RUN_RISCV=0
RUN_LEGACY=1

while [ $# -gt 0 ]; do
    case "$1" in
        --all)
            RUN_UNIT=1
            RUN_INTEGRATION=1
            RUN_RISCV=1
            RUN_LEGACY=1
            ;;
        --unit)
            RUN_UNIT=1
            RUN_LEGACY=0
            ;;
        --integration)
            RUN_INTEGRATION=1
            RUN_LEGACY=0
            ;;
        --riscv)
            RUN_RISCV=1
            RUN_LEGACY=0
            ;;
        *)
            echo "Unknown option: $1"
            echo "Usage: $0 [--all] [--unit] [--integration] [--riscv]"
            exit 1
            ;;
    esac
    shift
done

# Build examples if needed
echo "Building examples..."
if [ -z "${LIBELFIN_EXAMPLES_DIR:-}" ]; then
    (cd "$EXAMPLES_DIR" && make --quiet) || die "failed to build examples"
elif [ ! -x "$EXAMPLES_DIR/dump-tree" ]; then
    die "CMake-built examples not found in $EXAMPLES_DIR"
fi

FAILED=0
PASSED=0

# Run unit tests if requested
if [ "$RUN_UNIT" -eq 1 ]; then
    echo ""
    echo "##############################"
    echo "# Running Unit Tests"
    echo "##############################"
    
    if [ -x "scripts/run_unit_tests.sh" ]; then
        if ./scripts/run_unit_tests.sh; then
            echo "Unit tests: PASS"
        else
            echo "Unit tests: FAIL"
            FAILED=$((FAILED + 1))
        fi
    else
        echo "Unit test script not found, running via make..."
        if make unit-tests; then
            echo "Unit tests: PASS"
        else
            echo "Unit tests: FAIL"
            FAILED=$((FAILED + 1))
        fi
    fi
fi

# Run integration tests if requested
if [ "$RUN_INTEGRATION" -eq 1 ]; then
    echo ""
    echo "##############################"
    echo "# Running Integration Tests"
    echo "##############################"
    
    if [ -x "scripts/run_integration_tests.sh" ]; then
        if ./scripts/run_integration_tests.sh; then
            echo "Integration tests: PASS"
        else
            echo "Integration tests: FAIL"
            FAILED=$((FAILED + 1))
        fi
    else
        echo "Integration test script not found, running via make..."
        if make integration-tests; then
            echo "Integration tests: PASS"
        else
            echo "Integration tests: FAIL"
            FAILED=$((FAILED + 1))
        fi
    fi
fi

# Run RISC-V tests if requested
if [ "$RUN_RISCV" -eq 1 ]; then
    echo ""
    echo "##############################"
    echo "# Running RISC-V Tests"
    echo "##############################"
    
    if [ -x "scripts/test_riscv_dwarf5.sh" ]; then
        if ./scripts/test_riscv_dwarf5.sh; then
            echo "RISC-V tests: PASS"
        else
            echo "RISC-V tests: FAIL"
            FAILED=$((FAILED + 1))
        fi
    fi
fi

# Run legacy fixture tests
if [ "$RUN_LEGACY" -eq 1 ]; then
    echo ""
    echo "##############################"
    echo "# Running Legacy Fixture Tests"
    echo "##############################"

# Test: Can we parse DWARF5 binaries without crashing?
echo ""
echo "=== DWARF5 Parsing Tests ==="

for fixture in fixtures/dwarf5/minimal-*; do
    [ -f "$fixture" ] || continue

    echo -n "  Testing $fixture: "

    # Test dump-tree
    if ! "$EXAMPLES_DIR/dump-tree" "$fixture" > /dev/null 2>&1; then
        echo "CRASH (dump-tree)"
        FAILED=$((FAILED + 1))
        continue
    fi

    # Test dump-lines
    if ! "$EXAMPLES_DIR/dump-lines" "$fixture" > /dev/null 2>&1; then
        echo "CRASH (dump-lines)"
        FAILED=$((FAILED + 1))
        continue
    fi

    # Test dump-syms
    if ! "$EXAMPLES_DIR/dump-syms" "$fixture" > /dev/null 2>&1; then
        echo "CRASH (dump-syms)"
        FAILED=$((FAILED + 1))
        continue
    fi

    echo "OK"
    PASSED=$((PASSED + 1))
done

# Test: Verify line table output is reasonable
echo ""
echo "=== DWARF5 Line Table Verification ==="

for fixture in fixtures/dwarf5/minimal-*; do
    [ -f "$fixture" ] || continue

    echo -n "  Verifying $fixture line table: "

    output=$("$EXAMPLES_DIR/dump-lines" "$fixture" 2>&1)

    # Check that we got some line entries (should contain file path and addresses)
    if echo "$output" | grep -q "minimal.c"; then
        echo "OK (found source file)"
        PASSED=$((PASSED + 1))
    else
        echo "FAIL (source file not found in output)"
        echo "    Output was: $output"
        FAILED=$((FAILED + 1))
    fi
done

# Test: Verify DIE tree output contains expected elements
echo ""
echo "=== DWARF5 DIE Tree Verification ==="

for fixture in fixtures/dwarf5/minimal-*; do
    [ -f "$fixture" ] || continue

    echo -n "  Verifying $fixture DIE tree: "

    output=$("$EXAMPLES_DIR/dump-tree" "$fixture" 2>&1)
    errors=""

    # Check for compile_unit
    if ! echo "$output" | grep -q "DW_TAG_compile_unit"; then
        errors="$errors compile_unit"
    fi

    # Check for subprogram (main function)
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
done

# Golden file comparison tests (if golden files exist)
if [ -d golden-dwarf5-gcc ] || [ -d golden-dwarf5-clang ]; then
    echo ""
    echo "=== DWARF5 Golden File Tests ==="

    for compiler in gcc clang; do
        golden_dir="golden-dwarf5-$compiler"
        fixture="fixtures/dwarf5/minimal-$compiler"

        [ -d "$golden_dir" ] || continue
        [ -f "$fixture" ] || continue

        for dump in tree lines syms; do
            golden_file="$golden_dir/$dump"
            [ -f "$golden_file" ] || continue

            echo -n "  dump-$dump $fixture vs golden: "

            if "$EXAMPLES_DIR/dump-$dump" "$fixture" 2>/dev/null | diff -q - "$golden_file" > /dev/null 2>&1; then
                echo "OK"
                PASSED=$((PASSED + 1))
            else
                echo "DIFF"
                FAILED=$((FAILED + 1))
            fi
        done
    done
fi

# Summary
echo ""
echo "=== Summary ==="
echo "Passed: $PASSED"
echo "Failed: $FAILED"

if [ "$FAILED" != "0" ]; then
    echo ""
    echo "$FAILED test(s) failed"
    exit 1
fi

echo ""
echo "All DWARF5 tests passed!"
exit 0

fi  # End of RUN_LEGACY block

# Final summary
echo ""
echo "==============================="
echo "DWARF5 Test Summary"
echo "==============================="

if [ "$FAILED" -ne 0 ]; then
    echo "Some tests failed"
    exit 1
fi

echo "All requested tests passed!"
exit 0
