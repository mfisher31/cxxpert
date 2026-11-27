#include CXXPERT_SUBMISSION

#include <cstdint>
#include <gtest/gtest.h>

TEST (SetBit, Examples) {
    EXPECT_EQ (set_bit (0b1101, 1), 0b1111u);
    EXPECT_EQ (set_bit (0, 0), 0x1u);
}

TEST (SetBit, Bit31) {
    EXPECT_EQ (set_bit (0, 31), 0x8000'0000u);
}

TEST (SetBit, AlreadySetIsUnchanged) {
    EXPECT_EQ (set_bit (0b1111, 2), 0b1111u);
    EXPECT_EQ (set_bit (0xFFFF'FFFF, 31), 0xFFFF'FFFFu);
}

TEST (SetBit, EveryPosition) {
    for (unsigned n = 0; n < 32; ++n)
        EXPECT_EQ (set_bit (0, n), std::uint32_t { 1 } << n) << "n = " << n;
}

TEST (ClearBit, Examples) {
    EXPECT_EQ (clear_bit (0b1111, 2), 0b1011u);
    EXPECT_EQ (clear_bit (0b1111, 3), 0b0111u);
    EXPECT_EQ (clear_bit (0b1111, 0), 0b1110u);
}

TEST (ClearBit, Bit31) {
    EXPECT_EQ (clear_bit (0xFFFF'FFFF, 31), 0x7FFF'FFFFu);
}

TEST (ClearBit, AlreadyClearIsUnchanged) {
    EXPECT_EQ (clear_bit (0b1011, 2), 0b1011u);
    EXPECT_EQ (clear_bit (0, 31), 0u);
}

TEST (ToggleBit, Examples) {
    EXPECT_EQ (toggle_bit (0b0111, 3), 0b1111u);
    EXPECT_EQ (toggle_bit (0b1111, 0), 0b1110u);
}

TEST (ToggleBit, Bit31BothWays) {
    EXPECT_EQ (toggle_bit (0, 31), 0x8000'0000u);
    EXPECT_EQ (toggle_bit (0x8000'0000, 31), 0u);
}

TEST (ToggleBit, TwiceIsIdentity) {
    for (unsigned n = 0; n < 32; ++n)
        EXPECT_EQ (toggle_bit (toggle_bit (0xDEAD'BEEF, n), n), 0xDEAD'BEEFu) << "n = " << n;
}

TEST (TestBit, Examples) {
    EXPECT_TRUE (test_bit (0b1111, 0));
    EXPECT_FALSE (test_bit (0b1011, 2));
    EXPECT_TRUE (test_bit (0b1011, 3));
}

TEST (TestBit, Bit31) {
    EXPECT_TRUE (test_bit (0x8000'0000, 31));
    EXPECT_FALSE (test_bit (0x7FFF'FFFF, 31));
}

TEST (TestBit, OnlyThatBitMatters) {
    for (unsigned n = 0; n < 32; ++n) {
        const std::uint32_t one = std::uint32_t { 1 } << n;
        EXPECT_TRUE (test_bit (one, n)) << "n = " << n;
        EXPECT_FALSE (test_bit (~one, n)) << "n = " << n;
    }
}

// Each result is a constexpr variable, so this only compiles if the
// functions are usable at compile time. The values are checked at runtime
// so a wrong answer is a failing test, not a build error.
TEST (BitOps, CompileTime) {
    constexpr auto s = set_bit (0b1101, 1);
    constexpr auto c = clear_bit (0b1111, 2);
    constexpr auto t = toggle_bit (0b1111, 0);
    constexpr bool b = test_bit (0b1000, 3);
    EXPECT_EQ (s, 0b1111u);
    EXPECT_EQ (c, 0b1011u);
    EXPECT_EQ (t, 0b1110u);
    EXPECT_TRUE (b);
}
