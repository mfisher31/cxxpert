# Bit manipulation

Headers: `<bit>` (C++20), `<bitset>`, `<cstdint>`, `<climits>`. The operators themselves are core language.

Examples were compiled with Apple clang 17 (`clang++ -std=c++20 -Wall -Wextra -Wpedantic`) on a 64-bit little-endian Mac. Outputs and errors quoted below are what it printed.

The focus is embedded work on STM32-style microcontrollers. There, almost everything comes down to reading and writing individual bits and small bit fields in 32-bit memory-mapped registers.

Reference: [`<bit>`](https://en.cppreference.com/w/cpp/header/bit), [std::bitset](https://en.cppreference.com/w/cpp/utility/bitset), [arithmetic operators](https://en.cppreference.com/w/cpp/language/operator_arithmetic), [implicit conversions / integral promotion](https://en.cppreference.com/w/cpp/language/implicit_conversion#Integral_promotion)

---

# Part 1: Theory and reference

## 1.1 Why bits matter on a microcontroller

An STM32 peripheral (GPIO, timer, UART, RCC clock control) is controlled through **registers**: 32-bit words at fixed addresses. Each register is split into fields:

- **Single-bit flags**, such as "enable the clock for GPIO port A" or "UART transmit buffer empty".
- **Multi-bit fields**, such as the 2-bit mode of each GPIO pin (input, output, alternate function, analog), or a 4-bit alternate-function number.
- **Reserved bits** that you must not change.

The vendor's reference manual documents each register as a bit diagram. Your job in code is to change exactly the bits you mean to change and leave the rest alone.

## 1.2 The operators

| Operator | Name | Typical use |
|---|---|---|
| `a & b` | AND | Test bits, clear bits (with an inverted mask) |
| `a \| b` | OR | Set bits |
| `a ^ b` | XOR | Toggle bits |
| `~a` | NOT | Invert a mask |
| `a << n` | Left shift | Move a value into position, build a mask |
| `a >> n` | Right shift | Move a field down to bit 0 |

All of them have compound forms: `&=`, `|=`, `^=`, `<<=`, `>>=`.

**Precedence trap.** `&`, `^` and `|` bind more loosely than `==`. So `x & MASK == 0` means `x & (MASK == 0)`. Always parenthesize: `(x & MASK) == 0`.

## 1.3 The five idioms

Every register-level operation is one of these. Here `n` is a bit number (0 is least significant) and `reg` is a `std::uint32_t`.

| Operation | Code |
|---|---|
| Set bit `n` | `reg \|= (1u << n);` |
| Clear bit `n` | `reg &= ~(1u << n);` |
| Toggle bit `n` | `reg ^= (1u << n);` |
| Test bit `n` | `(reg & (1u << n)) != 0` or `(reg >> n) & 1u` |
| Write a `w`-bit field at position `p` | `reg = (reg & ~(mask << p)) \| ((value & mask) << p);` where `mask = (1u << w) - 1` |

The last one is the important one. To change a field you **clear it first, then OR in the new value**. ORing alone can only turn bits on, so writing `0b01` over an existing `0b10` gives `0b11`.

Reading a field is the reverse: `(reg >> p) & mask`.

**The two ways to test a bit aren't interchangeable in comparisons.** `reg & (1u << n)` leaves the bit in place, so the result is `0` or `1u << n` (8 for bit 3), never 1 unless `n` is 0. Compare it with `!= 0`, not `== 1`. `(reg >> n) & 1u` moves the bit down to position 0 first, so its result really is `0` or `1`.

### Why the mask is `(1u << w) - 1`

The `- 1` turns a single bit into `w` bits that are all 1. For `w = 3`:

```
1u << 3       = 0b1000    a single 1, in bit 3
(1u << 3) - 1 = 0b0111    three 1s
```

Subtracting 1 from a power of two borrows all the way down. Every bit below the single 1 becomes 1, and the 1 itself becomes 0. It works the same way in decimal: 1000 − 1 = 999.

### Reading a field, step by step

Read the 3-bit field at position 4 of `0b1101'0110`:

```
reg              = 0b1101'0110
reg >> 4         = 0b0000'1101    move the field down to bit 0
mask             = 0b0000'0111    (1u << 3) - 1
(reg >> 4) & mask = 0b0000'0101   keep only the low 3 bits → 5
```

Without the `- 1`, the mask would be `0b1000`, which keeps only the bit just **above** the field.

### Writing a field, step by step

Write the value 2 (`0b010`) into the same field:

```
reg                   = 0b1101'0110
mask << 4             = 0b0111'0000    the field's bits, in place
~(mask << 4)          = 0b1000'1111    everything except the field
reg & ~(mask << 4)    = 0b1000'0110    field cleared
(2 & mask) << 4       = 0b0010'0000    new value, in place
result (OR the two)   = 0b1010'0110
```

The `2 & mask` step keeps a value that's too large from spilling into the neighbouring bits.

## 1.4 Masks and the "position / mask" convention

ST's CMSIS headers define two constants per field: `_Pos` (the bit position) and `_Msk` (the mask, already shifted into place). The pattern looks like this:

```cpp
constexpr std::uint32_t MODER5_Pos = 10;                 // pin 5, 2 bits per pin
constexpr std::uint32_t MODER5_Msk = 0b11u << MODER5_Pos;

reg = (reg & ~MODER5_Msk) | (0b01u << MODER5_Pos);       // pin 5 = output
```

Prefer `constexpr` variables (or a `constexpr` function) to `#define` in your own code. They have a type, obey scope, and show up in the debugger. You'll still see macros everywhere in vendor code.

Useful mask builders:

| Mask | Expression |
|---|---|
| Bit `n` | `1u << n` |
| Low `w` bits | `(1u << w) - 1` (only valid for `w < 32`, see 1.6) |
| `w` bits at position `p` | `((1u << w) - 1) << p` |
| All bits except `n` | `~(1u << n)` |
| Lowest set bit of `x` | `x & -x` (for unsigned `x`) |
| Clear lowest set bit | `x & (x - 1)` |

## 1.5 Pitfall: integral promotion

Before any arithmetic or bitwise operator runs, operands smaller than `int` (`uint8_t`, `uint16_t`, `char`, `bool`) are **promoted to `int`**. The result is an `int`, not the small type.

I checked this:

```cpp
std::uint8_t b = 0x0f;
auto n = ~b;   // decltype(n) is int, value -16
```

Output: `~uint8_t type is int: true, value -16`. The `~` flipped all 32 bits of the promoted `int`, not just 8.

This matters in three ways:

1. **Brace initialization rejects the narrowing.** `std::uint8_t c{ ~std::uint8_t{0x0f} };` fails:
   ```
   error: constant expression evaluates to -16 which cannot be narrowed to type 'std::uint8_t' (aka 'unsigned char') [-Wc++11-narrowing]
   ```
   Assigning with `=` silently truncates instead, which gives the `0b11110000` you probably wanted. Use `static_cast<std::uint8_t>(...)` to say so on purpose.

   In `src/bits.cpp`, `uint8_t { all_ones & ~(7 << 1) }` compiles only because `all_ones` is `constexpr`, so the compiler can see that the result (241) fits. If `all_ones` were an ordinary variable, the same line would be a narrowing error.

2. **Comparisons go wrong.** `~b == 0xf0` is false, because `~b` is `-16` as an `int`.

3. **Multiplication can overflow.** `std::uint16_t a = 0xFFFF; a * a;` multiplies two `int`s, and 65535 × 65535 doesn't fit in a 32-bit `int`. UBSan caught it:
   ```
   runtime error: signed integer overflow: 65535 * 65535 cannot be represented in type 'int'
   ```

Rule of thumb: do bit work in `std::uint32_t` (the register width on STM32) and cast down only at the end.

## 1.6 Pitfall: shifts

| Case | Behaviour in C++20 |
|---|---|
| Shift count ≥ width of the (promoted) left operand | **Undefined.** `1u << 32` warns: `shift count >= width of type [-Wshift-count-overflow]` |
| Negative shift count | Undefined |
| `1 << 31` on a 32-bit `int` | Defined since C++20 (gives `INT_MIN`), but signed. Use `1u << 31`. |
| Right shift of a negative signed value | Defined since C++20 as an arithmetic shift: `-8 >> 1` is `-4` (confirmed). |
| `1 << 40` assigned to a `uint64_t` | The shift happens in `int` **before** the assignment, so it's UB. Clang warned `shift count >= width of type`. Write `1ull << 40` or `std::uint64_t{1} << 40`. |

C++20 requires two's complement for signed integers, which is why some of these used to be undefined and no longer are. Even so, the habit to keep is: **shift unsigned values only**, and write literals as `1u`.

### A mask that works for every width

The `(1u << w) - 1` mask breaks when `w == 32`, because `1u << 32` is a shift by the full width of `unsigned int`. That's undefined behaviour even though the mask you want (all 32 bits) is perfectly reasonable. It may even give the right answer on your machine, which is why it slips through. UBSan reports it:

```
runtime error: shift exponent 32 is too large for 32-bit type 'unsigned int'
```

Three ways to build a mask of `w` ones that is valid for every `w` from 1 to 32. All three were checked to give identical results for every `w` in that range:

| Approach | Expression | How it stays in range |
|---|---|---|
| Special case | `w == 32 ? ~0u : (1u << w) - 1` | The shift only runs when `w` is at most 31. |
| Shift down from all ones | `~0u >> (32 - w)` | Start with 32 ones and drop the `32 - w` you don't want. The shift count is 0 to 31. |
| Wider type | `static_cast<std::uint32_t>((std::uint64_t{1} << w) - 1)` | Shifting a 64-bit value by 32 is fine. Narrow back at the end. |

Notes:

- The special case is the most obvious to a reader. The shift-down form is branch-free and a common idiom, but it's wrong the other way: `w == 0` makes it shift by 32, which is UB again. The wider type needs a 64-bit shift, which costs more on a 32-bit microcontroller.
- Whichever you choose, put it in one small `constexpr` helper, such as `field_mask(w)`, and use it everywhere. Reading and writing a field need the same mask, and fixing it in one place means fixing it once.

## 1.7 `volatile` and memory-mapped registers

A hardware register can change on its own (a status flag sets when data arrives), and writing to it has side effects. The compiler must not cache it in a CPU register or drop "redundant" reads and writes. That's what `volatile` is for:

```cpp
auto* const GPIOA_ODR = reinterpret_cast<volatile std::uint32_t*>(0x4002'0014);  // address is illustrative
*GPIOA_ODR |= (1u << 5);
```

Vendor headers wrap this up as a struct of `volatile` members overlaid on the peripheral's base address, so you write `GPIOA->ODR |= ...`.

What `volatile` does **not** do:

- It doesn't make anything atomic. `reg |= x` is a read, a modify, and a write: three steps.
- It doesn't order memory between threads or interrupt handlers the way `std::atomic` does. In practice it's the right tool for MMIO and the wrong one for sharing data between threads.

**C++20 deprecation.** C++20 deprecated `++`, `--` and compound assignment on `volatile` objects. Embedded developers objected, and C++23 ([P2327](https://wg21.link/p2327)) restored the bitwise compound forms `|=`, `&=` and `^=`. Clang 17 applies that fix in C++20 mode too. With `-Wall`, `reg |= 1u << 5;` gave no warning, but `++reg;` gave:

```
warning: increment of object of volatile-qualified type 'volatile std::uint32_t' (aka 'volatile unsigned int') is deprecated [-Wdeprecated-volatile]
```

GCC versions differ here, so expect to see `reg = reg | x;` written out in some codebases.

**Read once, write once.** Every access to a `volatile` object is a real load or store, and the compiler can't merge them. An expression that mentions the register three times does three accesses. When you change a field, copy the register into a plain local, do all the bit work on the local, then store it back:

```cpp
std::uint32_t v = regs.AFR[0];   // one read
v = (v & ~mask) | bits;          // work on the copy
regs.AFR[0] = v;                 // one write
```

That's one read and one write, which is what the hardware expects. It also sidesteps the compound-assignment deprecation. A `volatile std::uint32_t` converts to a plain `std::uint32_t` by copying, so `std::uint32_t v = reg;` just works.

## 1.8 Read-modify-write and atomic set/reset registers

If an interrupt fires between the read and the write of `GPIOA->ODR |= pin`, and the interrupt handler also changes `ODR`, its change is lost when the main code writes back its stale copy.

STM32 GPIO ports have a **bit set/reset register** (BSRR) to avoid that. It's write-only:

- Writing 1 to bit `n` (0–15) **sets** pin `n`.
- Writing 1 to bit `n + 16` **resets** pin `n`.
- Writing 0 does nothing.

If both the set bit and the reset bit for the same pin are 1, **set wins**.

So `GPIOA->BSRR = 1u << 5;` sets pin 5 in a single store, with no read and no race. You use plain `=`, never `|=`. Many peripherals follow the same principle with "write 1 to clear" (rc_w1) status flags. In those, `reg |= flag` is a **bug**, because it writes back 1s for every other flag that happened to be set and clears them too.

Always check the access type for each bit in the reference manual: `rw`, `r`, `w`, `rc_w1`, `rc_w0`, `t` (toggle).

**Simulating these registers in software.** With no hardware, you model a register with a plain `std::uint32_t` and write a function that does to it what the hardware does on a write. Describe the hardware's rule bit by bit, then turn each part into a mask operation:

| Register | Hardware rule for a write of `v` | Mask operations involved |
|---|---|---|
| Plain `rw` | The register becomes `v` | Assignment |
| BSRR → ODR | Low 16 bits of `v` set pins, high 16 bits reset them, set wins | Split `v` with `& 0xFFFF` and `>> 16`, then clear with `& ~`, then set with `\|`. Doing the reset before the set is what makes set win. |
| `rc_w1` (write 1 to clear) | Each 1 in `v` clears that flag, each 0 leaves it | Clearing bits: `& ~` |

The `reg |= flag` bug on an `rc_w1` register is then easy to see: the value written is "every flag currently set, plus one more", so every set flag is cleared.

For the full GPIO picture (what each register is for, the reset values, and the AFR split between pins 0–7 and 8–15), see [gpio.md](gpio.md): MODER in 1.3, BSRR in 1.6, and AFR in 1.7.

## 1.9 `<bit>`: the C++20 bit library

These are all `constexpr` and only accept **unsigned** integer types. Passing a signed value doesn't compile:

```
error: no matching function for call to 'popcount'
note: because 'int' does not satisfy '__libcpp_unsigned_integer'
```

| Function | Returns | Example (checked) |
|---|---|---|
| `std::popcount(x)` | Number of 1 bits | `popcount(0xF0u)` is 4 |
| `std::countl_zero(x)` | Leading zeros, counted from the top | `countl_zero(uint8_t{0x10})` is 3 |
| `std::countr_zero(x)` | Trailing zeros (= index of lowest set bit) | `countr_zero(0x40u)` is 6 |
| `std::countl_one`, `std::countr_one` | Leading and trailing 1s | |
| `std::bit_width(x)` | Bits needed to represent `x` | `bit_width(5u)` is 3 |
| `std::has_single_bit(x)` | True if `x` is a power of two | `has_single_bit(64u)` is true |
| `std::bit_ceil(x)` / `std::bit_floor(x)` | Next and previous power of two | 8 and 4 for 5 |
| `std::rotl(x, s)` / `std::rotr(x, s)` | Rotate (bits wrap around) | `rotl(uint8_t{0b1000'0001}, 1)` is `0b00000011` |
| `std::bit_cast<To>(from)` | Reinterpret the bytes of an object as another type | `bit_cast<uint32_t>(1.0f)` is `0x3f800000` |
| `std::endian::native` | `std::endian::little` or `big` | little on this Mac, and on Cortex-M |

`countr_zero` is how you turn a mask like `0x0000'0400` back into its position (10). For zero it returns the full width (32 for a `std::uint32_t`), because every bit is a trailing zero. A zero mask has no position, so a function built on it should treat 0 as an error.

`has_single_bit` and `bit_width` combine well for range checks on powers of two: `bit_width(x)` is `n + 1` for `x == 2^n`, so "a power of two no larger than 512 (2⁹)" means `has_single_bit(x)` and `bit_width(x) <= 10`. `bit_cast` replaces the old `memcpy` and `union` tricks for type punning, which is something you need for packing floats into protocol frames.

On Cortex-M3 and above, `countl_zero` compiles to a single `CLZ` instruction.

**Rejecting bad input at compile time.** A `throw` is allowed in a `constexpr` function, as long as it isn't reached during constant evaluation. If a call in a constant expression does reach it, compilation fails. So a branch like `if (mask == 0) throw "mask must not be zero";` turns a bad compile-time argument into an error:

```
error: static assertion expression is not an integral constant expression
note: subexpression not valid in a constant expression
note: in call to 'pos(0)'
```

At runtime the same call throws normally. Many embedded builds disable exceptions, and there the branch only guards compile-time use.

## 1.10 `std::bitset<N>`

A fixed-size set of `N` bits with named operations:

```cpp
std::bitset<8> bs{0b1010'0000};
bs.set(0);
bs.flip(7);
std::cout << bs << " count=" << bs.count() << " ulong=" << bs.to_ulong();
```

Output: `00100001 count=2 ulong=33`.

| Member | Meaning |
|---|---|
| `set(n)`, `reset(n)`, `flip(n)` | Change one bit (`set()` with no argument sets them all) |
| `test(n)` | Bounds-checked read. Throws `std::out_of_range`. |
| `operator[]` | Unchecked access |
| `count()`, `size()` | Number of 1 bits, and `N` |
| `all()`, `any()`, `none()` | Whole-set tests |
| `to_ulong()`, `to_ullong()`, `to_string()` | Conversions |
| `&`, `\|`, `^`, `~`, `<<`, `>>` | Same as for integers |

It's good for flags in application code and for printing. It's **not** suitable for registers: you can't place it on a hardware address, its layout and size are unspecified (8 bytes here even for `bitset<8>`), and `test()` can throw, which many embedded builds disable.

## 1.11 Printing bits with `std::format`

| Spec | Effect | Example for `uint8_t{5}` |
|---|---|---|
| `{:b}` | Binary | `101` |
| `{:08b}` | Zero-padded to 8 digits | `00000101` |
| `{:#010b}` | `0b` prefix, total width 10 (prefix counts) | `0b00000101` |
| `{:#0{}b}` with an extra argument | Width from an argument | See `log_bits` in `src/bits.cpp` |
| `{:#010x}` | Hex, for 32-bit registers | `0x00000005` |

**Width from an argument.** In `{:#0{}b}`, the inner `{}` takes the width from the next argument. The width includes the 2-character `0b` prefix, so to show every bit of a type you pass the number of bits plus 2:

```cpp
std::format("{:#0{}b}", std::uint16_t{5}, 16 + 2)   // "0b0000000000000101"
```

The number of bits in a type `T` is `sizeof(T) * 8` (`CHAR_BIT` is 8 on every platform you'll meet), or `std::numeric_limits<T>::digits` for an **unsigned** `T`. For a signed type, `digits` doesn't count the sign bit: `std::numeric_limits<std::int8_t>::digits` is 7, not 8.

**Negative values.** A negative signed value prints with a minus sign, not as its bit pattern: `int8_t{-3}` printed `-0b0000011`. Convert to the unsigned type of the same size first, `std::make_unsigned_t<T>` from `<type_traits>`, to see the two's-complement bits: `0b11111101`. The conversion is well defined: C++20 guarantees two's complement, and signed-to-unsigned conversion is modulo 2ⁿ.

`std::uint8_t` prints as a number with `std::format`, not as a character (unlike `std::cout << u8`).

## 1.12 C bit-fields: why register code avoids them

```cpp
struct Moder { std::uint32_t pin0 : 2; std::uint32_t pin1 : 2; /* ... */ };
```

This looks perfect for registers, but the bit order, padding, and the size of the access the compiler emits are all **implementation-defined**. A write to one 2-bit field may compile to a byte or halfword store, and some peripherals require 32-bit access. This is why CMSIS uses masks and shifts. Bit-fields are fine for packing data in RAM when the exact layout doesn't matter.

## 1.13 `enum class` for field values

A field with a few named values (such as a pin mode) is a good fit for a scoped enum with a fixed underlying type:

```cpp
enum class PinMode : std::uint32_t { Input = 0b00, Output = 0b01, Alternate = 0b10, Analog = 0b11 };
```

You can't pass a `PinMode` where a `std::uint32_t` is expected by accident, and that's the point. Converting it is explicit:

| Conversion | Write |
|---|---|
| Enum to integer | `static_cast<std::uint32_t>(mode)` |
| Enum to its underlying type, generically | `static_cast<std::underlying_type_t<PinMode>>(mode)` |
| Integer to enum | `static_cast<PinMode>(bits)` |

Without the cast, `std::uint32_t v = PinMode::Output;` fails:

```
error: cannot initialize a variable of type 'std::uint32_t' (aka 'unsigned int') with an rvalue of type 'PinMode'
```

C++23 adds `std::to_underlying(mode)`. It isn't in C++20: `error: no member named 'to_underlying' in namespace 'std'`.

## 1.14 Packing several fields into one word

Protocols and registers often pack several values into one word. Describe the layout as a table of bit ranges first:

| Bits | Field | Width | Position |
|---|---|---|---|
| 31:28 | type | 4 | 28 |
| 27:16 | id | 12 | 16 |
| 15:0 | payload | 16 | 0 |

Position is the low end of the range, and width is `high - low + 1`. Packing is then one field write per row (1.3), starting from 0. Unpacking is one field read per row. Masking each value to its width before shifting is what stops an oversized value from spilling into its neighbour.

**Narrowing when unpacking.** Field reads return `std::uint32_t`, but the struct members are usually smaller. Brace-initializing them from a non-constant `std::uint32_t` is a narrowing error, even when you know the value fits:

```cpp
struct Frame { std::uint8_t type; std::uint16_t id; std::uint16_t payload; };
return { w >> 28, (w >> 16) & 0xFFF, w & 0xFFFF };
```

```
error: non-constant-expression cannot be narrowed from type 'std::uint32_t' (aka 'unsigned int') to 'std::uint8_t' (aka 'unsigned char') in initializer list [-Wc++11-narrowing]
```

`static_cast` each value to the member's type to say the narrowing is intended.

Two C++20 features make such structs pleasant to use:

- **Designated initializers:** `Frame{ .type = 0xA, .id = 0x123, .payload = 0xBEEF }`. Members must be named in declaration order.
- **Defaulted comparison:** `friend bool operator==(const Frame&, const Frame&) = default;` compares member by member.

## 1.15 Byte order

A `std::uint32_t` is 4 bytes. Byte `k` (0 = least significant) is bits `8k+7 : 8k`, so `0x1122'3344` has byte 0 = `0x44` and byte 3 = `0x11`.

**Endianness** is the order those bytes sit in memory:

| Order | Byte at the lowest address | Used by |
|---|---|---|
| Little-endian | Least significant (`0x44`) | x86, ARM Cortex-M, this Mac |
| Big-endian | Most significant (`0x11`) | Network protocols ("network byte order"), many sensors and file formats |

Swapping the byte order means byte 0 moves to byte 3, byte 1 to byte 2, and so on: `0x1122'3344` becomes `0x4433'2211`. Each byte is a field of width 8, so moving one is a mask and a shift. For example, the byte in bits 15:8 moves to bits 23:16 with `(x & 0x0000'FF00) << 8`. Do that for each byte and OR the results. C++23 has `std::byteswap`; C++20 doesn't.

**Choosing at compile time.** `std::endian::native` (1.9) is a constant, so you can branch on it with `if constexpr`. The branch not taken is discarded, and there's no runtime test:

```cpp
if constexpr (std::endian::native == std::endian::little) {
    // little-endian code
} else {
    // big-endian code
}
```

## 1.16 Shift-register history

A `std::uint8_t` can hold the last 8 samples of a 1-bit signal, such as a button: shift left by one each tick and put the newest sample in bit 0. The oldest sample falls off the top. Then the whole history is a number you can compare:

| `history` | Meaning |
|---|---|
| `0xFF` | The last 8 samples were all 1 |
| `0x00` | The last 8 samples were all 0 |
| anything else | The signal changed within the last 8 samples |

That's a cheap **debouncer**. A mechanical switch flickers for a few milliseconds when pressed, so you only change the debounced state when the history is all ones or all zeros, and keep the previous state otherwise.

The promotion rules (1.5) apply. `history << 1` is an `int`, so for `0xFF` it's 510 (`0x1FE`), and bit 7 hasn't fallen off at all. It only drops when you store the result back into the `std::uint8_t`, which is what you want here. Make that narrowing explicit with `static_cast<std::uint8_t>(...)`. A `bool` sample promotes to 0 or 1, so `(history << 1) | sample` works directly.

## 1.17 Quick reference

| I want to... | Use |
|---|---|
| Set / clear / toggle bit `n` | `\|= 1u << n` / `&= ~(1u << n)` / `^= 1u << n` |
| Test bit `n` | `(x >> n) & 1u` |
| Make a `w`-bit mask | `mask = (1u << w) - 1` (for `w < 32`); for `w` up to 32 see 1.6 |
| Read field (`p`, `w`) | `(x >> p) & mask` |
| Write field (`p`, `w`) | `x = (x & ~(mask << p)) \| ((v & mask) << p)` |
| Set or reset a GPIO pin atomically | `BSRR = 1u << pin` / `BSRR = 1u << (pin + 16)` |
| Clear a write-1-to-clear flag | `reg = flag;` (not `\|=`) |
| Count set bits | `std::popcount` |
| Find the lowest set bit | `std::countr_zero` |
| Check for a power of two | `std::has_single_bit` |
| Reinterpret a float as bits | `std::bit_cast<std::uint32_t>` |
| Flags in normal code, with printing | `std::bitset<N>` |
| Avoid promotion surprises | Work in `std::uint32_t`, cast down at the end |
| Avoid shift UB | Unsigned only, `1u` / `1ull`, count < width |
| Change a `volatile` register | Read into a local, modify, write back once |
| Enum value to bits | `static_cast<std::uint32_t>(e)` |
| Narrow an unpacked field | `static_cast<std::uint8_t>(...)` |
| Swap byte order | Mask and shift each byte (C++23: `std::byteswap`) |
| Branch on byte order | `if constexpr (std::endian::native == std::endian::little)` |
| Number of bits in `T` | `sizeof(T) * 8`, or `std::numeric_limits<T>::digits` for unsigned `T` |

---

# Part 2: Exercises

## Graded problems

These are in [problems/bits/](../problems/bits/). Each problem has a statement (`problem.md`), the code you start from (`starter.hpp`), your work (`solution.hpp`), and GoogleTest tests (`test.cpp`). Edit `solution.hpp` until its tests pass:

```sh
cmake --build build
ctest --test-dir build -R bits/ --output-on-failure        # all bits problems
ctest --test-dir build -R bits/02_fields/                  # one problem
```

The tests are built with UBSan, so undefined behaviour (such as `1u << 32`) fails the test even when the answer happens to look right.

| Problem | Covers | Read first |
|---|---|---|
| [01_bit_ops](../problems/bits/01_bit_ops/problem.md) | `set_bit`, `clear_bit`, `toggle_bit`, `test_bit` | 1.2, 1.3 |
| [02_fields](../problems/bits/02_fields/problem.md) | `read_field`, `write_field`, including `width == 32` | 1.3, 1.6 |
| [03_format_bits](../problems/bits/03_format_bits/problem.md) | Full-width binary strings with `std::format`, signed values | 1.5, 1.11 |
| [04_gpio_moder](../problems/bits/04_gpio_moder/problem.md) | 2-bit pin modes in `MODER` | 1.3, 1.13, gpio.md 1.3 |
| [05_gpio_bsrr](../problems/bits/05_gpio_bsrr/problem.md) | Atomic set/reset through `BSRR` | 1.8, gpio.md 1.6 |
| [06_w1c](../problems/bits/06_w1c/problem.md) | Write-1-to-clear flags and the `\|=` bug | 1.8 |
| [07_gpio_af](../problems/bits/07_gpio_af/problem.md) | Alternate-function numbers across `AFR[0]` and `AFR[1]` | 1.3, 1.7, gpio.md 1.7 |
| [08_bit_tools](../problems/bits/08_bit_tools/problem.md) | `std::countr_zero`, `std::popcount`, `std::has_single_bit` | 1.9 |
| [09_pack_frame](../problems/bits/09_pack_frame/problem.md) | Packing three fields into one word and back | 1.3, 1.14 |
| [10_byteswap](../problems/bits/10_byteswap/problem.md) | Byte order, `std::endian` | 1.9, 1.15 |
| [11_debounce](../problems/bits/11_debounce/problem.md) | Shift-register debouncing, promotion on `uint8_t` shifts | 1.5, 1.16 |

Everything needed to solve each problem is in the sections listed (in this file unless another file is named).

## Explore

These have no single right answer to test. Do them in the scratch file `src/bits.cpp`.

1. **Promotion traps.** Without running it first, predict the type and value of each expression, then print them to check. Use `std::is_same_v` for the types.
   - `~std::uint8_t{0}`
   - `std::uint8_t{0x80} << 1`
   - `std::uint8_t{200} + std::uint8_t{100}`
   - `(std::uint8_t{0xF0} & 0x0F) == 0`
   - `~std::uint8_t{0x0F} == 0xF0`

   Then write one line for each that gets the result you'd actually want.

2. **Register map struct.** Define `struct GpioRegs { volatile std::uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2]; };`. `static_assert` that `offsetof(GpioRegs, ODR) == 0x14`, `offsetof(GpioRegs, BSRR) == 0x18`, and `sizeof(GpioRegs) == 0x28`. Create one in RAM, drive it through a `GpioRegs*` with your solutions to problems 04 and 05, and print each register in hex. Then try `++regs.ODR` and read the deprecation warning.

3. **`std::bitset` comparison.** Redo problem 01 with `std::bitset<32>`. Print `sizeof` for both versions, call `test(40)` inside a `try` block, and write two sentences in a comment on why you'd use one in application code but not for a register.
