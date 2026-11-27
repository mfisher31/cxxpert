#include CXXPERT_SUBMISSION

#include <cstdint>
#include <gtest/gtest.h>
#include <initializer_list>
#include <utility>

TEST (SetMode, Example) {
    std::uint32_t moder = 0xA800'0000;
    set_mode (moder, 5, PinMode::Output);
    set_mode (moder, 13, PinMode::Analog);
    set_mode (moder, 15, PinMode::Input);
    EXPECT_EQ (moder, 0x2C00'0400u);
}

TEST (SetMode, EachModeOnPin0) {
    for (auto [mode, expected] : { std::pair { PinMode::Input, 0b00u },
                                   std::pair { PinMode::Output, 0b01u },
                                   std::pair { PinMode::Alternate, 0b10u },
                                   std::pair { PinMode::Analog, 0b11u } }) {
        std::uint32_t moder = 0;
        set_mode (moder, 0, mode);
        EXPECT_EQ (moder, expected);
    }
}

TEST (SetMode, Pin15UsesTopBits) {
    std::uint32_t moder = 0;
    set_mode (moder, 15, PinMode::Analog);
    EXPECT_EQ (moder, 0xC000'0000u);
}

TEST (SetMode, ClearsOldModeBits) {
    std::uint32_t moder = 0xFFFF'FFFF;
    set_mode (moder, 7, PinMode::Input);
    EXPECT_EQ (moder, 0xFFFF'3FFFu);

    moder = 0xFFFF'FFFF;
    set_mode (moder, 7, PinMode::Output);
    EXPECT_EQ (moder, 0xFFFF'7FFFu);
}

TEST (SetMode, OtherPinsUnchanged) {
    for (unsigned pin = 0; pin < 16; ++pin) {
        std::uint32_t moder = 0x5A5A'5A5A;
        set_mode (moder, pin, PinMode::Analog);
        const std::uint32_t others = ~(std::uint32_t { 0b11 } << (pin * 2));
        EXPECT_EQ (moder & others, 0x5A5A'5A5Au & others) << "pin " << pin;
        EXPECT_EQ ((moder >> (pin * 2)) & 0b11, 0b11u) << "pin " << pin;
    }
}
