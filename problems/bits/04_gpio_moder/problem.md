# GPIO mode register

**Read first:** [bits.md 1.3 The five idioms](../../../docs/bits.md#13-the-five-idioms), [bits.md 1.13 enum class for field values](../../../docs/bits.md#113-enum-class-for-field-values), [gpio.md 1.3 MODER: what the pin is for](../../../docs/gpio.md#13-moder-what-the-pin-is-for)

On STM32F4 parts, the `MODER` register gives each of the 16 pins of a port **2 bits**. Pin `n` uses bits `2n+1:2n`:

| Bits | Mode |
|---|---|
| `00` | input |
| `01` | output |
| `10` | alternate function |
| `11` | analog |

`PinMode` is provided. Write `set_mode(moder, pin, mode)`, which changes only that pin's 2 bits in `moder`. `pin` is 0 to 15.

## Example

Start from `moder = 0xA800'0000`. Then:

```
set_mode(moder, 5,  PinMode::Output);
set_mode(moder, 13, PinMode::Analog);
set_mode(moder, 15, PinMode::Input);
```

The result is `moder == 0x2C00'0400`. Pin 14 was alternate function and still is.

## Hints

- This is a `write_field` with `pos = pin * 2` and `width = 2`. Copy yours in from problem 02 if you like.
- `std::to_underlying` is C++23. In C++20 use `static_cast<std::uint32_t>(mode)`.
