/*
 * Unit tests for DWARF5 abbreviation functionality
 * 
 * Tests abbreviation table parsing including implicit_const handling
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
 * Helper to create a mock section from raw bytes
 */
class MockSection {
public:
    std::vector<uint8_t> data;
    std::shared_ptr<section> sec;
    
    MockSection(const std::initializer_list<uint8_t>& bytes, 
                format fmt = format::dwarf32,
                unsigned addr_size = 4) {
        data = bytes;
        sec = std::make_shared<section>(
            section_type::abbrev, 
            data.data(), 
            data.size(),
            native_order(), 
            fmt, 
            addr_size
        );
    }
    
    cursor getCursor(section_offset offset = 0) {
        return cursor(sec, offset);
    }
};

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
// Test: attribute_spec type resolution for DWARF5 forms
// =============================================================================

void test_attribute_spec_dwarf5_forms() {
    // Test that DWARF5 forms map to correct types
    
    // Address forms
    attribute_spec addr_spec(DW_AT::low_pc, DW_FORM::addrx);
    ASSERT_EQ(addr_spec.type, value::type::address);
    
    attribute_spec addr1_spec(DW_AT::low_pc, DW_FORM::addrx1);
    ASSERT_EQ(addr1_spec.type, value::type::address);
    
    attribute_spec addr2_spec(DW_AT::low_pc, DW_FORM::addrx2);
    ASSERT_EQ(addr2_spec.type, value::type::address);
    
    attribute_spec addr3_spec(DW_AT::low_pc, DW_FORM::addrx3);
    ASSERT_EQ(addr3_spec.type, value::type::address);
    
    attribute_spec addr4_spec(DW_AT::low_pc, DW_FORM::addrx4);
    ASSERT_EQ(addr4_spec.type, value::type::address);
    
    // String forms
    attribute_spec strx_spec(DW_AT::name, DW_FORM::strx);
    ASSERT_EQ(strx_spec.type, value::type::string);
    
    attribute_spec strx1_spec(DW_AT::name, DW_FORM::strx1);
    ASSERT_EQ(strx1_spec.type, value::type::string);
    
    attribute_spec strx2_spec(DW_AT::name, DW_FORM::strx2);
    ASSERT_EQ(strx2_spec.type, value::type::string);
    
    attribute_spec strx3_spec(DW_AT::name, DW_FORM::strx3);
    ASSERT_EQ(strx3_spec.type, value::type::string);
    
    attribute_spec strx4_spec(DW_AT::name, DW_FORM::strx4);
    ASSERT_EQ(strx4_spec.type, value::type::string);
    
    attribute_spec line_strp_spec(DW_AT::name, DW_FORM::line_strp);
    ASSERT_EQ(line_strp_spec.type, value::type::string);
    
    // Constant forms
    attribute_spec data16_spec(DW_AT::const_value, DW_FORM::data16);
    ASSERT_EQ(data16_spec.type, value::type::constant);
    
    attribute_spec implicit_spec(DW_AT::decl_file, DW_FORM::implicit_const, 42);
    ASSERT_EQ(implicit_spec.type, value::type::sconstant);
    ASSERT_EQ(implicit_spec.val, 42);
    
    // List forms
    attribute_spec loclistx_spec(DW_AT::location, DW_FORM::loclistx);
    ASSERT_EQ(loclistx_spec.type, value::type::loclist);
    
    attribute_spec rnglistx_spec(DW_AT::ranges, DW_FORM::rnglistx);
    ASSERT_EQ(rnglistx_spec.type, value::type::rangelist);

    attribute_spec loclists_base_spec(
        DW_AT::loclists_base, DW_FORM::sec_offset);
    ASSERT_EQ(loclists_base_spec.type, value::type::sec_offset);
    
    // Reference forms
    attribute_spec ref_sup4_spec(DW_AT::type, DW_FORM::ref_sup4);
    ASSERT_EQ(ref_sup4_spec.type, value::type::reference);
    
    attribute_spec ref_sup8_spec(DW_AT::type, DW_FORM::ref_sup8);
    ASSERT_EQ(ref_sup8_spec.type, value::type::reference);
    
    TEST_PASS();
}

// =============================================================================
// Test: abbrev_entry reading with implicit_const
// =============================================================================

void test_abbrev_entry_implicit_const() {
    // Construct a mock abbreviation entry with implicit_const
    // Format: code(ULEB), tag(ULEB), children(byte), [name(ULEB), form(ULEB), [value(SLEB)]]*, 0, 0
    
    // Abbreviation code = 1
    // Tag = DW_TAG_compile_unit (0x11)
    // Children = no (0x00)
    // Attributes:
    //   DW_AT_decl_file (0x3a) with DW_FORM_implicit_const (0x21), value = 1
    //   DW_AT_decl_line (0x3b) with DW_FORM_data1 (0x0b)
    // Terminator: 0, 0
    
    MockSection m({
        0x01,       // code = 1
        0x11,       // tag = compile_unit
        0x00,       // no children
        0x3a,       // DW_AT_decl_file
        0x21,       // DW_FORM_implicit_const
        0x01,       // implicit value = 1 (SLEB128)
        0x3b,       // DW_AT_decl_line
        0x0b,       // DW_FORM_data1
        0x00, 0x00  // terminator
    });
    
    cursor cur = m.getCursor();
    abbrev_entry entry;
    
    bool ok = entry.read(&cur);
    
    ASSERT_TRUE(ok);
    ASSERT_EQ(entry.code, 1ULL);
    ASSERT_EQ(entry.tag, DW_TAG::compile_unit);
    ASSERT_EQ(entry.children, false);
    ASSERT_EQ(entry.attributes.size(), 2ULL);
    
    // Check first attribute (implicit_const)
    ASSERT_EQ(entry.attributes[0].name, DW_AT::decl_file);
    ASSERT_EQ(entry.attributes[0].form, DW_FORM::implicit_const);
    ASSERT_EQ(entry.attributes[0].val, 1);  // The implicit value
    ASSERT_EQ(entry.attributes[0].type, value::type::sconstant);
    
    // Check second attribute (data1)
    ASSERT_EQ(entry.attributes[1].name, DW_AT::decl_line);
    ASSERT_EQ(entry.attributes[1].form, DW_FORM::data1);
    ASSERT_EQ(entry.attributes[1].val, 0);  // No implicit value
    
    TEST_PASS();
}

// =============================================================================
// Test: abbrev_entry reading with negative implicit_const
// =============================================================================

void test_abbrev_entry_implicit_const_negative() {
    // Test negative SLEB128 values for implicit_const
    // -1 in SLEB128 is 0x7f
    
    MockSection m({
        0x01,       // code = 1
        0x11,       // tag = compile_unit
        0x00,       // no children
        0x3a,       // DW_AT_decl_file
        0x21,       // DW_FORM_implicit_const
        0x7f,       // implicit value = -1 (SLEB128)
        0x00, 0x00  // terminator
    });
    
    cursor cur = m.getCursor();
    abbrev_entry entry;
    
    bool ok = entry.read(&cur);
    
    ASSERT_TRUE(ok);
    ASSERT_EQ(entry.attributes.size(), 1ULL);
    ASSERT_EQ(entry.attributes[0].val, -1);
    
    TEST_PASS();
}

// =============================================================================
// Test: abbrev_entry reading with multi-byte implicit_const
// =============================================================================

void test_abbrev_entry_implicit_const_multibyte() {
    // Test multi-byte SLEB128 for implicit_const
    // 128 in SLEB128 is 0x80 0x01
    
    MockSection m({
        0x01,       // code = 1
        0x11,       // tag = compile_unit
        0x00,       // no children
        0x3a,       // DW_AT_decl_file
        0x21,       // DW_FORM_implicit_const
        0x80, 0x01, // implicit value = 128 (SLEB128)
        0x00, 0x00  // terminator
    });
    
    cursor cur = m.getCursor();
    abbrev_entry entry;
    
    bool ok = entry.read(&cur);
    
    ASSERT_TRUE(ok);
    ASSERT_EQ(entry.attributes.size(), 1ULL);
    ASSERT_EQ(entry.attributes[0].val, 128);
    
    TEST_PASS();
}

// =============================================================================
// Test: Reading multiple abbreviation entries
// =============================================================================

void test_abbrev_multiple_entries() {
    // Two abbreviation entries followed by null terminator
    MockSection m({
        // Entry 1: code=1, tag=compile_unit, no children, one attribute
        0x01, 0x11, 0x00, 0x03, 0x08, 0x00, 0x00,
        // Entry 2: code=2, tag=subprogram (0x2e), has children, one attribute  
        0x02, 0x2e, 0x01, 0x03, 0x08, 0x00, 0x00,
        // Null terminator
        0x00
    });
    
    cursor cur = m.getCursor();
    
    abbrev_entry entry1;
    ASSERT_TRUE(entry1.read(&cur));
    ASSERT_EQ(entry1.code, 1ULL);
    ASSERT_EQ(entry1.tag, DW_TAG::compile_unit);
    
    abbrev_entry entry2;
    ASSERT_TRUE(entry2.read(&cur));
    ASSERT_EQ(entry2.code, 2ULL);
    ASSERT_EQ(entry2.tag, DW_TAG::subprogram);
    ASSERT_EQ(entry2.children, true);
    
    // Null entry
    abbrev_entry entry3;
    ASSERT_TRUE(!entry3.read(&cur));  // Should return false for null
    
    TEST_PASS();
}

// =============================================================================
// Test: Real fixture abbreviations
// =============================================================================

void test_fixture_abbreviations() {
    TestFixture fixture("fixtures/dwarf5/minimal-gcc");
    
    if (!fixture.isValid()) {
        TestFixture clang_fixture("fixtures/dwarf5/minimal-clang");
        if (!clang_fixture.isValid()) {
            SKIP_TEST("no fixture available");
        }
    }
    
    // Just verify we can iterate through DIEs (which uses abbreviations)
    int die_count = 0;
    
    for (const auto& cu : fixture.dw.compilation_units()) {
        std::function<void(const die&)> count = [&](const die& d) {
            die_count++;
            for (const auto& child : d) {
                count(child);
            }
        };
        count(cu.root());
    }
    
    ASSERT_TRUE(die_count > 0);
    std::cout << "  Found " << die_count << " DIEs" << std::endl;
    
    TEST_PASS();
}

// =============================================================================
// Main
// =============================================================================

int main(int /*argc*/, char** /*argv*/) {
    std::cout << "=== DWARF5 Abbreviation Unit Tests ===" << std::endl;
    std::cout << std::endl;
    
    // Run tests
    test_attribute_spec_dwarf5_forms();
    test_abbrev_entry_implicit_const();
    test_abbrev_entry_implicit_const_negative();
    test_abbrev_entry_implicit_const_multibyte();
    test_abbrev_multiple_entries();
    test_fixture_abbreviations();
    
    std::cout << std::endl;
    std::cout << "=== Summary ===" << std::endl;
    std::cout << "Passed: " << tests_passed << std::endl;
    std::cout << "Failed: " << tests_failed << std::endl;
    
    return tests_failed > 0 ? 1 : 0;
}
