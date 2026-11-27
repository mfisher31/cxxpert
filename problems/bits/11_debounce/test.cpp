#include CXXPERT_SUBMISSION

#include <gtest/gtest.h>
#include <string>
#include <string_view>

// Feed a string of '0'/'1' readings, return the debounced state after each.
static std::string feed (Debouncer& d, std::string_view readings) {
    std::string states;
    for (char c : readings)
        states += d.tick (c == '1') ? '1' : '0';
    return states;
}

TEST (Debouncer, StartsReleased) {
    Debouncer d;
    EXPECT_FALSE (d.pressed());
}

TEST (Debouncer, EightHighReadingsPress) {
    Debouncer d;
    EXPECT_EQ (feed (d, "11111111"), "00000001");
    EXPECT_TRUE (d.pressed());
}

TEST (Debouncer, SevenIsNotEnough) {
    Debouncer d;
    EXPECT_EQ (feed (d, "1111111"), "0000000");
    EXPECT_FALSE (d.pressed());
}

TEST (Debouncer, GlitchRestartsCount) {
    Debouncer d;
    EXPECT_EQ (feed (d, "1111011111111"), "0000000000001");
}

TEST (Debouncer, GlitchWhilePressedKeepsPressed) {
    Debouncer d;
    feed (d, "11111111");
    EXPECT_EQ (feed (d, "0110"), "1111");
    EXPECT_TRUE (d.pressed());
}

TEST (Debouncer, EightLowReadingsRelease) {
    Debouncer d;
    feed (d, "11111111");
    EXPECT_EQ (feed (d, "00000000"), "11111110");
    EXPECT_FALSE (d.pressed());
}

TEST (Debouncer, NoisyPressAndRelease) {
    Debouncer d;
    //                  bounce    stable high   bounce    stable low
    EXPECT_EQ (feed (d, "10110"
                        "11111111"
                        "01001"
                        "00000000"),
               "00000"
               "00000001"
               "11111"
               "11111110");
}
