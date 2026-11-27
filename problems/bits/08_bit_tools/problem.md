# The `<bit>` header

**Read first:** [bits.md 1.9 <bit>: the C++20 bit library](../../../docs/bits.md#19-bit-the-c20-bit-library)

C++20's `<bit>` header has portable versions of operations that used to need compiler builtins. Use it to write three functions:

| Function | Returns |
|---|---|
| `mask_pos(mask)` | The position of the lowest set bit of a non-zero shifted mask. `mask_pos(0b11u << 10) == 10` |
| `count_high(idr)` | How many pins are high in a 16-bit input data register value |
| `valid_prescaler(p)` | `true` only for powers of two from 1 to 512 |

## Examples

```
mask_pos(0b11u << 10)   == 10
mask_pos(0x8000'0000)   == 31
count_high(0b1010)      == 2
valid_prescaler(64)     == true
valid_prescaler(48)     == false
valid_prescaler(1024)   == false
```

## Hints

- `std::countr_zero`, `std::popcount`, `std::has_single_bit`, `std::bit_width`.
- `mask_pos(0)` has no sensible answer. As a bonus, make it fail to compile in a constant expression (for example by `throw`ing in that branch of a `constexpr` function) and check that with `static_assert` in your own scratch file.
