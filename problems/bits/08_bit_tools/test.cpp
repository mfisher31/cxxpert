#include CXXPERT_SUBMISSION

#include <cstdint>
#include <gtest/gtest.h>
#include <initializer_list>

TEST (MaskPos, Examples) {
    EXPECT_EQ (mask_pos (0b11u << 10), 10u);
    EXPECT_EQ (mask_pos (0xF0), 4u);
}

TEST (MaskPos, Edges) {
    EXPECT_EQ (mask_pos (0x1), 0u);
    EXPECT_EQ (mask_pos (0xFFFF'FFFF), 0u);
    EXPECT_EQ (mask_pos (0x8000'0000), 31u);
}

TEST (MaskPos, EverySingleBit) {
    for (unsigned n = 0; n < 32; ++n)
        EXPECT_EQ (mask_pos (std::uint32_t { 1 } << n), n) << "n = " << n;
}

TEST (CountHigh, Values) {
    EXPECT_EQ (count_high (0), 0u);
    EXPECT_EQ (count_high (0b1010), 2u);
    EXPECT_EQ (count_high (0x8001), 2u);
    EXPECT_EQ (count_high (0xFFFF), 16u);
}

TEST (ValidPrescaler, PowersOfTwoUpTo512) {
    for (unsigned p = 1; p <= 512; p *= 2)
        EXPECT_TRUE (valid_prescaler (p)) << "p = " << p;
}

TEST (ValidPrescaler, Rejects) {
    for (unsigned p : { 0u, 3u, 6u, 48u, 100u, 511u, 513u, 1024u, 0x8000'0000u })
        EXPECT_FALSE (valid_prescaler (p)) << "p = " << p;
}

// constexpr variables: compiles only if the functions work at compile time.
TEST (BitTools, CompileTime) {
    constexpr auto pos   = mask_pos (0b11u << 10);
    constexpr auto count = count_high (0xFFFF);
    constexpr bool valid = valid_prescaler (256);
    EXPECT_EQ (pos, 10u);
    EXPECT_EQ (count, 16u);
    EXPECT_TRUE (valid);
}
