#pragma once

#include <cstdint>

constexpr std::uint32_t set_bit (std::uint32_t value, unsigned n) {
    return value | (1u << n);
}

constexpr std::uint32_t clear_bit (std::uint32_t value, unsigned n) {
    return value & ~(1u << n);
}

constexpr std::uint32_t toggle_bit (std::uint32_t value, unsigned n) {
    return value ^ (1u << n);
}

constexpr bool test_bit (std::uint32_t value, unsigned n) {
    // != 0 because the set bit on the right side will only be one if on bit 0
    // return (value & (1u << n)) != 0;

    // When shifting the value to test, then you can compare `== 1u`
    return ((value >> n) & 1u) == 1u;
}
