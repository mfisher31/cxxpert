# Byte order

**Read first:** [bits.md 1.9 <bit>: the C++20 bit library](../../../docs/bits.md#19-bit-the-c20-bit-library), [bits.md 1.15 Byte order](../../../docs/bits.md#115-byte-order)

Network protocols and many sensors send the most significant byte first (big-endian), while Cortex-M and x86 are little-endian.

Write:

- `byteswap32(x)`, which reverses the order of the 4 bytes, using shifts and masks. C++23 has `std::byteswap`, but write it yourself.
- `to_big_endian(x)`, which returns `x` in big-endian byte order. It swaps on a little-endian target and does nothing on a big-endian one.

## Examples

```
byteswap32(0x1122'3344) == 0x4433'2211
to_big_endian(0x1122'3344) == 0x4433'2211    // on a little-endian machine
```

## Hints

- Move each byte separately: mask it out, shift it to its new place, and OR the four together.
- `std::endian::native` (in `<bit>`) tells you the target's byte order at compile time. Use `if constexpr`.
