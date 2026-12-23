# Reface DX voice model

The first voice representation is deliberately a raw Yamaha block model:

- 38 bytes of voice-common data at address `30 00 00`;
- four 28-byte operator data blocks at `31 00 00` through `31 03 00`.

These sizes and addresses come from Yamaha's official Reface DX Data List.
This layer does not yet assign C++ fields to individual bytes, decode the
voice-name or validate individual parameter ranges.

`reface_dx_voice.h` serializes a complete voice into seven separate SysEx
bulk-block messages: bulk header, voice common, four operators, and bulk
footer. The sink interface lets the platform adapter schedule transport writes
without introducing MIDI-device or Circle dependencies into the voice model.

The corresponding host test checks block order, addresses, byte counts,
checksums and transport-failure handling.
