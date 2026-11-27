# Pack and unpack a frame

**Read first:** [bits.md 1.3 The five idioms](../../../docs/bits.md#13-the-five-idioms), [bits.md 1.14 Packing several fields into one word](../../../docs/bits.md#114-packing-several-fields-into-one-word)

A protocol packs three fields into one 32-bit word:

| Bits | Field | Width |
|---|---|---|
| 31:28 | `type` | 4 |
| 27:16 | `id` | 12 |
| 15:0 | `payload` | 16 |

`Frame` is provided. Write:

- `pack_frame(frame)`, which returns the packed word. Bits of a field that don't fit its width are dropped, so they must never spill into a neighbouring field.
- `unpack_frame(word)`, which returns the three fields.

## Example

```
pack_frame({ .type = 0xA, .id = 0x123, .payload = 0xBEEF })   == 0xA123'BEEF
unpack_frame(0xA123'BEEF)  == Frame{ 0xA, 0x123, 0xBEEF }
```

## Hints

- This is `write_field` and `read_field` from problem 02, three times each.
