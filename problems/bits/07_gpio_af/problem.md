# GPIO alternate function

**Read first:** [bits.md 1.3 The five idioms](../../../docs/bits.md#13-the-five-idioms), [bits.md 1.7 volatile and memory-mapped registers](../../../docs/bits.md#17-volatile-and-memory-mapped-registers), [gpio.md 1.7 AFR: choosing the peripheral](../../../docs/gpio.md#17-afr-choosing-the-peripheral)

A GPIO port's registers are laid out in memory as the `GpioRegs` struct, which is provided. When a pin is in alternate-function mode, its 4-bit **function number** (AF0 to AF15) lives in one of two registers:

| Pins | Register | Bits for pin `n` |
|---|---|---|
| 0 to 7 | `AFR[0]` | `4n+3 : 4n` |
| 8 to 15 | `AFR[1]` | `4(n-8)+3 : 4(n-8)` |

Write `set_af(regs, pin, af)`, which sets the function number of `pin` and leaves every other pin's function unchanged. `pin` is 0 to 15 and `af` is 0 to 15.

## Example

```
GpioRegs regs{};
set_af(regs, 2, 7);    // regs.AFR[0] == 0x0000'0700
set_af(regs, 10, 7);   // regs.AFR[1] == 0x0000'0700
```

## Bonus

A real driver also puts the pin in alternate-function mode in `MODER` (problem 04). Write `configure_af(regs, pin, af)` that does both.

## Hints

- `pin / 8` picks the register and `pin % 8` the slot within it.
- The members are `volatile`. Read the register once into a local, modify the local, then write it back once. See [bits.md 1.7](../../../docs/bits.md).
