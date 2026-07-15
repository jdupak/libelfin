/*
 * Unit tests for DWARF5 range-list decoding.
 */

#include "../../dwarf/internal.hh"
#include "../../dwarf/dwarf++.hh"

#include <cstdint>
#include <iostream>
#include <memory>
#include <sstream>
#include <vector>

using namespace dwarf;

static int tests_passed = 0;
static int tests_failed = 0;

template<typename T>
std::string stringify(const T &value)
{
    std::ostringstream out;
    out << value;
    return out.str();
}

#define ASSERT_EQ(actual, expected) \
    do { \
        auto actual_value = (actual); \
        auto expected_value = (expected); \
        if (actual_value != expected_value) { \
            std::cerr << "FAIL: " << __func__ << ":" << __LINE__ \
                      << " - Expected " << stringify(expected_value) \
                      << ", got " << stringify(actual_value) << std::endl; \
            tests_failed++; \
            return; \
        } \
    } while (0)

#define ASSERT_TRUE(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "FAIL: " << __func__ << ":" << __LINE__ \
                      << " - Condition failed: " << #condition << std::endl; \
            tests_failed++; \
            return; \
        } \
    } while (0)

#define ASSERT_THROWS(expression, exception_type) \
    do { \
        bool caught = false; \
        try { \
            expression; \
        } catch (const exception_type &) { \
            caught = true; \
        } \
        if (!caught) { \
            std::cerr << "FAIL: " << __func__ << ":" << __LINE__ \
                      << " - Expected " << #exception_type << std::endl; \
            tests_failed++; \
            return; \
        } \
    } while (0)

#define TEST_PASS() \
    do { \
        std::cout << "PASS: " << __func__ << std::endl; \
        tests_passed++; \
    } while (0)

static void append_u32(std::vector<uint8_t> &data, uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8)
        data.push_back((value >> shift) & 0xff);
}

static std::shared_ptr<section>
make_section(section_type type, const std::vector<uint8_t> &data,
             unsigned addr_size)
{
    return std::make_shared<section>(
        type, data.data(), data.size(), byte_order::lsb,
        format::dwarf32, addr_size);
}

void test_rnglists_direct_addresses()
{
    std::vector<uint8_t> data = {
        static_cast<uint8_t>(DW_RLE::base_address)
    };
    append_u32(data, 0x1000);
    data.push_back(static_cast<uint8_t>(DW_RLE::offset_pair));
    data.push_back(0x10);
    data.push_back(0x20);
    data.push_back(static_cast<uint8_t>(DW_RLE::start_end));
    append_u32(data, 0x2000);
    append_u32(data, 0x2100);
    data.push_back(static_cast<uint8_t>(DW_RLE::start_length));
    append_u32(data, 0x3000);
    data.push_back(0x20);
    data.push_back(static_cast<uint8_t>(DW_RLE::end_of_list));

    rangelist ranges(
        make_section(section_type::rnglists, data, 4), 0, 4, 0);
    auto it = ranges.begin();

    ASSERT_TRUE(it != ranges.end());
    ASSERT_EQ(it->low, 0x1010u);
    ASSERT_EQ(it->high, 0x1020u);
    ++it;
    ASSERT_EQ(it->low, 0x2000u);
    ASSERT_EQ(it->high, 0x2100u);
    ++it;
    ASSERT_EQ(it->low, 0x3000u);
    ASSERT_EQ(it->high, 0x3020u);
    ++it;
    ASSERT_TRUE(it == ranges.end());

    TEST_PASS();
}

void test_rnglists_indexed_addresses()
{
    std::vector<uint8_t> addr_data(4, 0);
    append_u32(addr_data, 0x1000);
    append_u32(addr_data, 0x2000);
    append_u32(addr_data, 0x3000);

    std::vector<uint8_t> data = {
        static_cast<uint8_t>(DW_RLE::base_addressx), 0,
        static_cast<uint8_t>(DW_RLE::offset_pair), 0x10, 0x20,
        static_cast<uint8_t>(DW_RLE::startx_endx), 1, 2,
        static_cast<uint8_t>(DW_RLE::startx_length), 2, 0x10,
        static_cast<uint8_t>(DW_RLE::end_of_list)
    };

    rangelist ranges(
        make_section(section_type::rnglists, data, 4), 0, 4, 0,
        make_section(section_type::addr, addr_data, 4), 4);
    auto it = ranges.begin();

    ASSERT_EQ(it->low, 0x1010u);
    ASSERT_EQ(it->high, 0x1020u);
    ++it;
    ASSERT_EQ(it->low, 0x2000u);
    ASSERT_EQ(it->high, 0x3000u);
    ++it;
    ASSERT_EQ(it->low, 0x3000u);
    ASSERT_EQ(it->high, 0x3010u);
    ++it;
    ASSERT_TRUE(it == ranges.end());

    TEST_PASS();
}

void test_legacy_ranges_unchanged()
{
    rangelist ranges({ { 0x1000, 0x1100 }, { 0x2000, 0x2200 } });

    ASSERT_TRUE(ranges.contains(0x1080));
    ASSERT_TRUE(ranges.contains(0x2100));
    ASSERT_TRUE(!ranges.contains(0x1800));

    TEST_PASS();
}

void test_segmented_rnglists_rejected()
{
    std::vector<uint8_t> data = {
        static_cast<uint8_t>(DW_RLE::base_address),
        0, 0, 0, 0,
        static_cast<uint8_t>(DW_RLE::end_of_list)
    };
    auto sec = make_section(section_type::rnglists, data, 4);
    sec->segment_selector_size = 1;
    rangelist ranges(sec, 0, 4, 0);

    ASSERT_THROWS(ranges.begin(), format_error);
    TEST_PASS();
}

int main()
{
    std::cout << "=== DWARF5 Range List Unit Tests ===" << std::endl;

    test_rnglists_direct_addresses();
    test_rnglists_indexed_addresses();
    test_legacy_ranges_unchanged();
    test_segmented_rnglists_rejected();

    std::cout << "\n=== Summary ===" << std::endl;
    std::cout << "Passed: " << tests_passed << std::endl;
    std::cout << "Failed: " << tests_failed << std::endl;
    return tests_failed > 0 ? 1 : 0;
}
