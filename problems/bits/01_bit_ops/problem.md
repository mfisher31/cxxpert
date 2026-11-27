# Set, clear, toggle and test a bit

**Read first:** [bits.md 1.2 The operators](../../../docs/bits.md#12-the-operators), [bits.md 1.3 The five idioms](../../../docs/bits.md#13-the-five-idioms)

Write four `constexpr` functions that operate on bit `n` (0 = least significant) of a 32-bit value:

| Function | Returns |
|---|---|
| `set_bit(value, n)` | `value` with bit `n` set to 1 |
| `clear_bit(value, n)` | `value` with bit `n` cleared to 0 |
| `toggle_bit(value, n)` | `value` with bit `n` flipped |
| `test_bit(value, n)` | `true` if bit `n` of `value` is 1 |

All other bits must be unchanged. `n` is in the range 0 to 31.

## Examples

```
set_bit(0b1101, 1)     == 0b1111
set_bit(0, 31)         == 0x8000'0000
clear_bit(0b1111, 2)   == 0b1011
toggle_bit(0b1111, 0)  == 0b1110
test_bit(0b1011, 2)    == false
```

## Hints

- Build a mask with a single bit set, then combine it with `|`, `& ~`, or `^`.
- Bit 31 is the edge case. Shifting a plain `1` (a signed `int`) into bit 31 is a trap. See [bits.md 1.5 and 1.6](../../../docs/bits.md).
