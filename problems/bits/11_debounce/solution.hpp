#pragma once

#include <cstdint>

class Debouncer {
public:
    // Feed one raw reading. Returns the debounced state.
    bool tick (bool raw) {
        // TODO
        return {};
    }

    bool pressed() const { return pressed_; }

private:
    std::uint8_t history_ = 0;
    bool pressed_         = false;
};
