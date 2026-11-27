#include CXXPERT_SUBMISSION

#include <cstdint>
#include <gtest/gtest.h>

TEST (ReadField, Examples) {
    EXPECT_EQ (read_field (0xABCD'1234, 8, 8), 0x12u);
    EXPECT_EQ (read_field (0b1101'1110, 4, 3), 0b101u);
}

TEST (ReadField, LowestAndHighestBits) {
    EXPECT_EQ (read_field (0x0000'0001, 0, 1), 1u);
    EXPECT_EQ (read_field (0x8000'0000, 31, 1), 1u);
    EXPECT_EQ (read_field (0xF000'0000, 28, 4), 0xFu);
}

TEST (ReadField, IgnoresNeighbours) {
    EXPECT_EQ (read_field (0xFFFF'FFFF, 4, 4), 0xFu);
    EXPECT_EQ (read_field (0xFFFF'FF0F, 4, 4), 0x0u);
}

TEST (ReadField, Width32) {
    EXPECT_EQ (read_field (0xDEAD'BEEF, 0, 32), 0xDEAD'BEEFu);
}

TEST (WriteField, Examples) {
    EXPECT_EQ (write_field (0xFFFF'FFFF, 4, 4, 0), 0xFFFF'FF0Fu);
    EXPECT_EQ (write_field (0, 28, 4, 0xF), 0xF000'0000u);
}

TEST (WriteField, ReplacesOldValue) {
    EXPECT_EQ (write_field (0b1101'1110, 4, 4, 0b0101), 0b0101'1110u);
    EXPECT_EQ (write_field (0b1101'1110, 0, 4, 0b0001), 0b1101'0001u);
}

TEST (WriteField, ValueTooLargeDoesNotSpill) {
    EXPECT_EQ (write_field (0, 4, 2, 0b111), 0b0011'0000u);
    EXPECT_EQ (write_field (0, 28, 4, 0xFF), 0xF000'0000u);
}

TEST (WriteField, PreservesOtherBits) {
    EXPECT_EQ (write_field (0x1234'5678, 8, 8, 0xAB), 0x1234'AB78u);
}

TEST (WriteField, Width32) {
    EXPECT_EQ (write_field (0x1234'5678, 0, 32, 0xCAFE'BABE), 0xCAFE'BABEu);
}

TEST (Fields, RoundTrip) {
    for (unsigned pos = 0; pos < 32; ++pos) {
        for (unsigned width = 1; pos + width <= 31; ++width) {
            const std::uint32_t value = 0x5555'5555u & ((std::uint32_t { 1 } << width) - 1);
            const auto reg            = write_field (0xA5A5'A5A5, pos, width, value);
            EXPECT_EQ (read_field (reg, pos, width), value) << "pos " << pos << " width " << width;
        }
    }
}
