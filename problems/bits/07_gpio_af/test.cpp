#include CXXPERT_SUBMISSION

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>

// Copy a volatile register into a plain value for EXPECT_EQ.
static std::uint32_t value_of (const volatile std::uint32_t& reg) { return reg; }

TEST (GpioRegs, LayoutMatchesHardware) {
    EXPECT_EQ (offsetof (GpioRegs, ODR), 0x14u);
    EXPECT_EQ (offsetof (GpioRegs, BSRR), 0x18u);
    EXPECT_EQ (offsetof (GpioRegs, AFR), 0x20u);
    EXPECT_EQ (sizeof (GpioRegs), 0x28u);
}

TEST (SetAf, Example) {
    GpioRegs regs {};
    set_af (regs, 2, 7);
    set_af (regs, 10, 7);
    EXPECT_EQ (value_of (regs.AFR[0]), 0x0000'0700u);
    EXPECT_EQ (value_of (regs.AFR[1]), 0x0000'0700u);
}

TEST (SetAf, BoundaryPins) {
    GpioRegs regs {};
    set_af (regs, 0, 1);
    set_af (regs, 7, 15);
    set_af (regs, 8, 2);
    set_af (regs, 15, 9);
    EXPECT_EQ (value_of (regs.AFR[0]), 0xF000'0001u);
    EXPECT_EQ (value_of (regs.AFR[1]), 0x9000'0002u);
}

TEST (SetAf, ReplacesOldValue) {
    GpioRegs regs {};
    regs.AFR[0] = 0xFFFF'FFFF;
    set_af (regs, 3, 0);
    EXPECT_EQ (value_of (regs.AFR[0]), 0xFFFF'0FFFu);
    set_af (regs, 3, 5);
    EXPECT_EQ (value_of (regs.AFR[0]), 0xFFFF'5FFFu);
}

TEST (SetAf, TouchesOnlyAfr) {
    GpioRegs regs {};
    regs.MODER = 0x1111'1111;
    regs.ODR   = 0x2222;
    set_af (regs, 4, 7);
    set_af (regs, 12, 7);
    EXPECT_EQ (value_of (regs.MODER), 0x1111'1111u);
    EXPECT_EQ (value_of (regs.ODR), 0x2222u);
}
