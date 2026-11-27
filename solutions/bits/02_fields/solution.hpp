#pragma once

#include <cstdint>

constexpr std::uint32_t mask (uint32_t width) {
    return width < 32 ? (1u << width) - 1u : ~0x00u;
}

constexpr std::uint32_t read_field (std::uint32_t reg, unsigned pos, unsigned width) {
    return (reg >> pos) & mask (width);
}

constexpr std::uint32_t write_field (std::uint32_t reg, unsigned pos, unsigned width, std::uint32_t value) {
    auto m = mask (width);
    return (reg & ~(m << pos)) | ((value & m) << pos);
}
