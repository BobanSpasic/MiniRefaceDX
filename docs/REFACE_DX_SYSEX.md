# Yamaha Reface DX SysEx protocol reference

## Authoritative source

Yamaha, **reface CS/DX/CP/YC Data List**, Reface DX sections:
- MIDI Data Format, printed pages 6-7 (parameter change, bulk dump,
  dump request and parameter request).
- MIDI Data Table, printed pages 8-9 (block addresses, sizes and voice
  parameter addresses).

Official PDF:
https://data.yamaha.com/files/download/other_assets/7/794817/reface_en_dl_b0.pdf

The Reface DX model ID in these messages is `05H`; the group bytes are
`7FH 1CH`. Do not confuse this with the Reface CS model ID or with DX7 SysEx.

## Message families

All messages start with `F0 43`, use the device-number nibble in the third
byte, then group `7F 1C` and model `05`.

| Message | Third byte | Following fields |
|---|---:|---|
| Bulk dump | `0n` | two 7-bit byte-count bytes, model, 3-byte address, data, checksum, F7 |
| Parameter change | `1n` | model, 3-byte address, one or more data bytes, F7 |
| Dump request | `2n` | model, 3-byte address, F7 |
| Parameter request | `3n` | model, 3-byte address, F7 |

For parameter changes with parameters whose data size is greater than one byte,
Yamaha specifies that the appropriate number of data bytes is transmitted.
The address table defines each parameter's size.

## Bulk dump byte count and checksum

Yamaha defines the byte count as the number of bytes from Model ID through the
last data byte, excluding the checksum. Therefore:

```
byte_count = 1 (model ID) + 3 (address) + data_length
```

The two count bytes are 7-bit high and low portions. The checksum is selected
so that the low seven bits of the sum of model ID, start address, data and
checksum equal zero:

```
checksum = (-sum(model_id, address[3], data[])) & 0x7F
```

`src/midi/reface_dx_sysex.h` implements these framing rules, validates bulk
blocks, decodes parameter-change messages into a non-owning data view, and
decodes parameter/dump request addresses. `src/voice/reface_dx_voice.h` emits
the seven blocks of a raw voice dump as separate SysEx messages.

`src/voice/reface_dx_voice_assembler.h` accepts voice blocks in any order.
Header and footer are optional markers; a raw voice is complete when the
common block and all four operator blocks have arrived. Identical duplicate
blocks are harmless, conflicting duplicates are rejected, and blocks from a
different device number are rejected once assembly starts. Unrelated blocks
are not incorporated into the voice.

## Voice block sizes from Yamaha's table

The published bulk-dump table gives these byte counts (including model ID,
address and data, excluding checksum):

| Block | Address | Byte count | Data bytes |
|---|---|---:|---:|
| System common | `00 00 00` | `0x24` (36) | 32 |
| Voice bulk header | `0E 0F 00` | `0x04` (4) | 0 |
| Voice common | `30 00 00` | `0x2A` (42) | 38 |
| Operator 1–4 | `31 00–03 00` | `0x20` (32) | 28 each |
| Voice bulk footer | `0F 0F 00` | `0x04` (4) | 0 |

The voice blocks may arrive in any order and header/footer markers may be
omitted. The assembler accepts this ordering and omission behavior. Because
this project's raw `VoiceData` requires all five data blocks, it reports a
complete voice only after common and all four operator blocks are present.
This is a raw-data completeness rule, not a claim that every Yamaha transfer
must contain every block.

## Implementation scope

Implemented:
- Parameter-change message construction and receive decoding.
- Parameter-request and dump-request construction and address decoding.
- Bulk-block construction and count/checksum validation.
- Raw voice block model and seven-message bulk voice dump serialization.
- Device number, address and 7-bit data validation.

Not yet implemented:
- Bulk-dump receive decoding beyond the validated block interface used by the voice assembler.
- Semantic voice parameter metadata and value-range validation.
- Real-device capture/replay tests.

No Yamaha factory voice data is included or redistributed by this protocol
module.
