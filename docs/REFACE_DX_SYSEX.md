# Yamaha Reface DX SysEx protocol reference

## Authoritative source

Yamaha, **reface CS/DX/CP/YC Data List**, Reface DX sections:
- MIDI Data Format, printed pages 6–7 (identity, parameter change, bulk dump, dump request and parameter request).
- MIDI Data Table, printed pages 8–9 (system/voice block addresses, sizes and voice parameter addresses).

Official PDF:
https://data.yamaha.com/files/download/other_assets/7/794817/reface_en_dl_b0.pdf

The Reface DX model ID in these messages is 05H; the group bytes are 7FH 1CH. Do not confuse this with the Reface CS model ID or with DX7 SysEx.

## Message families

All Yamaha messages start with F0 43, use the device-number nibble in the third byte, then group 7F 1C and model 05.

| Message | Third byte | Following fields |
|---|---:|---|
| Bulk dump | 0n | two 7-bit byte-count bytes, model, 3-byte address, data, checksum, F7 |
| Parameter change | 1n | model, 3-byte address, one or more data bytes, F7 |
| Dump request | 2n | model, 3-byte address, F7 |
| Parameter request | 3n | model, 3-byte address, F7 |

The universal identity request is F0 7E nn 06 01 F7. The Reface DX identity reply is F0 7E 7F 06 02 43 00 41 53 06 00 00 00 7F F7.

For parameter changes with parameters whose data size is greater than one byte, Yamaha specifies that the appropriate number of data bytes is transmitted. The address table defines each parameter's size.

## Bulk dump byte count and checksum

Yamaha defines the byte count as the number of bytes from Model ID through the last data byte, excluding the checksum:

byte_count = 1 (model ID) + 3 (address) + data_length

The two count bytes are 7-bit high and low portions. The checksum is selected so that the low seven bits of the sum of model ID, start address, data and checksum equal zero:

checksum = (-sum(model_id, address[3], data[])) & 0x7F

## Bulk block sizes

| Block | Address | Byte count | Data bytes |
|---|---|---:|---:|
| System common | 00 00 00 | 0x24 (36) | 32 |
| Voice bulk header | 0E 0F 00 | 0x04 (4) | 0 |
| Voice common | 30 00 00 | 0x2A (42) | 38 |
| Operator 1–4 | 31 00–03 00 | 0x20 (32) | 28 each |
| Voice bulk footer | 0F 0F 00 | 0x04 (4) | 0 |

## Implemented behavior

- System-common block receive, validation, parameter change/request and dump request/reply.
- Voice-common and operator parameter mapping/range validation.
- Voice bulk block receive in arbitrary order, with optional header/footer markers.
- Parameter-change and parameter-request replies.
- Explicit outgoing parameter change/request, system-common dump and seven-message voice dump APIs.
- Concatenated Yamaha .syx file import/export supports system-common data and sequential multi-voice program-bank import/export.
- Voice dump request at the Yamaha Bulk Header address; response emits header, common, OP1–OP4 and footer as seven separate SysEx messages.
- MIDI Control Mode extended CCs map to Yamaha voice parameters and are gated by the System Common MIDI Control setting.

The voice assembler reports completion when the five voice data blocks (common plus four operators) have arrived. Header/footer markers are optional and do not form part of the voice payload. System Common is handled separately from voice assembly.

## Remaining validation

The protocol implementation has host tests, but no real Reface DX capture/replay or hardware interoperability test has been performed. Device-number behavior, timing, large transfer pacing and exact hardware response sequencing still require validation against the instrument.
