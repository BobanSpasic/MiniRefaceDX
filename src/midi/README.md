# Reface DX MIDI and SysEx

This module will own Reface DX-specific message parsing, validation,
serialization and transport-independent protocol logic.

The parser must be bounded and safe for fragmented MIDI input. SysEx processing
must not block the audio render path. Yamaha framing, addressing, lengths and
checksums will be implemented from authoritative documentation and validated
against reference-device captures.
