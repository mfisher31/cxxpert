# CRC and COBS

Two small algorithms that are almost always used together to send packets over a byte stream such as UART, USB CDC, or a socket. **CRC** detects corrupted packets. **COBS** marks where each packet ends.

Neither is a standard library facility. The C++20 pieces used here are `std::span`, `std::byte` (`<cstddef>`), fixed-width integers (`<cstdint>`), and `constexpr`.

Examples were compiled with `clang++ -std=c++20 -Wall -Wextra -Wpedantic` (Apple clang 17). Outputs and errors quoted below are what it printed.

References:
- [Catalogue of parametrised CRC algorithms](https://reveng.sourceforge.io/crc-catalogue/16.htm) (the authority on CRC variants and check values)
- [Consistent Overhead Byte Stuffing (Wikipedia)](https://en.wikipedia.org/wiki/Consistent_Overhead_Byte_Stuffing)
- [std::byte](https://en.cppreference.com/w/cpp/types/byte), [std::span](https://en.cppreference.com/w/cpp/container/span)

---

# Part 1: Theory and reference

## 1.1 The problem: packets over a stream

A serial link delivers a continuous stream of bytes. It doesn't tell you where one message stops and the next starts, and it doesn't tell you if a byte got flipped on the way. A packet protocol has to solve both:

| Problem | Solution here |
|---|---|
| Where does a packet end? | COBS-encode it so it contains no `0x00`, then send `0x00` as the delimiter. |
| Did the packet arrive intact? | Append a CRC before encoding, and check it after decoding. |

The usual frame layout:

```
sender:   payload -> append CRC -> COBS encode -> append 0x00 -> wire
receiver: wire -> split on 0x00 -> COBS decode -> check CRC -> payload
```

## 1.2 What a CRC is

A cyclic redundancy check treats the input bits as one long binary polynomial and computes the **remainder after dividing it by a fixed generator polynomial**. The division uses XOR in place of subtraction, so there are no carries or borrows.

The remainder is the checksum. Its useful property is that common transmission errors (any single-bit error, any odd number of bit errors for most polynomials, any burst shorter than the CRC width) always change the remainder. The receiver recomputes the CRC and compares.

A CRC is **not** cryptographic. It catches accidents, not attackers.

## 1.3 CRC variants

"CRC-16" isn't one algorithm. A variant is defined by a set of parameters:

| Parameter | Meaning |
|---|---|
| width | Size of the result in bits (8, 16, 32). |
| poly | The generator polynomial, with the top bit left implicit. |
| init | Starting value of the register. |
| refin / refout | Whether bits are processed LSB-first (reflected) or MSB-first. |
| xorout | Value XORed into the result at the end. |
| check | The CRC of the ASCII bytes `"123456789"`. Used to test an implementation. |

Common variants (check values verified on this machine):

| Name | Width | Poly | Init | Reflected | Xorout | Check |
|---|---|---|---|---|---|---|
| CRC-8/SMBUS | 8 | `0x07` | `0x00` | no | `0x00` | `0xF4` |
| CRC-16/CCITT-FALSE | 16 | `0x1021` | `0xFFFF` | no | `0x0000` | `0x29B1` |
| CRC-32 (zlib, Ethernet) | 32 | `0x04C11DB7` | `0xFFFFFFFF` | yes | `0xFFFFFFFF` | `0xCBF43926` |

The poly `0x1021` stands for x¹⁶ + x¹² + x⁵ + 1. The x¹⁶ term is implied by the width.

Reflected variants are usually implemented with the reversed polynomial and a right shift. For CRC-32 the reversed poly is `0xEDB88320`.

**Start with CRC-16/CCITT-FALSE.** It isn't reflected and has no final XOR, so the code is the plainest.

## 1.4 The bitwise algorithm (CRC-16/CCITT-FALSE)

```
crc = 0xFFFF
for each input byte:
    crc ^= byte << 8              // feed the byte into the top 8 bits
    repeat 8 times:
        if crc & 0x8000:          // top bit set: "subtract" the poly
            crc = (crc << 1) ^ 0x1021
        else:
            crc = crc << 1
return crc
```

The inner loop processes the byte one bit at a time, so it always runs exactly 8 times.

**Integer promotion.** `crc << 1` on a `std::uint16_t` is computed as `int`, so the result can have bit 16 set. Assigning it back to a `std::uint16_t` truncates it to 16 bits, which is what you want. Don't keep the intermediate in an `int` or `auto` variable.

## 1.5 Table-driven CRC

The inner 8-bit loop depends only on the top byte of the register. So you can precompute the result for all 256 possible values once, and replace the inner loop with a table lookup:

```
crc = (crc << 8) ^ table[(crc >> 8) ^ byte]
```

This is several times faster. In C++20 the table can be built at compile time by a `constexpr` function that returns a `std::array<std::uint16_t, 256>`, so there is no startup cost and no hand-copied magic numbers.

## 1.6 Working with std::byte

`std::byte` (C++17, `<cstddef>`) is an `enum class` with underlying type `unsigned char`. It means "raw memory", not "small number". It supports only bitwise operators (`&`, `|`, `^`, `~`, `<<`, `>>`) with other `std::byte` values, not arithmetic or mixing with integers.

Mixing it with an integer doesn't compile:

```cpp
std::uint16_t c = 0;
c ^= b;   // b is a std::byte
```

```
error: invalid operands to binary expression ('std::uint16_t' (aka 'unsigned short') and 'std::byte')
```

Neither does initializing one from an int:

```cpp
std::vector<std::byte> v{0x31, 0x32};
```

```
error: no matching constructor for initialization of 'std::vector<std::byte>'
```

The conversions:

| Want | Write |
|---|---|
| int to byte | `std::byte{0x31}` |
| byte to int | `std::to_integer<std::uint16_t>(b)` |
| bytes of an object or array | `std::as_bytes(std::span{arr})` |

`static_cast` works in both directions too, but `std::to_integer` says what you mean.

## 1.7 The check string and the null terminator

The check value is computed over the **9 ASCII bytes** `'1'` to `'9'`:

```
0x31 0x32 0x33 0x34 0x35 0x36 0x37 0x38 0x39
```

A string literal `"123456789"` is 10 bytes, because it ends with `'\0'`. If the terminator ends up in the span, CRC-16/CCITT-FALSE gives `0x044B` rather than `0x29B1`. Build the span from a `std::string_view` (whose `size()` excludes the null), or drop the last element.

## 1.8 Appending and checking the CRC

The sender appends the CRC to the payload, and both sides must agree on the byte order.

CRC-16/CCITT-FALSE has a neat property: if you append the CRC **high byte first**, then the CRC of payload plus CRC is `0x0000`. Verified on this machine:

| Bytes | CRC |
|---|---|
| `"123456789"` | `0x29B1` |
| `"123456789"` + `29 B1` | `0x0000` |
| `"123456789"` + `B1 29` | `0x93F3` |

So the receiver can either split off the last two bytes and compare, or run the CRC over the whole thing and check for zero. This property holds for non-reflected CRCs with no final XOR.

## 1.9 What COBS is

Consistent Overhead Byte Stuffing rewrites a packet so it **contains no `0x00` bytes**. Then a `0x00` on the wire can only mean "end of frame".

The overhead is small and bounded: at most 1 extra byte per 254 bytes of input, plus 1. An encoded packet of `n` input bytes is at most `n + n/254 + 1` bytes long.

Compare this with escaping schemes like SLIP. Those can double the size of a packet that is full of the special byte.

## 1.10 COBS encoding rules

Each zero in the input is removed. In front of each run of non-zero bytes goes a **code byte**:

> code = (number of non-zero bytes in the run) + 1

A code of `n` means "copy the next `n - 1` bytes, then there was a zero here". After the last run there is no implied zero.

Worked example, input `11 22 00 33`:

1. Split at the zero: `[11 22]` and `[33]`.
2. Prefix each run with its length + 1: `03 11 22` and `02 33`.
3. Encoded: `03 11 22 02 33`. On the wire: `03 11 22 02 33 00`.

Decoding it: read `03`, copy 2 bytes (`11 22`), emit `00`. Read `02`, copy 1 byte (`33`). End of input, so no zero follows the last group.

A zero next to another zero gives an empty run, which is code `01`. So `00 00` encodes to `01 01 01`.

## 1.11 The 0xFF case

A code byte can't exceed `0xFF`, so a run can hold at most 254 non-zero bytes. Code `0xFF` has a special meaning: "254 bytes follow, and **no** zero is implied after them". The encoder then starts a new group.

The encoding loop in outline:

```
reserve a slot for the code byte; code = 1
for each input byte:
    if byte == 0:
        write code into the slot; reserve a new slot; code = 1
    else:
        append byte; code += 1
        if code == 0xFF:
            write code into the slot; reserve a new slot; code = 1
write code into the last slot
```

**Pitfall: the trailing empty group.** If the input ends right after a full 254-byte run, the loop above reserves a new slot and then writes `01` into it at the end. That output decodes correctly, but it is one byte longer than the canonical encoding:

| Input | Canonical | Naive loop |
|---|---|---|
| `01 02 … FE` (254 bytes) | `FF 01 … FE` (255 bytes) | `FF 01 … FE 01` (256 bytes) |

To get the canonical form, only start a new group after `0xFF` if there is more input left. Your tests decide which form you produce, so pick one and test for it.

## 1.12 COBS decoding and malformed input

Decoding reverses the rules: read a code `n`, copy `n - 1` bytes, then emit a zero unless `n == 0xFF` or this was the last group.

The receiver must reject bad frames, never read past the end:

| Malformed input | What it means |
|---|---|
| A `0x00` inside the frame | Not valid COBS, since encoding removes every zero. |
| A code that runs past the end of the frame | Truncated or corrupted frame. |
| An empty frame (two delimiters in a row) | Usually ignored, not treated as a packet. |

Because a corrupted byte may also be a code byte, a decoder that trusts codes blindly will read out of bounds. Bounds-check every code against the remaining input. This is a natural place for a return type like `std::optional<std::vector<std::byte>>`, or `std::expected` in C++23.

## 1.13 Pitfalls

| Pitfall | Why it bites |
|---|---|
| Wrong CRC variant | "CRC-16" names a dozen algorithms. Always test against the check value. |
| Null terminator in the check string | Gives `0x044B` instead of `0x29B1`. |
| Keeping the CRC in an `int` | Bits above the width leak into the result. |
| Byte order of the appended CRC | Sender and receiver must agree. |
| CRC after COBS instead of before | The CRC bytes can be `0x00`, so they must go through COBS like the payload. |
| Trusting COBS codes when decoding | A corrupted code byte reads past the buffer. |
| Forgetting the delimiter | The receiver can't find the end of the frame. |

## 1.14 Quick reference

| Task | Tool |
|---|---|
| Raw byte type | `std::byte` from `<cstddef>` |
| Fixed-width result | `std::uint8_t`, `std::uint16_t`, `std::uint32_t` from `<cstdint>` |
| Read-only input buffer | `std::span<const std::byte>` |
| Output buffer of unknown size | `std::vector<std::byte>`, `reserve(n + n/254 + 1)` |
| int to byte, byte to int | `std::byte{x}`, `std::to_integer<T>(b)` |
| Compile-time lookup table | `constexpr` function returning `std::array<T, 256>` |
| Decode that can fail | `std::optional<T>` (or `std::expected` in C++23) |
| Compare two buffers | `std::ranges::equal` or `==` on vectors |
| CRC-16/CCITT-FALSE check | `"123456789"` → `0x29B1` |

---

# Part 2: Exercises

Write these in `src/crc_cobs.cpp`.

1. **Bitwise CRC-16.** Write `std::uint16_t crc16(std::span<const std::byte>)` for CRC-16/CCITT-FALSE. Run it on the 9 check bytes and print the result with `std::format("{:04X}", ...)`. Expected: `29B1`.

2. **Null terminator.** Run the CRC over the string literal `"123456789"` including its `'\0'` and confirm you get `044B`. Then build the span so the terminator is excluded.

3. **Residue.** Append the CRC to the check bytes, high byte first, and run the CRC over all 11 bytes. Expected: `0000`. Swap the byte order and confirm the result is not zero.

4. **Bit-flip detection.** Flip each single bit of the 9 check bytes in turn (72 cases) and confirm the CRC changes every time.

5. **Table-driven CRC.** Write a `constexpr` function that builds the 256-entry table, and a `crc16_table` that uses it. Check that it matches `crc16` on the check value and on a few hundred random buffers. Add a `static_assert` on one table entry (`table[1]` is `0x1021`).

6. **CRC-8 and CRC-32.** Implement CRC-8/SMBUS (expected `F4`) and CRC-32 (expected `CBF43926`). CRC-32 is reflected, so use the reversed poly `0xEDB88320`, a right shift, and test the bottom bit.

7. **COBS encode.** Write `std::vector<std::byte> cobs_encode(std::span<const std::byte>)` (no delimiter in the output). It must produce these:

   | Input | Expected |
   |---|---|
   | (empty) | `01` |
   | `00` | `01 01` |
   | `00 00` | `01 01 01` |
   | `11 22 00 33` | `03 11 22 02 33` |
   | `11 22 33 44` | `05 11 22 33 44` |
   | `11 00 00 00` | `02 11 01 01 01` |
   | `01 02 … FE` (254 bytes) | `FF 01 … FE` (255 bytes) |
   | `00 01 … FE` (255 bytes) | `01 FF 01 … FE` (256 bytes) |
   | `01 02 … FF` (255 bytes) | `FF 01 … FE 02 FF` (257 bytes) |

   Also check that no output contains `0x00`.

8. **COBS decode.** Write `std::optional<std::vector<std::byte>> cobs_decode(std::span<const std::byte>)`. Check that it reverses every case in exercise 7. Then check that it returns `std::nullopt` for a frame containing `0x00` and for a truncated frame such as `05 11 22`.

9. **Round trip.** For random buffers of lengths 0 to 1000, with a high proportion of zeros, check that `decode(encode(x)) == x` and that `encode(x).size() <= x.size() + x.size() / 254 + 1`.

10. **Framing.** Write `make_frame(payload)` that appends the CRC, COBS-encodes, and appends `0x00`. Then write a receiver that takes a stream of bytes (several frames concatenated, plus one with a flipped bit), splits on `0x00`, decodes, checks the CRC, and prints which frames were accepted and which rejected.
