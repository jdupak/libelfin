# DWARF5 Test Makefile
#
# This Makefile builds and runs all DWARF5 tests for libelfin.
#

CXX = g++
CXXFLAGS = -g -O2 -std=c++14 -Wall -Werror
CPPFLAGS = -I..

# Library paths
DWARF_LIB = ../dwarf/libdwarf++.a
ELF_LIB = ../elf/libelf++.a
LIBS = $(DWARF_LIB) $(ELF_LIB)

# Unit tests
UNIT_SRCS = $(wildcard unit/*.cc)
UNIT_BINS = $(UNIT_SRCS:.cc=)

# Integration tests
INT_SRCS = $(wildcard integration/*.cc)
INT_BINS = $(INT_SRCS:.cc=)

# All test binaries
ALL_BINS = $(UNIT_BINS) $(INT_BINS)

.PHONY: all clean unit-tests integration-tests dwarf5-tests \
        fixtures riscv-tests fuzz-build help

# Default target
all: dwarf5-tests

# Build libraries if needed
$(DWARF_LIB):
	$(MAKE) -C ../dwarf

$(ELF_LIB):
	$(MAKE) -C ../elf

# Build unit test binaries
unit/%: unit/%.cc $(LIBS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@ $(LIBS)

# Build integration test binaries
integration/%: integration/%.cc $(LIBS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@ $(LIBS)

# Run unit tests
unit-tests: $(UNIT_BINS)
	@echo "=== Running Unit Tests ==="
	@failed=0; \
	for test in $(UNIT_BINS); do \
		echo ""; \
		echo "--- $$test ---"; \
		if ./$$test; then \
			echo "PASS"; \
		else \
			echo "FAIL"; \
			failed=$$((failed + 1)); \
		fi; \
	done; \
	echo ""; \
	if [ $$failed -ne 0 ]; then \
		echo "$$failed unit test(s) failed"; \
		exit 1; \
	fi; \
	echo "All unit tests passed!"

# Run integration tests
integration-tests: $(INT_BINS)
	@echo "=== Running Integration Tests ==="
	@failed=0; \
	for test in $(INT_BINS); do \
		echo ""; \
		echo "--- $$test ---"; \
		if ./$$test; then \
			echo "PASS"; \
		else \
			echo "FAIL"; \
			failed=$$((failed + 1)); \
		fi; \
	done; \
	echo ""; \
	if [ $$failed -ne 0 ]; then \
		echo "$$failed integration test(s) failed"; \
		exit 1; \
	fi; \
	echo "All integration tests passed!"

# Generate test fixtures
fixtures:
	@chmod +x scripts/generate_fixtures.sh
	./scripts/generate_fixtures.sh

# Run RISC-V tests
riscv-tests:
	@chmod +x scripts/test_riscv_dwarf5.sh
	./scripts/test_riscv_dwarf5.sh

# Run all DWARF5 tests
dwarf5-tests: unit-tests integration-tests
	@echo ""
	@echo "=== Running Legacy DWARF5 Tests ==="
	./run_dwarf5_tests.sh

# Build fuzzer (requires clang with libFuzzer)
fuzz-build:
	@echo "Building fuzzer..."
	@if command -v clang++ > /dev/null 2>&1; then \
		cd fuzz && clang++ -fsanitize=fuzzer,address -g \
			-DFUZZING_BUILD_MODE_UNSAFE_FOR_PRODUCTION \
			-I../../ \
			fuzz_dwarf5.cc \
			-o fuzz_dwarf5 \
			../../dwarf/libdwarf++.a \
			../../elf/libelf++.a; \
		echo "Fuzzer built: fuzz/fuzz_dwarf5"; \
	else \
		echo "clang++ not found, skipping fuzzer build"; \
	fi

# Clean build artifacts
clean:
	rm -f $(UNIT_BINS) $(INT_BINS)
	rm -f unit/*.o integration/*.o
	rm -f fuzz/fuzz_dwarf5

# Help
help:
	@echo "DWARF5 Test Targets:"
	@echo "  make all             - Run all DWARF5 tests"
	@echo "  make unit-tests      - Build and run unit tests"
	@echo "  make integration-tests - Build and run integration tests"
	@echo "  make dwarf5-tests    - Run all tests including legacy"
	@echo "  make fixtures        - Generate test fixtures"
	@echo "  make riscv-tests     - Run RISC-V specific tests"
	@echo "  make fuzz-build      - Build fuzzing harness"
	@echo "  make clean           - Clean build artifacts"
