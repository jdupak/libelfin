# DWARF5 Tests CMake Configuration
#
# This file integrates DWARF5 tests with the libelfin CMake build system.
# Tests can be run with: cmake --build . --target test
# Or: ctest --output-on-failure
#

cmake_minimum_required(VERSION 3.14)

# Enable testing
include(CTest)

# Common test settings
set(TEST_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(TEST_FIXTURE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/fixtures)

# Helper function to create a test executable
function(add_libelfin_test TEST_NAME TEST_SOURCE)
    add_executable(${TEST_NAME} ${TEST_SOURCE})
    target_include_directories(${TEST_NAME} PRIVATE ${TEST_INCLUDE_DIR})
    target_link_libraries(${TEST_NAME} PRIVATE dwarf++ elf++)
    target_compile_options(${TEST_NAME} PRIVATE -Wall -Wextra)
    
    # Set working directory to test folder for fixture access
    add_test(
        NAME ${TEST_NAME}
        COMMAND ${TEST_NAME}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
    
    # Set test properties
    set_tests_properties(${TEST_NAME} PROPERTIES
        TIMEOUT 60
        LABELS "dwarf5"
    )
endfunction()

# =============================================================================
# Unit Tests
# =============================================================================

add_libelfin_test(test_cursor unit/test_cursor.cc)
set_tests_properties(test_cursor PROPERTIES LABELS "dwarf5;unit")

add_libelfin_test(test_abbrev unit/test_abbrev.cc)
set_tests_properties(test_abbrev PROPERTIES LABELS "dwarf5;unit")

add_libelfin_test(test_line_table unit/test_line_table.cc)
set_tests_properties(test_line_table PROPERTIES LABELS "dwarf5;unit")

add_libelfin_test(test_value unit/test_value.cc)
set_tests_properties(test_value PROPERTIES LABELS "dwarf5;unit")

add_libelfin_test(test_rangelist unit/test_rangelist.cc)
set_tests_properties(test_rangelist PROPERTIES LABELS "dwarf5;unit")

# =============================================================================
# Integration Tests
# =============================================================================

add_libelfin_test(test_dwarf5_parsing integration/test_dwarf5_parsing.cc)
set_tests_properties(test_dwarf5_parsing PROPERTIES LABELS "dwarf5;integration")

add_libelfin_test(test_cross_version integration/test_cross_version.cc)
set_tests_properties(test_cross_version PROPERTIES LABELS "dwarf5;integration")

# =============================================================================
# Legacy Shell-based Tests
# =============================================================================

if(BUILD_EXAMPLES)
    add_test(
        NAME dwarf5_legacy_tests
        COMMAND ${CMAKE_COMMAND} -E env
            LIBELFIN_EXAMPLES_DIR=$<TARGET_FILE_DIR:dump-tree>
            ${CMAKE_CURRENT_SOURCE_DIR}/run_dwarf5_tests.sh
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
    set_tests_properties(dwarf5_legacy_tests PROPERTIES
        LABELS "dwarf5;legacy"
        TIMEOUT 120
        DEPENDS "test_cursor;test_abbrev;test_line_table;test_value;test_rangelist"
    )
endif()

# =============================================================================
# Fuzzing Target (optional, requires clang)
# =============================================================================

option(BUILD_FUZZER "Build DWARF5 fuzzing harness (requires clang with libFuzzer)" OFF)

if(BUILD_FUZZER)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_executable(fuzz_dwarf5 fuzz/fuzz_dwarf5.cc)
        target_include_directories(fuzz_dwarf5 PRIVATE ${TEST_INCLUDE_DIR})
        target_link_libraries(fuzz_dwarf5 PRIVATE dwarf++ elf++)
        target_compile_options(fuzz_dwarf5 PRIVATE
            -fsanitize=fuzzer,address
            -DFUZZING_BUILD_MODE_UNSAFE_FOR_PRODUCTION
        )
        target_link_options(fuzz_dwarf5 PRIVATE -fsanitize=fuzzer,address)
        
        # Don't add fuzzer to CTest - it's meant to be run manually
        set_target_properties(fuzz_dwarf5 PROPERTIES
            EXCLUDE_FROM_ALL FALSE
            RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/fuzz
        )
    else()
        message(WARNING "BUILD_FUZZER requires Clang compiler with libFuzzer support")
    endif()
endif()

# =============================================================================
# Custom Targets
# =============================================================================

# Target to run only unit tests
add_custom_target(unit-tests
    COMMAND ${CMAKE_CTEST_COMMAND} -L unit --output-on-failure
    DEPENDS test_cursor test_abbrev test_line_table test_value test_rangelist
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Running unit tests..."
)

# Target to run only integration tests
add_custom_target(integration-tests
    COMMAND ${CMAKE_CTEST_COMMAND} -L integration --output-on-failure
    DEPENDS test_dwarf5_parsing test_cross_version
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Running integration tests..."
)

# Target to run all DWARF5 tests
set(DWARF5_TEST_DEPENDS
    test_cursor test_abbrev test_line_table test_value test_rangelist
    test_dwarf5_parsing test_cross_version
)
if(BUILD_EXAMPLES)
    list(APPEND DWARF5_TEST_DEPENDS
        dump-lines dump-sections dump-segments dump-syms dump-tree find-pc
    )
endif()

add_custom_target(dwarf5-tests
    COMMAND ${CMAKE_CTEST_COMMAND} -L dwarf5 --output-on-failure
    DEPENDS ${DWARF5_TEST_DEPENDS}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Running all DWARF5 tests..."
)

# =============================================================================
# Fixture Generation Target
# =============================================================================

add_custom_target(generate-fixtures
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_fixtures.sh
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating test fixtures..."
)

# =============================================================================
# Installation (optional)
# =============================================================================

# Install test fixtures for downstream use
install(
    DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/
    DESTINATION share/libelfin/test/fixtures
    COMPONENT test-fixtures
    OPTIONAL
)
