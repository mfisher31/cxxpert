#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iostream>
#include <iterator>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// CRC-16/CCITT-FALSE checksum.
//
// A CRC treats the input bits as one long binary polynomial and returns
// the remainder after dividing it by a fixed generator polynomial, using
// XOR in place of subtraction. Changing even one bit of the input changes
// the remainder, so the receiver can recompute the CRC and compare it with
// the transmitted one to detect corruption.
//
// Parameters:
//   poly   0x1021  (x^16 + x^12 + x^5 + 1)
//   init   0xFFFF
//   no input/output reflection, no final XOR
//   check  crc16("123456789") == 0x29B1
//
// Each byte is XORed into the high 8 bits of the register. Then, for each
// of the 8 bits: if the top bit is set, shift left and XOR in the poly
// (that "subtracts" the generator); otherwise just shift left.
constexpr std::uint16_t crc16 (std::span<std::byte> bytes) {
    uint16_t crc { 0xffff };
    constexpr uint16_t poly { 0x1021 };

    for (const auto b : bytes) {
        const auto byte = static_cast<uint16_t> (b);
        crc ^= (byte << 8);
        for (uint16_t i = 0; i < 8; ++i) {
            if ((crc & 0x8000) != 0) // if top bit set (0b1000'0000'0000'0000)
                crc = (crc << 1u) ^ poly;
            else
                crc = (crc << 1u);
        }
    }

    return crc;
}

// TODO: table-driven CRC-16 (docs/crc_cobs.md, section 1.5 and exercise 5).
//
//   table[n] = result of running the 8-bit inner loop above on (n << 8)
//   crc      = (crc << 8) ^ table[(crc >> 8) ^ byte]    // one step per byte
//
// Build the table with a consteval generator and keep it in a constexpr variable:
//
//   consteval std::array<std::uint16_t, 256> make_crc16_table();
//   constexpr auto crc16_table = make_crc16_table();
//
// consteval: the generator can only run at compile time, so no runtime cost.
// constexpr on the variable: the result is stored in the binary, not copied in
// at startup. Keep crc16 itself constexpr (not consteval), since it must also
// run at runtime on received data.
//
// Checks: static_assert(crc16_table[0] == 0x0000 && crc16_table[1] == 0x1021),
// and the table version must match crc16 on "123456789" (0x29B1) and random data.

std::vector<uint8_t> cobs_encode (const std::vector<uint8_t>& input) {
    std::vector<uint8_t> out (1, 0);
    uint8_t code  = 0x01;
    uint32_t slot = 0;
    for (size_t i = 0; i < input.size(); ++i) {
        const auto byte = input[i];
        if (byte == 0x00) {
            out[slot] = code;
            slot      = out.size();
            out.push_back (0);
            code = 0x01;
        } else {
            out.push_back (byte);
            if (++code == 0xFF) {
                out[slot] = code;
                if (i + 1 < input.size()) {
                    // more data, open another slot.
                    slot = out.size();
                    out.push_back (0);
                    code = 0x01;
                }
            }
        }
    }
    out[slot] = code;
    return out;
}

std::vector<uint8_t> cobs_decode (const std::vector<uint8_t>& input) {
    // Valid COBS never contains a zero, in a code byte or in the data.
    if (std::ranges::find (input, 0x00) != input.end())
        return {};

    std::vector<uint8_t> out;
    uint16_t code = 0x00;
    size_t i      = 0;
    while (i < input.size()) {
        code = input[i];
        if (code == 0x00)
            return {};
        ++i;

        if (i + code - 1 > input.size())
            return {};

        std::ranges::copy_n (input.begin() + i,
                             code - 1,
                             std::back_inserter (out));
        i += code - 1;

        // Each group except 0xFF groups and the last one ended with a zero.
        if (code != 0xFF && i < input.size())
            out.push_back (0x00);
    }
    return out;
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace test {

int failures = 0;

void check (bool ok, std::string_view name, std::string_view detail = {}) {
    if (! ok)
        ++failures;
    std::cout << (ok ? "PASS  " : "FAIL  ") << name;
    if (! ok && ! detail.empty())
        std::cout << "\n      " << detail;
    std::cout << '\n';
}

// Bytes of a string, without the null terminator.
std::vector<std::byte> bytes_of (std::string_view s) {
    std::vector<std::byte> out;
    for (char c : s)
        out.push_back (std::byte (static_cast<unsigned char> (c)));
    return out;
}

// Inclusive range of byte values, e.g. seq(1, 0xFE).
std::vector<uint8_t> seq (int first, int last) {
    std::vector<uint8_t> out;
    for (int i = first; i <= last; ++i)
        out.push_back (static_cast<uint8_t> (i));
    return out;
}

std::vector<uint8_t> concat (std::vector<uint8_t> a, const std::vector<uint8_t>& b) {
    a.insert (a.end(), b.begin(), b.end());
    return a;
}

// Hex dump, eliding the middle of long buffers.
std::string hex (const std::vector<uint8_t>& v) {
    std::string s = std::format ("[{} bytes]", v.size());
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (v.size() > 12 && i == 4) {
            s += " ..";
            i = v.size() - 4;
        }
        s += std::format (" {:02X}", v[i]);
    }
    return s;
}

// --- CRC ------------------------------------------------------------------

// crc16 is constexpr, so the check value can be verified at compile time.
static_assert ([] {
    std::array<std::byte, 9> a {};
    for (std::size_t i = 0; i < a.size(); ++i)
        a[i] = std::byte (0x31 + i);
    return crc16 (a);
}() == 0x29B1);

void crc_check_value() {
    auto b   = bytes_of ("123456789");
    auto crc = crc16 (b);
    check (crc == 0x29B1, "crc16(\"123456789\") == 0x29B1", std::format ("got 0x{:04X}", crc));
}

void crc_empty() {
    std::vector<std::byte> b;
    auto crc = crc16 (b);
    check (crc == 0xFFFF, "crc16(empty) == init 0xFFFF", std::format ("got 0x{:04X}", crc));
}

void crc_null_terminator() {
    // "123456789" as a literal is 10 bytes including '\0'.
    auto b   = bytes_of (std::string_view ("123456789", 10));
    auto crc = crc16 (b);
    check (crc == 0x044B, "crc16 with trailing '\\0' == 0x044B", std::format ("got 0x{:04X}", crc));
}

void crc_residue() {
    auto b = bytes_of ("123456789");
    b.push_back (std::byte { 0x29 });
    b.push_back (std::byte { 0xB1 });
    auto crc = crc16 (b);
    check (crc == 0x0000, "crc16(data + crc, high byte first) == 0", std::format ("got 0x{:04X}", crc));
}

void crc_detects_single_bit_flips() {
    const auto original = bytes_of ("123456789");
    auto copy           = original; // crc16 takes a non-const span
    const auto good     = crc16 (copy);
    int missed          = 0;
    for (std::size_t i = 0; i < original.size(); ++i) {
        for (int bit = 0; bit < 8; ++bit) {
            auto b = original;
            b[i] ^= std::byte (1u << bit);
            if (crc16 (b) == good)
                ++missed;
        }
    }
    check (missed == 0, "crc16 detects all 72 single-bit flips", std::format ("{} flips went undetected", missed));
}

// --- COBS -----------------------------------------------------------------

// Checks both directions: encode(input) == expected and decode(expected) == input.
void cobs_vector (std::string_view name,
                  const std::vector<uint8_t>& input,
                  const std::vector<uint8_t>& expected) {
    auto got = cobs_encode (input);
    check (got == expected, std::format ("cobs_encode {}", name), std::format ("expected {}\n      got      {}", hex (expected), hex (got)));

    auto back = cobs_decode (expected);
    check (back == input, std::format ("cobs_decode {}", name), std::format ("expected {}\n      got      {}", hex (input), hex (back)));
}

// Invalid frames must decode to an empty vector.
void cobs_decode_rejects (std::string_view name, const std::vector<uint8_t>& frame) {
    auto got = cobs_decode (frame);
    check (got.empty(), std::format ("cobs_decode rejects {}", name), std::format ("got {}", hex (got)));
}

void cobs_decode_malformed() {
    cobs_decode_rejects ("00 (zero code)", { 0x00 });
    cobs_decode_rejects ("03 11 00 (zero in data)", { 0x03, 0x11, 0x00 });
    cobs_decode_rejects ("02 11 00 01 (zero between groups)", { 0x02, 0x11, 0x00, 0x01 });
    cobs_decode_rejects ("05 11 22 (truncated)", { 0x05, 0x11, 0x22 });
    cobs_decode_rejects ("02 (truncated, 1 byte)", { 0x02 });
    cobs_decode_rejects ("03 11 22 05 33 (truncated last group)", { 0x03, 0x11, 0x22, 0x05, 0x33 });
    cobs_decode_rejects ("FF + 253 bytes (truncated FF group)", concat ({ 0xFF }, seq (0x01, 0xFD)));
}

void cobs_vectors() {
    cobs_vector ("(empty)", {}, { 0x01 });
    cobs_vector ("00", { 0x00 }, { 0x01, 0x01 });
    cobs_vector ("00 00", { 0x00, 0x00 }, { 0x01, 0x01, 0x01 });
    cobs_vector ("11 22 00 33", { 0x11, 0x22, 0x00, 0x33 }, { 0x03, 0x11, 0x22, 0x02, 0x33 });
    cobs_vector ("11 22 33 44", { 0x11, 0x22, 0x33, 0x44 }, { 0x05, 0x11, 0x22, 0x33, 0x44 });
    cobs_vector ("11 00 00 00", { 0x11, 0x00, 0x00, 0x00 }, { 0x02, 0x11, 0x01, 0x01, 0x01 });
    cobs_vector ("01..FE (254 bytes)",
                 seq (0x01, 0xFE),
                 concat ({ 0xFF }, seq (0x01, 0xFE)));
    cobs_vector ("00 01..FE (255 bytes)",
                 concat ({ 0x00 }, seq (0x01, 0xFE)),
                 concat ({ 0x01, 0xFF }, seq (0x01, 0xFE)));
    cobs_vector ("01..FF (255 bytes)",
                 seq (0x01, 0xFF),
                 concat (concat ({ 0xFF }, seq (0x01, 0xFE)), { 0x02, 0xFF }));
}

// Random inputs, about 1 in 4 bytes zero: output must contain no zeros,
// stay within the overhead bound n + n/254 + 1, and decode back to the input.
void cobs_random_properties() {
    std::mt19937 rng (12345); // fixed seed so failures are reproducible
    std::uniform_int_distribution<int> len_dist (0, 1000);
    std::uniform_int_distribution<int> byte_dist (0, 255);
    std::bernoulli_distribution zero (0.25);

    int has_zero = 0, too_long = 0, bad_round_trip = 0;
    for (int trial = 0; trial < 500; ++trial) {
        std::vector<uint8_t> in (len_dist (rng));
        for (auto& b : in)
            b = zero (rng) ? 0 : static_cast<uint8_t> (byte_dist (rng));

        auto out = cobs_encode (in);
        if (std::ranges::find (out, 0) != out.end())
            ++has_zero;
        if (out.size() > in.size() + in.size() / 254 + 1)
            ++too_long;
        if (cobs_decode (out) != in)
            ++bad_round_trip;
    }
    check (has_zero == 0, "cobs_encode output never contains 0x00 (500 random inputs)", std::format ("{} outputs contained a zero", has_zero));
    check (too_long == 0, "cobs_encode output size <= n + n/254 + 1 (500 random inputs)", std::format ("{} outputs were too long", too_long));
    check (bad_round_trip == 0, "cobs_decode(cobs_encode(x)) == x (500 random inputs)", std::format ("{} round trips failed", bad_round_trip));
}

} // namespace test

int main() {
    test::crc_check_value();
    test::crc_empty();
    test::crc_null_terminator();
    test::crc_residue();
    test::crc_detects_single_bit_flips();
    test::cobs_vectors();
    test::cobs_decode_malformed();
    test::cobs_random_properties();

    std::cout << '\n'
              << (test::failures == 0 ? "All tests passed." : std::format ("{} test(s) failed.", test::failures))
              << '\n';
    return test::failures == 0 ? 0 : 1;
}