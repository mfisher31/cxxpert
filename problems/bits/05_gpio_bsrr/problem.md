# GPIO bit set/reset register

**Read first:** [bits.md 1.8 Read-modify-write and atomic set/reset registers](../../../docs/bits.md#18-read-modify-write-and-atomic-setreset-registers), [gpio.md 1.6 BSRR: atomic set and reset](../../../docs/gpio.md#16-bsrr-atomic-set-and-reset)

Writing `ODR` (the output data register) with read-modify-write isn't atomic. STM32 offers `BSRR` instead. It's a write-only register where:

- writing 1 to bit `n` (0 to 15) **sets** pin `n` high,
- writing 1 to bit `n + 16` **resets** pin `n` low,
- 0 bits do nothing,
- if both the set and reset bits for the same pin are 1, **set wins**.

Write three functions:

| Function | Does |
|---|---|
| `pin_high(pin)` | Returns the value to write to `BSRR` to drive `pin` high |
| `pin_low(pin)` | Returns the value to write to `BSRR` to drive `pin` low |
| `apply_bsrr(odr, bsrr)` | Simulates the hardware: updates `odr` as a `BSRR` write would |

## Example

```
std::uint32_t odr = 0x00FF;
apply_bsrr(odr, pin_high(9) | pin_low(0) | pin_low(1));
// odr == 0x02FC
```

## Hints

- Split `bsrr` into its low and high 16 bits first.
- Apply the reset before the set, and "set wins" falls out for free.
