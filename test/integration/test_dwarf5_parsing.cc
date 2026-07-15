/*
 * Integration tests for DWARF5 parsing
 * 
 * Tests TC-008: GCC DWARF5 Output
 * Tests TC-009: Clang DWARF5 Output
 * Tests TC-010: RISC-V Cross-Compiled Binaries
 * Tests TC-003: DWARF5 CU Header Parsing
 */

#include "../../dwarf/internal.hh"
#include "../../dwarf/dwarf++.hh"
#include "../../elf/elf++.hh"

#include <iostream>
#include <fstream>
#include <sstream>
#include <functional>
#include <fcntl.h>
#include <unistd.h>

using namespace dwarf;

// Test result tracking
static int tests_passed = 0;
static int tests_failed = 0;
static int tests_skipped = 0;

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
            return false; \
        } \
    } while(0)

#define ASSERT_TRUE(cond) \
    do { \
        if (!(cond)) { \
            std::cerr << "FAIL: " << __func__ << ":" << __LINE__ \
                      << " - Condition failed: " << #cond << std::endl; \
            tests_failed++; \
            return false; \
        } \
    } while(0)

#define TEST_PASS() \
    do { \
        std::cout << "PASS: " << __func__ << std::endl; \
        tests_passed++; \
        return true; \
    } while(0)

#define SKIP_TEST(reason) \
    do { \
        std::cout << "SKIP: " << __func__ << " (" << reason << ")" << std::endl; \
        tests_skipped++; \
        return true; \
    } while(0)

/**
 * Helper class to load test fixtures
 */
class TestFixture {
public:
    ::elf::elf ef;
    ::dwarf::dwarf dw;
    bool valid;
    std::string error_msg;
    std::string filepath;
    
    TestFixture(const std::string& path) : valid(false), filepath(path) {
        try {
            ef = ::elf::elf(::elf::create_mmap_loader(path.c_str()));
            dw = ::dwarf::dwarf(::dwarf::elf::create_loader(ef));
            valid = true;
        } catch (const std::exception& e) {
            error_msg = e.what();
        }
    }
    
    bool isValid() const { return valid; }
};

// =============================================================================
// TC-003: DWARF5 CU Header Parsing
// =============================================================================

bool test_dwarf5_cu_header() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no DWARF5 fixture available");
        }
        
        // Test with Clang
        for (const auto& cu : clang_fixture.dw.compilation_units()) {
            // Verify we can get basic CU info
            section_offset offset = cu.get_section_offset();
            // offset is unsigned, just verify it's accessible
            (void)offset;
            
            // Verify root DIE exists
            const die& root = cu.root();
            ASSERT_TRUE(root.valid());
            ASSERT_EQ(root.tag, DW_TAG::compile_unit);
            
            std::cout << "  CU at offset 0x" << std::hex << offset << std::dec << std::endl;
        }
        
        TEST_PASS();
    }
    
    // Test with GCC
    for (const auto& cu : fixture.dw.compilation_units()) {
        section_offset offset = cu.get_section_offset();
        // offset is unsigned, just verify it's accessible
        (void)offset;
        
        const die& root = cu.root();
        ASSERT_TRUE(root.valid());
        ASSERT_EQ(root.tag, DW_TAG::compile_unit);
        
        std::cout << "  CU at offset 0x" << std::hex << offset << std::dec << std::endl;
    }
    
    TEST_PASS();
}

// =============================================================================
// TC-008: GCC DWARF5 Output
// =============================================================================

bool test_gcc_dwarf5_minimal() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        SKIP_TEST("minimal-gcc fixture not available");
    }
    
    int cu_count = 0;
    bool found_main = false;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        cu_count++;
        
        const die& root = cu.root();
        
        // Verify compile unit attributes
        ASSERT_TRUE(root.has(DW_AT::name));
        
        // Look for main function
        std::function<void(const die&)> find_main = [&](const die& d) {
            if (d.tag == DW_TAG::subprogram && d.has(DW_AT::name)) {
                std::string name = d[DW_AT::name].as_string();
                if (name == "main") {
                    found_main = true;
                }
            }
            for (const auto& child : d) {
                find_main(child);
            }
        };
        find_main(root);
    }
    
    ASSERT_TRUE(cu_count > 0);
    ASSERT_TRUE(found_main);
    
    std::cout << "  Parsed " << cu_count << " CU(s), found main function" << std::endl;
    TEST_PASS();
}

bool test_gcc_dwarf5_comprehensive() {
    TestFixture fixture("fixtures/dwarf5/comprehensive-gcc");
    
    if (!fixture.isValid()) {
        SKIP_TEST("comprehensive-gcc fixture not available");
    }
    
    int function_count = 0;
    int type_count = 0;
    int variable_count = 0;
    int range_count = 0;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        const die& root = cu.root();
        ASSERT_TRUE(root.has(DW_AT::ranges));
        for (const auto& range : at_ranges(root)) {
            ASSERT_TRUE(range.low <= range.high);
            range_count++;
        }

        std::function<void(const die&)> count_dies = [&](const die& d) {
            switch (d.tag) {
                case DW_TAG::subprogram:
                    function_count++;
                    break;
                case DW_TAG::structure_type:
                case DW_TAG::enumeration_type:
                case DW_TAG::typedef_:
                    type_count++;
                    break;
                case DW_TAG::variable:
                    variable_count++;
                    break;
                default:
                    break;
            }
            for (const auto& child : d) {
                count_dies(child);
            }
        };
        count_dies(root);
    }
    
    std::cout << "  Functions: " << function_count 
              << ", Types: " << type_count 
              << ", Variables: " << variable_count << std::endl;
    
    ASSERT_TRUE(function_count > 0);
    ASSERT_TRUE(type_count > 0);
    ASSERT_TRUE(range_count > 0);
    
    TEST_PASS();
}

// =============================================================================
// TC-009: Clang DWARF5 Output
// =============================================================================

bool test_clang_dwarf5_minimal() {
    TestFixture fixture("fixtures/dwarf5/minimal-clang");
    
    if (!fixture.isValid()) {
        SKIP_TEST("minimal-clang fixture not available");
    }
    
    int cu_count = 0;
    bool found_main = false;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        cu_count++;
        
        const die& root = cu.root();
        ASSERT_TRUE(root.has(DW_AT::name));
        
        std::function<void(const die&)> find_main = [&](const die& d) {
            if (d.tag == DW_TAG::subprogram && d.has(DW_AT::name)) {
                std::string name = d[DW_AT::name].as_string();
                if (name == "main") {
                    found_main = true;
                }
            }
            for (const auto& child : d) {
                find_main(child);
            }
        };
        find_main(root);
    }
    
    ASSERT_TRUE(cu_count > 0);
    ASSERT_TRUE(found_main);
    
    std::cout << "  Parsed " << cu_count << " CU(s), found main function" << std::endl;
    TEST_PASS();
}

bool test_clang_dwarf5_comprehensive() {
    TestFixture fixture("fixtures/dwarf5/comprehensive-clang");
    
    if (!fixture.isValid()) {
        SKIP_TEST("comprehensive-clang fixture not available");
    }
    
    int function_count = 0;
    int type_count = 0;
    int line_count = 0;
    int loclist_count = 0;
    bool loclist_offsets_valid = true;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        const die& root = cu.root();
        ASSERT_TRUE(root.has(DW_AT::producer));
        ASSERT_TRUE(
            root[DW_AT::producer].as_string().find("clang")
            != std::string::npos);
        ASSERT_TRUE(root.has(DW_AT::name));
        ASSERT_TRUE(
            root[DW_AT::name].as_string().find("comprehensive.c")
            != std::string::npos);
        ASSERT_TRUE(root.has(DW_AT::loclists_base));

        auto loclists = cu.get_dwarf().get_section(section_type::loclists);
        section_offset loclists_base =
            root[DW_AT::loclists_base].as_sec_offset();
        cursor contribution_cur(loclists);
        auto contribution = contribution_cur.subsection();
        cursor loclists_header(contribution);
        loclists_header.skip_initial_length();
        ASSERT_EQ(loclists_header.fixed<uhalf>(), 5);
        loclists_header.fixed<ubyte>();
        loclists_header.fixed<ubyte>();
        uint32_t offset_count = loclists_header.fixed<uint32_t>();
        ASSERT_EQ(loclists_base, loclists_header.get_section_offset());
        unsigned offset_size =
            cu.data()->fmt == format::dwarf64 ? 8 : 4;
        section_offset loclists_data =
            loclists_base + offset_count * offset_size;

        for (const auto& entry : cu.get_line_table()) {
            (void)entry;
            line_count++;
        }

        std::function<void(const die&)> count_dies = [&](const die& d) {
            switch (d.tag) {
                case DW_TAG::subprogram:
                    function_count++;
                    break;
                case DW_TAG::structure_type:
                case DW_TAG::enumeration_type:
                case DW_TAG::typedef_:
                    type_count++;
                    break;
                default:
                    break;
            }
            for (const auto& attr : d.attributes()) {
                if (attr.second.get_form() == DW_FORM::loclistx) {
                    section_offset offset = attr.second.as_sec_offset();
                    loclist_count++;
                    if (offset < loclists_data || offset >= loclists->size()) {
                        loclist_offsets_valid = false;
                    }
                }
            }
            for (const auto& child : d) {
                count_dies(child);
            }
        };
        count_dies(root);
    }
    
    std::cout << "  Functions: " << function_count 
              << ", Types: " << type_count << std::endl;
    
    ASSERT_TRUE(function_count > 0);
    ASSERT_TRUE(line_count > 0);
    ASSERT_TRUE(loclist_count > 0);
    ASSERT_TRUE(loclist_offsets_valid);
    
    TEST_PASS();
}

// =============================================================================
// TC-010: RISC-V Cross-Compiled Binaries
// =============================================================================

bool test_riscv32_parsing() {
    TestFixture fixture("fixtures/riscv/riscv32-comprehensive.o");
    
    if (!fixture.isValid()) {
        SKIP_TEST("RISC-V 32-bit fixture not available");
    }
    
    int cu_count = 0;
    bool found_source = false;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        cu_count++;
        
        const die& root = cu.root();
        if (root.has(DW_AT::name)) {
            std::string name = root[DW_AT::name].as_string();
            if (name.find("riscv_comprehensive.c") != std::string::npos) {
                found_source = true;
            }
        }
        
        // Check line table
        const line_table& lt = cu.get_line_table();
        if (lt.valid()) {
            int line_count = 0;
            for (const auto& entry : lt) {
                (void)entry;  // Just counting
                line_count++;
            }
            std::cout << "  Line table has " << line_count << " entries" << std::endl;
        }
    }
    
    ASSERT_TRUE(cu_count > 0);
    ASSERT_TRUE(found_source);
    
    TEST_PASS();
}

bool test_riscv64_parsing() {
    TestFixture fixture("fixtures/riscv/riscv64-comprehensive.o");
    
    if (!fixture.isValid()) {
        SKIP_TEST("RISC-V 64-bit fixture not available");
    }
    
    int cu_count = 0;
    bool found_source = false;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        cu_count++;
        
        const die& root = cu.root();
        if (root.has(DW_AT::name)) {
            std::string name = root[DW_AT::name].as_string();
            if (name.find("riscv_comprehensive.c") != std::string::npos) {
                found_source = true;
            }
        }
    }
    
    ASSERT_TRUE(cu_count > 0);
    ASSERT_TRUE(found_source);
    
    TEST_PASS();
}

// =============================================================================
// Additional Integration Tests
// =============================================================================

bool test_die_tree_traversal() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no fixture available");
        }
    }
    
    int die_count = 0;
    int max_depth = 0;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        std::function<void(const die&, int)> traverse = [&](const die& d, int depth) {
            die_count++;
            if (depth > max_depth) max_depth = depth;
            
            for (const auto& child : d) {
                traverse(child, depth + 1);
            }
        };
        traverse(cu.root(), 0);
    }
    
    std::cout << "  Total DIEs: " << die_count 
              << ", Max depth: " << max_depth << std::endl;
    
    ASSERT_TRUE(die_count > 0);
    
    TEST_PASS();
}

bool test_attribute_iteration() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no fixture available");
        }
    }
    
    int attr_count = 0;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        const die& root = cu.root();
        
        for (const auto& attr : root.attributes()) {
            attr_count++;
            
            // Verify we can get string representation
            std::string attr_name = to_string(attr.first);
            ASSERT_TRUE(!attr_name.empty());
            
            // Verify value has a type
            value::type vt = attr.second.get_type();
            (void)vt;
        }
    }
    
    std::cout << "  Root DIE has " << attr_count << " attributes" << std::endl;
    ASSERT_TRUE(attr_count > 0);
    
    TEST_PASS();
}

bool test_line_table_iteration() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    TestFixture* active = &fixture;
    
    if (!fixture.isValid()) {
        static TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no fixture available");
        }
        active = &clang_fixture;
    }
    
    for (const auto& cu : active->dw.compilation_units()) {
        const line_table& lt = cu.get_line_table();
        if (!lt.valid()) continue;
        
        int entry_count = 0;
        int sequence_count = 0;
        
        for (const auto& entry : lt) {
            entry_count++;
            if (entry.end_sequence) {
                sequence_count++;
            }
        }
        
        std::cout << "  Line entries: " << entry_count 
                  << ", Sequences: " << sequence_count << std::endl;
        
        ASSERT_TRUE(entry_count > 0);
        // Note: sequence_count can be 0 for minimal fixtures
        // The important thing is that we can iterate without crashing
    }
    
    TEST_PASS();
}

// =============================================================================
// Main
// =============================================================================

int main(int /*argc*/, char** /*argv*/) {
    std::cout << "=== DWARF5 Integration Tests ===" << std::endl;
    std::cout << std::endl;
    
    // TC-003: DWARF5 CU Header Parsing
    std::cout << "--- TC-003: DWARF5 CU Header Parsing ---" << std::endl;
    test_dwarf5_cu_header();
    std::cout << std::endl;
    
    // TC-008: GCC DWARF5 Output
    std::cout << "--- TC-008: GCC DWARF5 Output ---" << std::endl;
    test_gcc_dwarf5_minimal();
    test_gcc_dwarf5_comprehensive();
    std::cout << std::endl;
    
    // TC-009: Clang DWARF5 Output
    std::cout << "--- TC-009: Clang DWARF5 Output ---" << std::endl;
    test_clang_dwarf5_minimal();
    test_clang_dwarf5_comprehensive();
    std::cout << std::endl;
    
    // TC-010: RISC-V Cross-Compiled Binaries
    std::cout << "--- TC-010: RISC-V Cross-Compiled Binaries ---" << std::endl;
    test_riscv32_parsing();
    test_riscv64_parsing();
    std::cout << std::endl;
    
    // Additional tests
    std::cout << "--- Additional Integration Tests ---" << std::endl;
    test_die_tree_traversal();
    test_attribute_iteration();
    test_line_table_iteration();
    std::cout << std::endl;
    
    // Summary
    std::cout << "=== Summary ===" << std::endl;
    std::cout << "Passed:  " << tests_passed << std::endl;
    std::cout << "Failed:  " << tests_failed << std::endl;
    std::cout << "Skipped: " << tests_skipped << std::endl;
    
    return tests_failed > 0 ? 1 : 0;
}
