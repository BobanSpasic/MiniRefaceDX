# Reface DX MIDI and SysEx

This module owns Reface DX-specific message parsing, validation, serialization
and transport-independent protocol logic.

## Implemented

- `sysex_stream_parser.h`: incremental MIDI SysEx framing with a caller-chosen
  fixed buffer capacity, real-time-byte interleaving, malformed-status abort,
  restart handling and overflow discard.
- The parser is transport- and platform-independent and does not allocate.

## Not implemented

The stream parser does not interpret Yamaha manufacturer/model IDs, Reface DX
addresses, parameter IDs, payload layouts, voice dump formats or checksums.
Those require authoritative documentation and reference-device captures.
The final message-size limit must be based on verified Reface DX formats and
the MiniDexed memory budget, not inherited from the DX7 implementation.

SysEx processing must not block the audio render path.
