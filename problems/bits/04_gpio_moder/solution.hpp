#pragma once

#include <cstdint>

enum class PinMode : std::uint32_t {
    Input     = 0b00,
    Output    = 0b01,
    Alternate = 0b10,
    Analog    = 0b11,
};

inline void set_mode (std::uint32_t& moder, unsigned pin, PinMode mode) {
    // TODO
}
