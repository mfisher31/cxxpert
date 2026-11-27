# STM32 GPIO registers

Hardware: STM32 microcontrollers. Register names and layouts below follow the **STM32F4** family unless stated otherwise. Most current families (F0, F3, F7, G0, G4, L4, H7, U5) use the same GPIO layout. The older F1 family is different (see 1.9).

There is no ARM toolchain on this machine, so the register snippets here **have not been compiled or run**. Treat them as illustrations of the vendor headers (CMSIS) and check them against your real project. The host-side exercises in Part 2 can be built with the normal project setup.

Reference: your chip's **reference manual** (the "RM" document on st.com), in the GPIO chapter. The datasheet's pin table lists which alternate functions each pin supports. Bit manipulation basics are in [bits.md](bits.md).

---

# Part 1: Theory and reference

## 1.1 What a GPIO port is

GPIO means general-purpose input/output. Pins are grouped into **ports** of 16, named A, B, C and so on. Pin PA5 is port A, pin 5.

Each port is a peripheral with its own block of 32-bit registers at a fixed base address. CMSIS headers give you a pointer per port, so you write `GPIOA->MODER`, `GPIOB->ODR`, and so on. Every register controls all 16 pins of its port, so each pin gets 1, 2 or 4 bits depending on the register.

## 1.2 The register map

| Offset | Register | Bits per pin | Access | Purpose |
|---|---|---|---|---|
| 0x00 | `MODER` | 2 | rw | Mode: input, output, alternate function, analog |
| 0x04 | `OTYPER` | 1 (low 16 bits) | rw | Output type: push-pull or open-drain |
| 0x08 | `OSPEEDR` | 2 | rw | Output speed (slew rate) |
| 0x0C | `PUPDR` | 2 | rw | Pull-up / pull-down resistors |
| 0x10 | `IDR` | 1 (low 16 bits) | r | Input data: the current level of each pin |
| 0x14 | `ODR` | 1 (low 16 bits) | rw | Output data: the level each output pin drives |
| 0x18 | `BSRR` | 1 set + 1 reset | w | Atomic bit set / reset |
| 0x1C | `LCKR` | 1 + lock key | rw | Freeze a pin's configuration until reset |
| 0x20 | `AFR[0]` (AFRL) | 4 | rw | Alternate function number, pins 0–7 |
| 0x24 | `AFR[1]` (AFRH) | 4 | rw | Alternate function number, pins 8–15 |

Exercise 8 in [bits.md](bits.md) has you `static_assert` these offsets on a struct.

## 1.3 MODER: what the pin is for

Two bits per pin, at position `pin * 2`.

| Value | Mode | Use |
|---|---|---|
| `00` | Input | Buttons, digital sensors. The reset state for most pins. |
| `01` | General-purpose output | LEDs, chip selects, enable lines that your code drives directly |
| `10` | Alternate function | The pin is handed to a peripheral (UART, SPI, I2C, timer). AFR selects which one. |
| `11` | Analog | ADC/DAC inputs, and unused pins (lowest power) |

Writing a mode is a field write: clear the 2 bits, then OR in the value. Not every pin resets to input: on F4, PA13, PA14 and PA15 reset to alternate function because they are the debug (SWD/JTAG) pins. That's why `GPIOA->MODER` resets to `0xA800'0000`. If you reconfigure those pins, you lose your debugger connection.

## 1.4 OTYPER, OSPEEDR, PUPDR: electrical configuration

**OTYPER**, 1 bit per pin:

| Value | Type | Meaning |
|---|---|---|
| 0 | Push-pull | The pin actively drives both high and low. The default. |
| 1 | Open-drain | The pin can only pull low. High comes from a pull-up resistor. Used for I2C and shared lines. |

**OSPEEDR**, 2 bits per pin: low, medium, high, very high (names vary slightly by family). Faster edges are needed for fast SPI or SDIO, but cause more electrical noise (EMI) and use more power. Use low unless you need speed.

**PUPDR**, 2 bits per pin:

| Value | Meaning |
|---|---|
| `00` | No pull |
| `01` | Pull-up |
| `10` | Pull-down |
| `11` | Reserved |

A floating input reads random values. A button wired to ground needs a pull-up so the pin reads 1 when it isn't pressed.

## 1.5 IDR and ODR: reading and driving levels

- `IDR`: read-only. `(GPIOA->IDR >> 0) & 1u` reads PA0. Reading it works in any mode.
- `ODR`: the output latch. `GPIOA->ODR |= 1u << 5` sets PA5 high, but it's a read-modify-write (see 1.6). Reading ODR tells you what you asked the pin to drive, while IDR tells you what's actually on the wire. They can differ, for example with an open-drain pin held low by another device.

## 1.6 BSRR: atomic set and reset

```cpp
GPIOA->BSRR = 1u << 5;          // PA5 high
GPIOA->BSRR = 1u << (5 + 16);   // PA5 low
```

- Bits 0–15: writing 1 **sets** that pin.
- Bits 16–31: writing 1 **resets** that pin.
- Writing 0 does nothing, so you use `=`, not `|=`.
- If you set both bits for the same pin, set wins.

**Why it exists:** `ODR |= x` is three steps (read, modify, write). If an interrupt changes ODR between the read and the write, the main code writes back a stale value and undoes the interrupt's change. A BSRR write is a single store, so there's no race. You can also change several pins in one write: `BSRR = (1u << 3) | (1u << (7 + 16))` sets PA3 and clears PA7 at the same instant.

There's no hardware toggle register on most families. A toggle is `ODR ^= mask` (with the race), or read ODR, then write BSRR.

Some families also have a separate `BRR` register that only does resets.

## 1.7 AFR: choosing the peripheral

When MODER is `10`, the 4-bit AF number in AFR chooses which peripheral drives the pin, from AF0 to AF15.

- Pins 0–7 use `AFR[0]` at position `pin * 4`.
- Pins 8–15 use `AFR[1]` at position `(pin - 8) * 4`.

The AF numbers come from the **datasheet's alternate function table**, not the reference manual. For example, on F4 parts USART2 TX on PA2 is AF7. The mapping varies between chip families, so always look it up for your part.

AFR does nothing unless MODER is also set to alternate function, and you need both. A common bug is setting one and forgetting the other.

## 1.8 LCKR: locking

A special write sequence to `LCKR` freezes the configuration of the selected pins (MODER, OTYPER, OSPEEDR, PUPDR, AFR) until the next reset. It's used in safety-related code so a stray write can't reconfigure a critical pin. You rarely touch it, but it's good to know it exists.

## 1.9 Family differences worth knowing

| Family | Difference |
|---|---|
| **F1** (older, such as the "Blue Pill" STM32F103) | No MODER/OTYPER/OSPEEDR/PUPDR/AFR. Each pin has 4 bits in `CRL` (pins 0–7) or `CRH` (pins 8–15) that combine mode and configuration. Pin remapping is done through `AFIO` instead of AF numbers. |
| **F4, F7, G4, L4, H7** and most others | The layout in this doc. |
| **H7, G0, U5**, etc. | The same GPIO layout, but the clock enable is on a different bus register, and some move EXTI port selection out of SYSCFG (see 1.11). |

Clock enable bits are on different RCC registers per family: `AHB1ENR` on F4, `IOPENR` on G0, `AHB4ENR` on H7. Check the RCC chapter.

## 1.10 Before any of this works: the clock

Every peripheral's clock is **off at reset** to save power. Until you enable it, writes to the GPIO registers are ignored and reads return 0. This is the most common beginner bug.

```cpp
RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;   // F4: enable the clock for port A
```

This is the first step of every bring-up.

## 1.11 Interrupts from pins: EXTI

To run code when a pin changes (a button press, a data-ready line from a sensor), you go through the **EXTI** (external interrupt) controller:

1. There are 16 EXTI lines, one per pin **number**. Line 5 can be connected to PA5 or PB5 or PC5, but only one of them. On F4 that choice is made in `SYSCFG->EXTICR[]` (4 bits per line), and SYSCFG needs its own clock enabled in RCC.
2. In EXTI, choose the edge: `RTSR` for rising, `FTSR` for falling, or both.
3. Unmask the line in `EXTI->IMR`.
4. Enable the interrupt in the **NVIC** (the Cortex-M interrupt controller) with `NVIC_EnableIRQ(EXTI9_5_IRQn)`. Lines 5–9 share one interrupt vector, and so do lines 10–15.
5. In the handler, check and clear the pending bit in `EXTI->PR`. It's **write-1-to-clear**: `EXTI->PR = 1u << 5;`, not `|=`. If you don't clear it, the handler runs again immediately, forever.

## 1.12 Common pin recipes

| Use | MODER | OTYPER | PUPDR | AFR |
|---|---|---|---|---|
| LED | Output `01` | Push-pull | None | n/a |
| Button to ground | Input `00` | n/a | Pull-up `01` | n/a |
| UART TX | AF `10` | Push-pull | None or pull-up | From datasheet |
| UART RX | AF `10` | n/a | Pull-up | From datasheet |
| I2C SCL/SDA | AF `10` | **Open-drain** | Pull-up (external resistors are usual) | From datasheet |
| SPI SCK/MOSI | AF `10` | Push-pull | None | From datasheet, often high speed |
| ADC input | Analog `11` | n/a | None | n/a |
| Unused pin | Analog `11` | n/a | None | n/a |

## 1.13 Bring-up sequence for a UART TX pin

This is a good one to be able to explain from memory:

1. Enable the GPIO port clock and the USART clock in RCC.
2. Set the pin's MODER bits to alternate function.
3. Set the AF number in AFR (from the datasheet).
4. Set the baud rate in `USARTx->BRR`, calculated from the peripheral clock.
5. Enable the transmitter and the USART in `USARTx->CR1` (`TE` and `UE`).
6. For each byte: wait until the `TXE` flag in `SR` is set, then write the byte to `DR`.

Newer families rename some of these: `SR` becomes `ISR`, and `DR` splits into `TDR` (transmit) and `RDR` (receive).

## 1.14 Other registers to know about

| Peripheral | Key registers | What for |
|---|---|---|
| **RCC** (reset and clock control) | `AHBxENR`, `APBxENR`, `CR`, `CFGR`, `PLLCFGR` | Clock enables for each peripheral, and system clock and PLL setup |
| **USART** | `BRR`, `CR1`–`CR3`, `SR`/`ISR`, `DR`/`TDR`/`RDR` | Baud rate, enables, status flags (TXE, RXNE, TC, ORE), data |
| **Timers** (TIMx) | `PSC`, `ARR`, `CNT`, `CCRx`, `CCMRx`, `CCER`, `DIER`, `SR` | Prescaler, period, counter, compare values (PWM), interrupt enables and flags |
| **SPI** | `CR1`, `CR2`, `SR`, `DR` | Clock settings, enable, flags (TXE, RXNE, BSY), data |
| **I2C** | `CR1`, `CR2`, `SR1`/`SR2` or `ISR`, `DR` | Varies a lot between families |
| **ADC** | `CR1`, `CR2`, `SQRx`, `SMPRx`, `DR` | Channel sequence, sample time, result |
| **EXTI / SYSCFG** | `IMR`, `RTSR`, `FTSR`, `PR`, `EXTICR` | Pin interrupts (1.11) |
| **NVIC** (core) | `ISER`, `ICER`, `IPR` | Enable, disable and prioritize interrupts. Use the CMSIS functions such as `NVIC_EnableIRQ`. |
| **SysTick** (core) | `CTRL`, `LOAD`, `VAL` | Simple periodic tick, often 1 ms |

## 1.15 Quick reference

| I want to... | Do |
|---|---|
| Use a port at all | Enable its clock in RCC first |
| Make a pin an output | `MODER` field = `01` |
| Drive a pin high / low safely | `BSRR = 1u << pin` / `BSRR = 1u << (pin + 16)` |
| Read a pin | `(IDR >> pin) & 1u` |
| Give a pin to a peripheral | `MODER` = `10` **and** set AFR to the datasheet's AF number |
| Add a pull-up | `PUPDR` field = `01` |
| Open-drain (I2C) | `OTYPER` bit = 1 |
| Get an interrupt on a pin edge | SYSCFG `EXTICR` + EXTI `RTSR`/`FTSR` + `IMR` + NVIC |
| Clear an EXTI pending flag | `EXTI->PR = 1u << line;` (write 1, not `\|=`) |

---

# Part 2: Exercises

All of these run on your Mac. Simulate registers with plain `std::uint32_t` variables as described in [bits.md 1.8](bits.md#18-read-modify-write-and-atomic-setreset-registers), and write them in `src/gpio.cpp`. Solve the bits problems [04_gpio_moder](../problems/bits/04_gpio_moder/problem.md), [05_gpio_bsrr](../problems/bits/05_gpio_bsrr/problem.md) and [07_gpio_af](../problems/bits/07_gpio_af/problem.md), and the register-struct exercise in bits.md's "Explore" list, first, since these build on them.

1. **Pin config struct.** Write `struct PinConfig { PinMode mode; OutputType type; Speed speed; Pull pull; std::uint8_t af; };` with an `enum class` for each field. Write `void configure(GpioRegs&, unsigned pin, const PinConfig&)` that writes MODER, OTYPER, OSPEEDR, PUPDR and AFR. Configure PA2 as UART TX (AF7, push-pull, pull-up) and PA5 as an LED output, starting from the F4 reset value (`MODER = 0xA800'0000`, everything else 0). Print all registers in hex and verify by hand that pins 13–15 are untouched.

2. **Recipes table.** Make a `constexpr` `PinConfig` for each row of the table in 1.12 and `static_assert` the open-drain and pull-up fields of the I2C one.

3. **Config validation.** Make `configure` reject (with `assert`, or by returning `false`) a pin number above 15, an AF above 15, and the reserved PUPDR value. Then think about which of these you could catch at compile time instead, and do that with a `consteval` or template-parameter version.

4. **ODR vs BSRR race.** Simulate the race in 1.6. Write `odr_set(GpioRegs&, pin)` split into explicit "read", "modify" and "write" steps. Between read and write, call a fake "interrupt" function that sets a different pin. Show that the interrupt's change is lost with ODR and kept with `apply_bsrr` from the bits problem [05_gpio_bsrr](../problems/bits/05_gpio_bsrr/problem.md).

5. **EXTI simulation.** Model `EXTICR[4]`, `IMR`, `RTSR`, `FTSR` and `PR`. Write `void exti_configure(port, pin, edge)` that sets the port in the right `EXTICR` word (4 bits per line, 4 lines per word). Write `void exti_input_change(port, pin, old_level, new_level)` that sets the PR bit if the line is selected for that port, unmasked, and the edge matches. Write a "handler" that clears PR correctly with write-1-to-clear. Show that a change on PB5 does nothing when line 5 is mapped to PA5.

6. **Talk it through.** Without notes, write a comment block in `src/gpio.cpp` that explains the UART bring-up sequence (1.13), what each step's register does, and what goes wrong if you skip it. This is your interview answer.
