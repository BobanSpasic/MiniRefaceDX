# Reface DX MIDI and SysEx

This module owns Reface DX-specific message parsing, validation, serialization
and transport-independent protocol logic.

## Implemented

- `sysex_stream_parser.h`: incremental MIDI SysEx framing with a caller-chosen
  fixed buffer capacity, real-time-byte interleaving, malformed-status abort,
  restart handling and overflow discard.
- `reface_dx_sysex.h`: Yamaha Reface DX message builders for parameter change,
  parameter request, dump request and bulk-dump blocks; bulk-block checksum and
  length validation; documented voice block addresses and sizes.
- No dynamic allocation is performed by these protocol helpers.

## Not implemented

There is not yet a receiver/decoder for parameter changes, a multi-block voice
dump assembler, address allow-list validation, or parameter-specific value
validation. The helpers validate the framing layer only.

The final receive-buffer capacity must be chosen against verified full voice
dump traffic and the MiniDexed memory budget. SysEx processing must not block
the audio render path.

See [the protocol reference](../../docs/REFACE_DX_SYSEX.md).
