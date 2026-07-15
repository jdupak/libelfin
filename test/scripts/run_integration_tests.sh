#!/bin/bash
#
# Run DWARF5 Integration Tests
#
# This script builds and runs the integration tests for DWARF5 functionality.
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$SCRIPT_DIR/.."
cd "$TEST_DIR"

echo "=== DWARF5 Integration Tests ==="
echo ""

# Build the library first
echo "Building library..."
(cd .. && make --quiet) || {
    echo "Failed to build library"
    exit 1
}

# Build integration tests
echo "Building integration tests..."

INT_DIR="integration"
CXXFLAGS="-g -O2 -std=c++14 -Wall -I.."
LIBS="../dwarf/libdwarf++.a ../elf/libelf++.a"

mkdir -p "$INT_DIR"

FAILED=0
PASSED=0

build_and_run() {
    local src="$1"
    local name=$(basename "$src" .cc)
    local bin="$INT_DIR/$name"
    
    echo ""
    echo "--- $name ---"
    
    # Build
    if ! g++ $CXXFLAGS "$src" -o "$bin" $LIBS 2>&1; then
        echo "BUILD FAILED: $name"
        FAILED=$((FAILED + 1))
        return
    fi
    
    # Run
    if ! (cd "$TEST_DIR" && "./$bin"); then
        echo "TEST FAILED: $name"
        FAILED=$((FAILED + 1))
        return
    fi
    
    PASSED=$((PASSED + 1))
}

# Run each integration test
for src in integration/*.cc; do
    [ -f "$src" ] || continue
    build_and_run "$src"
done

echo ""
echo "=== Integration Test Summary ==="
echo "Passed: $PASSED"
echo "Failed: $FAILED"

if [ "$FAILED" -ne 0 ]; then
    echo ""
    echo "$FAILED integration test(s) failed"
    exit 1
fi

echo ""
echo "All integration tests passed!"
exit 0
