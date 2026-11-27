# Write-1-to-clear status flags

**Read first:** [bits.md 1.8 Read-modify-write and atomic set/reset registers](../../../docs/bits.md#18-read-modify-write-and-atomic-setreset-registers)

Many status registers are **write-1-to-clear** (W1C). Writing 1 to a flag bit clears that flag, and writing 0 leaves it alone. The flags `RXNE`, `TC` and `ORE` are provided.

Write `w1c_write(sr, value)`, which simulates writing `value` to a W1C register whose current contents are `sr`.

## Example

```
std::uint32_t sr = RXNE | TC | ORE;
w1c_write(sr, TC);           // the right way to clear TC
// sr == RXNE | ORE
```

## Why it matters

The usual `reg |= FLAG` pattern is a bug on a W1C register. It reads every flag that's currently set, ORs in one more, and writes them all back as 1s, which clears all of them. One of the tests checks that your simulation shows this bug:

```
std::uint32_t sr = RXNE | TC | ORE;
w1c_write(sr, sr | TC);      // what "sr |= TC" does on real hardware
// sr == 0, so RXNE and ORE were lost
```
