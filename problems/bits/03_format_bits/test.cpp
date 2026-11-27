#include CXXPERT_SUBMISSION

#include <cstdint>
#include <gtest/gtest.h>
#include <string>

TEST (FormatBits, Uint8) {
    EXPECT_EQ (format_bits (std::uint8_t { 5 }), "0b00000101");
    EXPECT_EQ (format_bits (std::uint8_t { 0 }), "0b00000000");
    EXPECT_EQ (format_bits (std::uint8_t { 0xFF }), "0b11111111");
}

TEST (FormatBits, Uint16) {
    EXPECT_EQ (format_bits (std::uint16_t { 0 }), "0b0000000000000000");
    EXPECT_EQ (format_bits (std::uint16_t { 0x8001 }), "0b1000000000000001");
}

TEST (FormatBits, Uint32FullWidth) {
    EXPECT_EQ (format_bits (std::uint32_t { 5 }), "0b" + std::string (29, '0') + "101");
    EXPECT_EQ (format_bits (std::uint32_t { 0x8000'0000 }), "0b1" + std::string (31, '0'));
}

TEST (FormatBits, Uint64) {
    EXPECT_EQ (format_bits (std::uint64_t { 1 } << 63), "0b1" + std::string (63, '0'));
}

TEST (FormatBits, NegativeSigned) {
    EXPECT_EQ (format_bits (std::int8_t { -3 }), "0b11111101");
    EXPECT_EQ (format_bits (std::int8_t { -128 }), "0b10000000");
    EXPECT_EQ (format_bits (std::int32_t { -1 }), "0b" + std::string (32, '1'));
}

TEST (FormatBits, PositiveSigned) {
    EXPECT_EQ (format_bits (std::int8_t { 127 }), "0b01111111");
    EXPECT_EQ (format_bits (std::int16_t { 1 }), "0b0000000000000001");
}
