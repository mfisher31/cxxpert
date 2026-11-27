#include CXXPERT_SUBMISSION

#include <cstdint>
#include <gtest/gtest.h>

TEST (PinHigh, Values) {
    EXPECT_EQ (pin_high (0), 0x0000'0001u);
    EXPECT_EQ (pin_high (9), 0x0000'0200u);
    EXPECT_EQ (pin_high (15), 0x0000'8000u);
}

TEST (PinLow, Values) {
    EXPECT_EQ (pin_low (0), 0x0001'0000u);
    EXPECT_EQ (pin_low (1), 0x0002'0000u);
    EXPECT_EQ (pin_low (15), 0x8000'0000u);
}

TEST (ApplyBsrr, Example) {
    std::uint32_t odr = 0x00FF;
    apply_bsrr (odr, pin_high (9) | pin_low (0) | pin_low (1));
    EXPECT_EQ (odr, 0x02FCu);
}

TEST (ApplyBsrr, ZeroWriteChangesNothing) {
    std::uint32_t odr = 0x1234;
    apply_bsrr (odr, 0);
    EXPECT_EQ (odr, 0x1234u);
}

TEST (ApplyBsrr, SetWins) {
    std::uint32_t odr = 0;
    apply_bsrr (odr, pin_high (3) | pin_low (3));
    EXPECT_EQ (odr, 0x0008u);

    odr = 0x0008;
    apply_bsrr (odr, pin_high (3) | pin_low (3));
    EXPECT_EQ (odr, 0x0008u);
}

TEST (ApplyBsrr, SetAndResetAllPins) {
    std::uint32_t odr = 0;
    apply_bsrr (odr, 0x0000'FFFF);
    EXPECT_EQ (odr, 0xFFFFu);
    apply_bsrr (odr, 0xFFFF'0000);
    EXPECT_EQ (odr, 0x0000u);
}

TEST (ApplyBsrr, AlreadyInStateIsUnchanged) {
    std::uint32_t odr = 0x0001;
    apply_bsrr (odr, pin_high (0));
    EXPECT_EQ (odr, 0x0001u);
    apply_bsrr (odr, pin_low (5));
    EXPECT_EQ (odr, 0x0001u);
}
