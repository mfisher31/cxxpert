#pragma once

#include <cstdint>

inline constexpr std::uint32_t ORE  = 1u << 3; // overrun error
inline constexpr std::uint32_t RXNE = 1u << 5; // receive register not empty
inline constexpr std::uint32_t TC   = 1u << 6; // transmission complete

inline void w1c_write (std::uint32_t& sr, std::uint32_t value) {
    // TODO
}
