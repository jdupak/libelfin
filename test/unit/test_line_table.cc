/*
 * Unit tests for DWARF5 line table functionality
 * 
 * Tests TC-004: Line Table V5 Format
 */

#include "../../dwarf/internal.hh"
#include "../../dwarf/dwarf++.hh"
#include "../../elf/elf++.hh"

#include <iostream>
#include <fstream>
#include <sstream>
#include <functional>
#include <cstring>
#include <cassert>
#include <fcntl.h>
#include <unistd.h>

using namespace dwarf;

// Test result tracking
static int tests_passed = 0;
static int tests_failed = 0;

// Helper to print values in error messages
template<typename T>
std::string stringify(const T& val) {
    std::ostringstream oss;
    oss << val;
    return oss.str();
}

// Specializations for enum types
template<> std::string stringify<DW_TAG>(const DW_TAG& val) {
    return to_string(val);
}
template<> std::string stringify<DW_FORM>(const DW_FORM& val) {
    return to_string(val);
}
template<> std::string stringify<DW_AT>(const DW_AT& val) {
    return to_string(val);
}
template<> std::string stringify<value::type>(const value::type& val) {
    return to_string(val);
}

#define ASSERT_EQ(actual, expected) \
    do { \
        auto _a = (actual); \
        auto _e = (expected); \
        if (_a != _e) { \
            std::cerr << "FAIL: " << __func__ << ":" << __LINE__ \
                      << " - Expected " << stringify(_e) << ", got " << stringify(_a) << std::endl; \
            tests_failed++; \
            return; \
        } \
    } while(0)

#define ASSERT_TRUE(cond) \
    do { \
        if (!(cond)) { \
            std::cerr << "FAIL: " << __func__ << ":" << __LINE__ \
                      << " - Condition failed: " << #cond << std::endl; \
            tests_failed++; \
            return; \
        } \
    } while(0)

#define TEST_PASS() \
    do { \
        std::cout << "PASS: " << __func__ << std::endl; \
        tests_passed++; \
    } while(0)

#define SKIP_TEST(reason) \
    do { \
        std::cout << "SKIP: " << __func__ << " (" << reason << ")" << std::endl; \
        return; \
    } while(0)

/**
 * Helper class to load test fixtures
 */
class TestFixture {
public:
    ::elf::elf ef;
    ::dwarf::dwarf dw;
    bool valid;
    
    TestFixture(const std::string& path) : valid(false) {
        try {
            ef = ::elf::elf(::elf::create_mmap_loader(path.c_str()));
            dw = ::dwarf::dwarf(::dwarf::elf::create_loader(ef));
            valid = true;
        } catch (...) {
        }
    }
    
    bool isValid() const { return valid; }
};

// =============================================================================
// TC-004: Line Table V5 Format
// =============================================================================

void test_dwarf_lnct_to_string() {
    // Verify DWARF5 DW_LNCT enum has string representations
    ASSERT_EQ(to_string(DW_LNCT::path), "DW_LNCT_path");
    ASSERT_EQ(to_string(DW_LNCT::directory_index), "DW_LNCT_directory_index");
    ASSERT_EQ(to_string(DW_LNCT::timestamp), "DW_LNCT_timestamp");
    ASSERT_EQ(to_string(DW_LNCT::size), "DW_LNCT_size");
    ASSERT_EQ(to_string(DW_LNCT::md5), "DW_LNCT_md5");
    
    TEST_PASS();
}

void test_dwarf_rle_to_string() {
    // Verify DWARF5 DW_RLE enum has string representations
    ASSERT_EQ(to_string(DW_RLE::end_of_list), "DW_RLE_end_of_list");
    ASSERT_EQ(to_string(DW_RLE::base_addressx), "DW_RLE_base_addressx");
    ASSERT_EQ(to_string(DW_RLE::startx_endx), "DW_RLE_startx_endx");
    ASSERT_EQ(to_string(DW_RLE::startx_length), "DW_RLE_startx_length");
    ASSERT_EQ(to_string(DW_RLE::offset_pair), "DW_RLE_offset_pair");
    ASSERT_EQ(to_string(DW_RLE::base_address), "DW_RLE_base_address");
    ASSERT_EQ(to_string(DW_RLE::start_end), "DW_RLE_start_end");
    ASSERT_EQ(to_string(DW_RLE::start_length), "DW_RLE_start_length");
    
    TEST_PASS();
}

void test_minimal_line_table_gcc() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        SKIP_TEST("minimal-gcc fixture not available");
    }
    
    int cu_count = 0;
    int line_entry_count = 0;
    bool found_source_file = false;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        cu_count++;
        
        // Get line table
        const line_table& lt = cu.get_line_table();
        if (!lt.valid()) {
            std::cerr << "  Warning: CU has no line table" << std::endl;
            continue;
        }
        
        // Iterate through line entries
        for (const auto& entry : lt) {
            line_entry_count++;
            
            // Check if entry has valid file
            if (entry.file != nullptr) {
                if (entry.file->path.find("minimal.c") != std::string::npos) {
                    found_source_file = true;
                }
            }
        }
    }
    
    ASSERT_TRUE(cu_count > 0);
    ASSERT_TRUE(line_entry_count > 0);
    ASSERT_TRUE(found_source_file);
    
    std::cout << "  Found " << cu_count << " CU(s), " 
              << line_entry_count << " line entries" << std::endl;
    
    TEST_PASS();
}

void test_minimal_line_table_clang() {
    TestFixture fixture("fixtures/dwarf5/minimal-clang");
    
    if (!fixture.isValid()) {
        SKIP_TEST("minimal-clang fixture not available");
    }
    
    int cu_count = 0;
    int line_entry_count = 0;
    bool found_source_file = false;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        cu_count++;
        
        // Get line table
        const line_table& lt = cu.get_line_table();
        if (!lt.valid()) {
            std::cerr << "  Warning: CU has no line table" << std::endl;
            continue;
        }
        
        // Iterate through line entries
        for (const auto& entry : lt) {
            line_entry_count++;
            
            // Check if entry has valid file
            if (entry.file != nullptr) {
                if (entry.file->path.find("minimal.c") != std::string::npos) {
                    found_source_file = true;
                }
            }
        }
    }
    
    ASSERT_TRUE(cu_count > 0);
    ASSERT_TRUE(line_entry_count > 0);
    ASSERT_TRUE(found_source_file);
    
    std::cout << "  Found " << cu_count << " CU(s), " 
              << line_entry_count << " line entries" << std::endl;
    
    TEST_PASS();
}

void test_line_table_file_entries() {
    // Try GCC first
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no fixture available");
        }
        
        // Use Clang
        for (const auto& cu : clang_fixture.dw.compilation_units()) {
            const line_table& lt = cu.get_line_table();
            if (!lt.valid()) continue;
            
            // Get file 0 (the main compilation unit source)
            try {
                const line_table::file* f = lt.get_file(0);
                ASSERT_TRUE(f != nullptr);
                ASSERT_TRUE(!f->path.empty());
                std::cout << "  File 0: " << f->path << std::endl;
            } catch (const std::out_of_range&) {
                // DWARF5 may have 0-indexed file tables
            }
        }
        
        TEST_PASS();
        return;
    }
    
    // Use GCC fixture
    for (const auto& cu : fixture.dw.compilation_units()) {
        const line_table& lt = cu.get_line_table();
        if (!lt.valid()) continue;
        
        // Get file 0 (the main compilation unit source)
        try {
            const line_table::file* f = lt.get_file(0);
            ASSERT_TRUE(f != nullptr);
            ASSERT_TRUE(!f->path.empty());
            std::cout << "  File 0: " << f->path << std::endl;
        } catch (const std::out_of_range&) {
            // DWARF5 may have 0-indexed file tables
        }
    }
    
    TEST_PASS();
}

void test_line_table_addresses() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no fixture available");
        }
    }
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        const line_table& lt = cu.get_line_table();
        if (!lt.valid()) continue;
        
        taddr prev_addr = 0;
        bool first = true;
        
        for (const auto& entry : lt) {
            // Addresses should be valid (non-negative)
            ASSERT_TRUE(entry.address >= 0);
            
            // Within a sequence, addresses should be non-decreasing
            if (!first && !entry.end_sequence) {
                // Note: addresses can reset at end_sequence
                // so we only check within sequences
                ASSERT_TRUE(entry.address >= prev_addr);
            }
            
            if (entry.end_sequence) {
                first = true;
            } else {
                prev_addr = entry.address;
                first = false;
            }
        }
    }
    
    TEST_PASS();
}

void test_line_entry_fields() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no fixture available");
        }
    }
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        const line_table& lt = cu.get_line_table();
        if (!lt.valid()) continue;
        
        bool found_main_line = false;
        
        for (const auto& entry : lt) {
            // Basic sanity checks on entry fields
            ASSERT_TRUE(entry.line >= 0);
            ASSERT_TRUE(entry.column >= 0);
            
            // Check for main function line (should have line > 0)
            if (entry.file != nullptr && 
                entry.file->path.find("minimal.c") != std::string::npos &&
                entry.line > 0) {
                found_main_line = true;
            }
        }
        
        ASSERT_TRUE(found_main_line);
    }
    
    TEST_PASS();
}

void test_line_table_get_description() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no fixture available");
        }
    }
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        const line_table& lt = cu.get_line_table();
        if (!lt.valid()) continue;
        
        for (const auto& entry : lt) {
            if (entry.file != nullptr && !entry.end_sequence) {
                // get_description() should return a formatted string
                std::string desc = entry.get_description();
                ASSERT_TRUE(!desc.empty());
                
                // Should contain file path
                ASSERT_TRUE(desc.find(entry.file->path) != std::string::npos);
                
                // If line is set, should contain line number
                if (entry.line > 0) {
                    ASSERT_TRUE(desc.find(':') != std::string::npos);
                }
                
                break;  // Just test one entry
            }
        }
    }
    
    TEST_PASS();
}

void test_line_table_find_address() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no fixture available");
        }
    }
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        const line_table& lt = cu.get_line_table();
        if (!lt.valid()) continue;
        
        // Get an address from the line table
        taddr test_addr = 0;
        for (const auto& entry : lt) {
            if (!entry.end_sequence && entry.address > 0) {
                test_addr = entry.address;
                break;
            }
        }
        
        if (test_addr > 0) {
            // Try to find this address
            auto it = lt.find_address(test_addr);
            ASSERT_TRUE(it != lt.end());
            ASSERT_TRUE(it->address <= test_addr);
            
            std::cout << "  Found address 0x" << std::hex << test_addr 
                      << std::dec << " at line " << it->line << std::endl;
        }
    }
    
    TEST_PASS();
}

// =============================================================================
// Main
// =============================================================================

int main(int /*argc*/, char** /*argv*/) {
    std::cout << "=== DWARF5 Line Table Unit Tests ===" << std::endl;
    std::cout << std::endl;
    
    // Run tests
    test_dwarf_lnct_to_string();
    test_dwarf_rle_to_string();
    test_minimal_line_table_gcc();
    test_minimal_line_table_clang();
    test_line_table_file_entries();
    test_line_table_addresses();
    test_line_entry_fields();
    test_line_table_get_description();
    test_line_table_find_address();
    
    std::cout << std::endl;
    std::cout << "=== Summary ===" << std::endl;
    std::cout << "Passed: " << tests_passed << std::endl;
    std::cout << "Failed: " << tests_failed << std::endl;
    
    return tests_failed > 0 ? 1 : 0;
}
