#pragma once

#include <cstdint>

struct Frame {
    std::uint8_t type;     // 4 bits used
    std::uint16_t id;      // 12 bits used
    std::uint16_t payload; // 16 bits

    friend bool operator== (const Frame&, const Frame&) = default;
};

constexpr std::uint32_t pack_frame (Frame frame) {
    // TODO
    return {};
}

constexpr Frame unpack_frame (std::uint32_t word) {
    // TODO
    return {};
}
