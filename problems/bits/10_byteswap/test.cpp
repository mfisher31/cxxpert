#include CXXPERT_SUBMISSION

#include <bit>
#include <cstdint>
#include <gtest/gtest.h>
#include <initializer_list>

TEST (Byteswap32, Example) {
    EXPECT_EQ (byteswap32 (0x1122'3344), 0x4433'2211u);
}

TEST (Byteswap32, SingleBytes) {
    EXPECT_EQ (byteswap32 (0x0000'00FF), 0xFF00'0000u);
    EXPECT_EQ (byteswap32 (0x0000'FF00), 0x00FF'0000u);
    EXPECT_EQ (byteswap32 (0x00FF'0000), 0x0000'FF00u);
    EXPECT_EQ (byteswap32 (0xFF00'0000), 0x0000'00FFu);
}

TEST (Byteswap32, Fixed) {
    EXPECT_EQ (byteswap32 (0), 0u);
    EXPECT_EQ (byteswap32 (0xFFFF'FFFF), 0xFFFF'FFFFu);
    EXPECT_EQ (byteswap32 (0xAAAA'AAAA), 0xAAAA'AAAAu);
}

TEST (Byteswap32, TwiceIsIdentity) {
    for (std::uint32_t x : { 0x1234'5678u, 0xDEAD'BEEFu, 0x8000'0001u })
        EXPECT_EQ (byteswap32 (byteswap32 (x)), x);
}

TEST (ToBigEndian, MatchesTarget) {
    if constexpr (std::endian::native == std::endian::little)
        EXPECT_EQ (to_big_endian (0x1122'3344), 0x4433'2211u);
    else
        EXPECT_EQ (to_big_endian (0x1122'3344), 0x1122'3344u);
}

// constexpr variable: compiles only if byteswap32 works at compile time.
TEST (Byteswap, CompileTime) {
    constexpr auto swapped = byteswap32 (0x1122'3344);
    EXPECT_EQ (swapped, 0x4433'2211u);
}
