# Debounce a button

**Read first:** [bits.md 1.5 Pitfall: integral promotion](../../../docs/bits.md#15-pitfall-integral-promotion), [bits.md 1.16 Shift-register history](../../../docs/bits.md#116-shift-register-history)

A mechanical button bounces: for a few milliseconds after a press or release, its reading flickers between 0 and 1. A common fix is to keep the last 8 readings as bits of a `std::uint8_t`.

Each tick, `tick(raw)`:

1. shifts `history_` left by one and puts the new reading (`raw`) in bit 0,
2. marks the button **pressed** when `history_` is `0xFF` (8 high readings in a row),
3. marks it **released** when `history_` is `0x00` (8 low readings in a row),
4. otherwise keeps the previous state,

and returns the (possibly updated) state.

The button starts released with an empty history. `pressed()` is provided.

## Example

```
Debouncer d;
// 7 high readings: still released
// 8th high reading: tick returns true
// one low reading (a glitch): still pressed
// 8 low readings in a row: released
```

## Hints

- `history_ << 1` is an `int`, not a `std::uint8_t`. See [bits.md 1.5](../../../docs/bits.md). What happens to bit 7 when you store it back?
