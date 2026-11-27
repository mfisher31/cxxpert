#include CXXPERT_SUBMISSION

#include <cstdint>
#include <gtest/gtest.h>
#include <initializer_list>
#include <ostream>

// So gtest can print a Frame when a test fails.
std::ostream& operator<< (std::ostream& os, const Frame& f) {
    return os << "{ type " << int (f.type) << ", id " << f.id << ", payload " << f.payload << " }";
}

TEST (PackFrame, Example) {
    EXPECT_EQ (pack_frame ({ .type = 0xA, .id = 0x123, .payload = 0xBEEF }), 0xA123'BEEFu);
}

TEST (PackFrame, EachFieldAlone) {
    EXPECT_EQ (pack_frame ({ .type = 0xF, .id = 0, .payload = 0 }), 0xF000'0000u);
    EXPECT_EQ (pack_frame ({ .type = 0, .id = 0xFFF, .payload = 0 }), 0x0FFF'0000u);
    EXPECT_EQ (pack_frame ({ .type = 0, .id = 0, .payload = 0xFFFF }), 0x0000'FFFFu);
}

TEST (PackFrame, OversizedFieldsDoNotSpill) {
    EXPECT_EQ (pack_frame ({ .type = 0x1F, .id = 0, .payload = 0 }), 0xF000'0000u);
    EXPECT_EQ (pack_frame ({ .type = 0, .id = 0x1FFF, .payload = 0 }), 0x0FFF'0000u);
}

TEST (UnpackFrame, Example) {
    EXPECT_EQ (unpack_frame (0xA123'BEEF), (Frame { 0xA, 0x123, 0xBEEF }));
}

TEST (UnpackFrame, Extremes) {
    EXPECT_EQ (unpack_frame (0), (Frame { 0, 0, 0 }));
    EXPECT_EQ (unpack_frame (0xFFFF'FFFF), (Frame { 0xF, 0xFFF, 0xFFFF }));
}

TEST (Frame, RoundTrip) {
    for (std::uint32_t word : { 0x0000'0000u, 0x1234'5678u, 0xDEAD'BEEFu, 0x8000'0001u, 0xFFFF'FFFFu })
        EXPECT_EQ (pack_frame (unpack_frame (word)), word) << std::hex << word;
}
