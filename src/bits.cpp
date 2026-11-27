
#include <concepts>
#include <cstdint>
#include <format>
#include <iostream>

namespace {

template <std::unsigned_integral T>
void log_bits (T value) {
    std::cout << std::format ("{0:#0{1}b}\n", std::make_unsigned_t<T> (value), 2 + (sizeof (T) * 8));
}

// set_bit, clear_bit, toggle_bit, test_bit, read_field and write_field moved to
// problems/bits/01_bit_ops and 02_fields (solution.hpp), where gtest checks them.

} // namespace

int main() {
    constexpr uint8_t all_ones { 0xff };
    log_bits (uint32_t { all_ones & ~(7 << 1) });
    return 0;
}
