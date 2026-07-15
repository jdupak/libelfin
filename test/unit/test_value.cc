/*
 * Unit tests for DWARF5 value functionality
 * 
 * Tests TC-005: Indexed String Forms (strx*)
 * Tests TC-006: Indexed Address Forms (addrx*)
 * Tests TC-007: implicit_const Attribute Values
 */

#include "../../dwarf/internal.hh"
#include "../../dwarf/dwarf++.hh"
#include "../../elf/elf++.hh"

#include <iostream>
#include <fstream>
#include <sstream>
#include <functional>
#include <memory>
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

#define ASSERT_THROWS(expr, exception_type) \
    do { \
        bool caught = false; \
        try { expr; } \
        catch (const exception_type&) { caught = true; } \
        catch (...) { } \
        if (!caught) { \
            std::cerr << "FAIL: " << __func__ << ":" << __LINE__ \
                      << " - Expected " << #exception_type << std::endl; \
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
// TC-005: Indexed String Forms (strx*)
// =============================================================================

void test_strx_forms_with_fixture() {
    TestFixture fixture("fixtures/dwarf5/comprehensive-clang");
    if (!fixture.isValid()) {
        SKIP_TEST("comprehensive Clang fixture not available");
    }

    bool found_indexed_string = false;
    for (const auto& cu : fixture.dw.compilation_units()) {
        const die& root = cu.root();

        ASSERT_TRUE(root.has(DW_AT::producer));
        value producer = root[DW_AT::producer];
        ASSERT_EQ(producer.get_form(), DW_FORM::strx1);
        ASSERT_TRUE(producer.as_string().find("clang") != std::string::npos);
        found_indexed_string = true;

        ASSERT_TRUE(root.has(DW_AT::name));
        ASSERT_TRUE(
            root[DW_AT::name].as_string().find("comprehensive.c")
            != std::string::npos);
    }

    ASSERT_TRUE(found_indexed_string);
    TEST_PASS();
}

// =============================================================================
// TC-006: Indexed Address Forms (addrx*)
// =============================================================================

void test_addrx_forms_with_fixture() {
    TestFixture fixture("fixtures/dwarf5/comprehensive-clang");
    if (!fixture.isValid()) {
        SKIP_TEST("comprehensive Clang fixture not available");
    }

    bool found_indexed_address = false;
    for (const auto& cu : fixture.dw.compilation_units()) {
        const die& root = cu.root();

        ASSERT_TRUE(root.has(DW_AT::low_pc));
        value low_pc = root[DW_AT::low_pc];
        ASSERT_EQ(low_pc.get_form(), DW_FORM::addrx);
        ASSERT_TRUE(low_pc.as_address() > 0);
        found_indexed_address = true;
    }

    ASSERT_TRUE(found_indexed_address);
    TEST_PASS();
}

// =============================================================================
// TC-007: implicit_const Attribute Values
// =============================================================================

void test_implicit_const_values() {
    // implicit_const is typically used for attributes like DW_AT_decl_file
    // when the value is constant across many DIEs
    
    // Try gcc first, then clang (gcc is more likely to use implicit_const)
    std::unique_ptr<TestFixture> fixture;
    
    // Try gcc fixture first
    try {
        fixture.reset(new TestFixture("fixtures/dwarf5/comprehensive-gcc"));
        if (!fixture->isValid()) {
            fixture.reset();
        }
    } catch (...) {
        fixture.reset();
    }
    
    // Fall back to clang fixture
    if (!fixture) {
        try {
            fixture.reset(new TestFixture("fixtures/dwarf5/comprehensive-clang"));
            if (!fixture->isValid()) {
                fixture.reset();
            }
        } catch (...) {
            fixture.reset();
        }
    }
    
    if (!fixture) {
        SKIP_TEST("no comprehensive fixture available (need GCC or Clang DWARF5 fixture)");
    }
    
    // Walk the DIE tree and look for implicit_const forms
    bool found_any_die = false;
    bool found_implicit_const = false;
    
    for (const auto& cu : fixture->dw.compilation_units()) {
        std::function<void(const die&)> visit = [&](const die& d) {
            found_any_die = true;
            
            for (const auto& attr : d.attributes()) {
                // Check if the form is implicit_const
                if (attr.second.get_form() == DW_FORM::implicit_const) {
                    found_implicit_const = true;
                    // Read the value - should not throw
                    try {
                        int64_t val = attr.second.as_sconstant();
                        // Value is stored in abbreviation, so no bytes consumed
                        (void)val;
                        std::cout << "  Found implicit_const: " << to_string(attr.first) 
                                  << " = " << val << std::endl;
                    } catch (const std::exception& e) {
                        std::cerr << "FAIL: Could not read implicit_const: " 
                                  << e.what() << std::endl;
                        tests_failed++;
                        return;
                    }
                }
            }
            
            // Recurse into children
            for (const auto& child : d) {
                visit(child);
            }
        };
        
        visit(cu.root());
    }
    
    ASSERT_TRUE(found_any_die);
    ASSERT_TRUE(found_implicit_const);
    TEST_PASS();
}

// =============================================================================
// Test: Value type coercion
// =============================================================================

void test_value_type_string() {
    // Test to_string(value::type)
    ASSERT_EQ(to_string(value::type::invalid), "value::type::invalid");
    ASSERT_EQ(to_string(value::type::address), "value::type::address");
    ASSERT_EQ(to_string(value::type::block), "value::type::block");
    ASSERT_EQ(to_string(value::type::constant), "value::type::constant");
    ASSERT_EQ(to_string(value::type::uconstant), "value::type::uconstant");
    ASSERT_EQ(to_string(value::type::sconstant), "value::type::sconstant");
    ASSERT_EQ(to_string(value::type::exprloc), "value::type::exprloc");
    ASSERT_EQ(to_string(value::type::flag), "value::type::flag");
    ASSERT_EQ(to_string(value::type::reference), "value::type::reference");
    ASSERT_EQ(to_string(value::type::string), "value::type::string");
    
    TEST_PASS();
}

// =============================================================================
// Test: DWARF form to_string
// =============================================================================

void test_dwarf_form_string() {
    // Verify DWARF5 forms have string representations
    ASSERT_EQ(to_string(DW_FORM::implicit_const), "DW_FORM_implicit_const");
    ASSERT_EQ(to_string(DW_FORM::strx), "DW_FORM_strx");
    ASSERT_EQ(to_string(DW_FORM::strx1), "DW_FORM_strx1");
    ASSERT_EQ(to_string(DW_FORM::strx2), "DW_FORM_strx2");
    ASSERT_EQ(to_string(DW_FORM::strx3), "DW_FORM_strx3");
    ASSERT_EQ(to_string(DW_FORM::strx4), "DW_FORM_strx4");
    ASSERT_EQ(to_string(DW_FORM::addrx), "DW_FORM_addrx");
    ASSERT_EQ(to_string(DW_FORM::addrx1), "DW_FORM_addrx1");
    ASSERT_EQ(to_string(DW_FORM::addrx2), "DW_FORM_addrx2");
    ASSERT_EQ(to_string(DW_FORM::addrx3), "DW_FORM_addrx3");
    ASSERT_EQ(to_string(DW_FORM::addrx4), "DW_FORM_addrx4");
    ASSERT_EQ(to_string(DW_FORM::data16), "DW_FORM_data16");
    ASSERT_EQ(to_string(DW_FORM::line_strp), "DW_FORM_line_strp");
    ASSERT_EQ(to_string(DW_FORM::loclistx), "DW_FORM_loclistx");
    ASSERT_EQ(to_string(DW_FORM::rnglistx), "DW_FORM_rnglistx");
    
    TEST_PASS();
}

// =============================================================================
// Test: Minimal fixture parsing
// =============================================================================

void test_minimal_fixture_parsing() {
    // Try GCC first
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        // Try Clang
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no minimal fixture available");
        }
        
        // Use clang fixture
        for (const auto& cu : clang_fixture.dw.compilation_units()) {
            const die& root = cu.root();
            
            // Verify basic structure
            ASSERT_EQ(root.tag, DW_TAG::compile_unit);
            ASSERT_TRUE(root.has(DW_AT::name));
            
            std::string name = root[DW_AT::name].as_string();
            ASSERT_TRUE(name.find("minimal.c") != std::string::npos);
        }
        
        TEST_PASS();
        return;
    }
    
    // Parse GCC fixture
    for (const auto& cu : fixture.dw.compilation_units()) {
        const die& root = cu.root();
        
        // Verify basic structure
        ASSERT_EQ(root.tag, DW_TAG::compile_unit);
        ASSERT_TRUE(root.has(DW_AT::name));
        
        std::string name = root[DW_AT::name].as_string();
        ASSERT_TRUE(name.find("minimal.c") != std::string::npos);
    }
    
    TEST_PASS();
}

// =============================================================================
// Main
// =============================================================================

int main(int /*argc*/, char** /*argv*/) {
    std::cout << "=== DWARF5 Value Unit Tests ===" << std::endl;
    std::cout << std::endl;
    
    // Run tests
    test_value_type_string();
    test_dwarf_form_string();
    test_minimal_fixture_parsing();
    test_strx_forms_with_fixture();
    test_addrx_forms_with_fixture();
    test_implicit_const_values();
    
    std::cout << std::endl;
    std::cout << "=== Summary ===" << std::endl;
    std::cout << "Passed: " << tests_passed << std::endl;
    std::cout << "Failed: " << tests_failed << std::endl;
    
    return tests_failed > 0 ? 1 : 0;
}
