# Format an integer as binary

**Read first:** [bits.md 1.5 Pitfall: integral promotion](../../../docs/bits.md#15-pitfall-integral-promotion), [bits.md 1.11 Printing bits with std::format](../../../docs/bits.md#111-printing-bits-with-stdformat)

Write `format_bits(value)`, which returns the binary representation of any integer type as a string:

- It starts with `0b`.
- It shows **every** bit of the type, including leading zeros. That's 8 digits for a `std::uint8_t` and 32 for a `std::uint32_t`.
- Negative signed values show their two's-complement bit pattern.

## Examples

```
format_bits(std::uint8_t{5})    == "0b00000101"
format_bits(std::int8_t{-3})    == "0b11111101"
format_bits(std::uint16_t{0})   == "0b0000000000000000"
```

## Hints

- `std::format` can do binary with a width and zero fill. See [bits.md 1.11](../../../docs/bits.md).
- For signed types, convert to the unsigned type of the same size first (`std::make_unsigned_t<T>`).
- `sizeof(T) * 8` digits, or `std::numeric_limits<std::make_unsigned_t<T>>::digits`.
