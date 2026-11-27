#pragma once

#include <cstdint>

struct GpioRegs {
    volatile std::uint32_t MODER;
    volatile std::uint32_t OTYPER;
    volatile std::uint32_t OSPEEDR;
    volatile std::uint32_t PUPDR;
    volatile std::uint32_t IDR;
    volatile std::uint32_t ODR;
    volatile std::uint32_t BSRR;
    volatile std::uint32_t LCKR;
    volatile std::uint32_t AFR[2];
};

inline void set_af (GpioRegs& regs, unsigned pin, unsigned af) {
    // TODO
}
