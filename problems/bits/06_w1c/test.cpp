#include CXXPERT_SUBMISSION

#include <cstdint>
#include <gtest/gtest.h>

TEST (W1c, ClearOneFlag) {
    std::uint32_t sr = RXNE | TC | ORE;
    w1c_write (sr, TC);
    EXPECT_EQ (sr, RXNE | ORE);
}

TEST (W1c, ZeroWriteChangesNothing) {
    std::uint32_t sr = RXNE | TC | ORE;
    w1c_write (sr, 0);
    EXPECT_EQ (sr, RXNE | TC | ORE);
}

TEST (W1c, ClearingAClearFlagDoesNothing) {
    std::uint32_t sr = RXNE;
    w1c_write (sr, ORE);
    EXPECT_EQ (sr, RXNE);
}

TEST (W1c, NeverSetsBits) {
    std::uint32_t sr = 0;
    w1c_write (sr, 0xFFFF'FFFF);
    EXPECT_EQ (sr, 0u);
}

TEST (W1c, ClearSeveral) {
    std::uint32_t sr = RXNE | TC | ORE;
    w1c_write (sr, RXNE | ORE);
    EXPECT_EQ (sr, TC);
}

TEST (W1c, OrEqualsBugWipesEveryFlag) {
    std::uint32_t sr = RXNE | TC | ORE;
    w1c_write (sr, sr | TC);
    EXPECT_EQ (sr, 0u) << "read-modify-write on a W1C register clears every set flag";
}
