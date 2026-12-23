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

The current implementation in `src/midi/reface_dx_sysex.h` implements these
framing rules and validates a complete bulk block. The raw voice model in
`src/voice/reface_dx_voice.h` emits the seven blocks of a complete voice dump
as separate SysEx messages in header/common/operator-1-through-4/footer order. It does not yet validate
whether a given address is a permitted block or whether its data bytes are
within the parameter-specific ranges.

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

The complete voice dump is a sequence of blocks. Yamaha notes that the blocks
between bulk header and bulk footer may be received in different orders and
that some may be omitted, but irrelevant blocks are not accepted. The project
will implement full voice-dump assembly only after the block sequencing and
device interoperability behavior have test coverage.

## Implementation scope

Implemented:
- Parameter-change message construction.
- Parameter-request and dump-request message construction.
- Bulk-block construction and count/checksum validation.
- Raw voice block model and seven-message bulk voice dump serialization.
- Device number, address and 7-bit data validation.

Not yet implemented:
- Parameter-change / dump / request receive decoders.
- Block allow-list and complete voice-dump assembler.
- Parameter address metadata and value-range validation.
- Real-device capture/replay tests.

No Yamaha factory voice data is included or redistributed by this protocol
module.
