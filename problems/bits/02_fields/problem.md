# Read and write a bit field

**Read first:** [bits.md 1.3 The five idioms](../../../docs/bits.md#13-the-five-idioms), [bits.md 1.6 Pitfall: shifts](../../../docs/bits.md#16-pitfall-shifts)

Registers pack several values into one 32-bit word. A field is described by its **position** (lowest bit) and **width** (number of bits).

| Function | Returns |
|---|---|
| `read_field(reg, pos, width)` | The field's value, shifted down to bit 0 |
| `write_field(reg, pos, width, value)` | `reg` with the field replaced by `value`, all other bits unchanged |

`pos + width` is at most 32, and `width` is 1 to 32.

## Examples

```
read_field(0xABCD'1234, 8, 8)        == 0x12
write_field(0xFFFF'FFFF, 4, 4, 0)    == 0xFFFF'FF0F
write_field(0, 28, 4, 0xF)           == 0xF000'0000
```

A value too large for the field must not spill into neighbouring bits:

```
write_field(0, 4, 2, 0b111)          == 0b0011'0000
```

`width == 32` (the whole register) must work too.

## Hints

- The mask for a `w`-bit field is `(1u << w) - 1`. That works until `w` is 32. See [bits.md 1.6](../../../docs/bits.md) for why.
