/*
 * Unit tests for DWARF5 cursor functionality
 * 
 * Tests TC-001: skip_form() for All DWARF5 Forms
 * Tests TC-002: 3-Byte Value Reading
 */

#include "../../dwarf/internal.hh"
#include "../../dwarf/dwarf++.hh"

#include <iostream>
#include <cstring>
#include <cassert>
#include <vector>

using namespace dwarf;

// Test result tracking
static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
    static void test_##name(); \
    static struct test_##name##_registrar { \
        test_##name##_registrar() { test_##name(); } \
    } test_##name##_instance; \
    static void test_##name()

#define ASSERT_EQ(actual, expected) \
    do { \
        auto _a = (actual); \
        auto _e = (expected); \
        if (_a != _e) { \
            std::cerr << "FAIL: " << __func__ << ":" << __LINE__ \
                      << " - Expected " << _e << ", got " << _a << std::endl; \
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
        try { \
            expr; \
        } catch (const exception_type&) { \
            caught = true; \
        } \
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
            section_type::info, 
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

TEST(section_slice_is_bounded) {
    MockSection m({0x00, 0x01, 0x02, 0x03, 0x04, 0x05});
    auto slice = m.sec->slice(4, ~section_length(0));

    ASSERT_EQ(slice->size(), 2U);
    ASSERT_THROWS(m.sec->slice(7, 1), format_error);
    TEST_PASS();
}

TEST(subsection_rejects_truncated_contribution) {
    MockSection m({0x10, 0x00, 0x00, 0x00});
    cursor cur = m.getCursor();

    ASSERT_THROWS(cur.subsection(), std::underflow_error);
    TEST_PASS();
}

// =============================================================================
// TC-001: skip_form() for All DWARF5 Forms
// =============================================================================

// Test: implicit_const should skip 0 bytes (value is in abbreviation)
TEST(skip_form_implicit_const) {
    MockSection m({0xAA, 0xBB, 0xCC});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::implicit_const);
    
    ASSERT_EQ(c.pos, before);  // Position unchanged
    TEST_PASS();
}

// Test: strx1 should skip 1 byte
TEST(skip_form_strx1) {
    MockSection m({0x42, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::strx1);
    
    ASSERT_EQ(c.pos, before + 1);
    TEST_PASS();
}

// Test: strx2 should skip 2 bytes
TEST(skip_form_strx2) {
    MockSection m({0x42, 0x43, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::strx2);
    
    ASSERT_EQ(c.pos, before + 2);
    TEST_PASS();
}

// Test: strx3 should skip 3 bytes
TEST(skip_form_strx3) {
    MockSection m({0x42, 0x43, 0x44, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::strx3);
    
    ASSERT_EQ(c.pos, before + 3);
    TEST_PASS();
}

// Test: strx4 should skip 4 bytes
TEST(skip_form_strx4) {
    MockSection m({0x42, 0x43, 0x44, 0x45, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::strx4);
    
    ASSERT_EQ(c.pos, before + 4);
    TEST_PASS();
}

// Test: addrx1 should skip 1 byte
TEST(skip_form_addrx1) {
    MockSection m({0x42, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::addrx1);
    
    ASSERT_EQ(c.pos, before + 1);
    TEST_PASS();
}

// Test: addrx2 should skip 2 bytes
TEST(skip_form_addrx2) {
    MockSection m({0x42, 0x43, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::addrx2);
    
    ASSERT_EQ(c.pos, before + 2);
    TEST_PASS();
}

// Test: addrx3 should skip 3 bytes
TEST(skip_form_addrx3) {
    MockSection m({0x42, 0x43, 0x44, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::addrx3);
    
    ASSERT_EQ(c.pos, before + 3);
    TEST_PASS();
}

// Test: addrx4 should skip 4 bytes
TEST(skip_form_addrx4) {
    MockSection m({0x42, 0x43, 0x44, 0x45, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::addrx4);
    
    ASSERT_EQ(c.pos, before + 4);
    TEST_PASS();
}

// Test: data16 should skip 16 bytes
TEST(skip_form_data16) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                   0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
                   0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::data16);
    
    ASSERT_EQ(c.pos, before + 16);
    TEST_PASS();
}

// Test: line_strp should skip 4 bytes in DWARF32
TEST(skip_form_line_strp_dwarf32) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0xFF, 0xEE}, format::dwarf32);
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::line_strp);
    
    ASSERT_EQ(c.pos, before + 4);
    TEST_PASS();
}

// Test: line_strp should skip 8 bytes in DWARF64
TEST(skip_form_line_strp_dwarf64) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0xFF, 0xEE}, 
                  format::dwarf64);
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::line_strp);
    
    ASSERT_EQ(c.pos, before + 8);
    TEST_PASS();
}

// Test: loclistx should skip ULEB128 (single byte: 0x7F)
TEST(skip_form_loclistx_single_byte) {
    MockSection m({0x7F, 0xFF, 0xEE});  // 127 in ULEB128
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::loclistx);
    
    ASSERT_EQ(c.pos, before + 1);
    TEST_PASS();
}

// Test: loclistx should skip ULEB128 (two bytes: 0x80, 0x01 = 128)
TEST(skip_form_loclistx_two_bytes) {
    MockSection m({0x80, 0x01, 0xFF, 0xEE});  // 128 in ULEB128
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::loclistx);
    
    ASSERT_EQ(c.pos, before + 2);
    TEST_PASS();
}

// Test: rnglistx should skip ULEB128 (same as loclistx)
TEST(skip_form_rnglistx) {
    MockSection m({0x80, 0x01, 0xFF, 0xEE});  // 128 in ULEB128
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::rnglistx);
    
    ASSERT_EQ(c.pos, before + 2);
    TEST_PASS();
}

// Test: flag_present should skip 0 bytes
TEST(skip_form_flag_present) {
    MockSection m({0xAA, 0xBB, 0xCC});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::flag_present);
    
    ASSERT_EQ(c.pos, before);  // Position unchanged
    TEST_PASS();
}

// Test: ref_sup4 should skip 4 bytes
TEST(skip_form_ref_sup4) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::ref_sup4);
    
    ASSERT_EQ(c.pos, before + 4);
    TEST_PASS();
}

// Test: ref_sup8 should skip 8 bytes
TEST(skip_form_ref_sup8) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::ref_sup8);
    
    ASSERT_EQ(c.pos, before + 8);
    TEST_PASS();
}

// =============================================================================
// TC-002: 3-Byte Value Reading
// =============================================================================

// Test: Reading 3 bytes in LSB order
TEST(read_3byte_lsb) {
    // Test that strx3/addrx3 indices are correctly read
    // LSB: {0x01, 0x02, 0x03} -> 0x030201
    MockSection m({0x01, 0x02, 0x03, 0xFF});
    cursor c = m.getCursor();
    
    // Read as 3 bytes manually (library doesn't expose 3-byte read directly)
    uint8_t b0 = c.fixed<uint8_t>();
    uint8_t b1 = c.fixed<uint8_t>();
    uint8_t b2 = c.fixed<uint8_t>();
    
    uint32_t value = b0 | (b1 << 8) | (b2 << 16);
    
    ASSERT_EQ(value, 0x030201U);
    TEST_PASS();
}

// =============================================================================
// Legacy forms tests (ensure DWARF2-4 still work)
// =============================================================================

// Test: data1 should skip 1 byte
TEST(skip_form_data1) {
    MockSection m({0x42, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::data1);
    
    ASSERT_EQ(c.pos, before + 1);
    TEST_PASS();
}

// Test: data2 should skip 2 bytes
TEST(skip_form_data2) {
    MockSection m({0x42, 0x43, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::data2);
    
    ASSERT_EQ(c.pos, before + 2);
    TEST_PASS();
}

// Test: data4 should skip 4 bytes
TEST(skip_form_data4) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::data4);
    
    ASSERT_EQ(c.pos, before + 4);
    TEST_PASS();
}

// Test: data8 should skip 8 bytes
TEST(skip_form_data8) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::data8);
    
    ASSERT_EQ(c.pos, before + 8);
    TEST_PASS();
}

// Test: exprloc with ULEB128 length + data
TEST(skip_form_exprloc) {
    // Length = 3 (ULEB128: 0x03), then 3 data bytes
    MockSection m({0x03, 0xAA, 0xBB, 0xCC, 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::exprloc);
    
    ASSERT_EQ(c.pos, before + 4);  // 1 (length) + 3 (data)
    TEST_PASS();
}

// Test: null-terminated string
TEST(skip_form_string) {
    MockSection m({'h', 'e', 'l', 'l', 'o', '\0', 0xFF, 0xEE});
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::string);
    
    ASSERT_EQ(c.pos, before + 6);  // "hello" + null
    TEST_PASS();
}

// Test: strp in DWARF32
TEST(skip_form_strp_dwarf32) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0xFF, 0xEE}, format::dwarf32);
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::strp);
    
    ASSERT_EQ(c.pos, before + 4);
    TEST_PASS();
}

// Test: addr with 4-byte addresses
TEST(skip_form_addr_32bit) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0xFF, 0xEE}, format::dwarf32, 4);
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::addr);
    
    ASSERT_EQ(c.pos, before + 4);
    TEST_PASS();
}

// Test: addr with 8-byte addresses
TEST(skip_form_addr_64bit) {
    MockSection m({0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0xFF, 0xEE}, 
                  format::dwarf64, 8);
    cursor c = m.getCursor();
    const char* before = c.pos;
    
    c.skip_form(DW_FORM::addr);
    
    ASSERT_EQ(c.pos, before + 8);
    TEST_PASS();
}

// =============================================================================
// Main
// =============================================================================

int main(int /*argc*/, char** /*argv*/) {
    std::cout << "=== DWARF5 Cursor Unit Tests ===" << std::endl;
    std::cout << std::endl;
    
    // Tests run automatically via static initialization
    
    std::cout << std::endl;
    std::cout << "=== Summary ===" << std::endl;
    std::cout << "Passed: " << tests_passed << std::endl;
    std::cout << "Failed: " << tests_failed << std::endl;
    
    return tests_failed > 0 ? 1 : 0;
}
