# Reface DX MIDI and SysEx

## Implemented

- sysex_stream_parser.h: bounded incremental framing; payload callback excludes F0/F7; real-time bytes are reported separately.
- reface_dx_sysex.h: Yamaha Reface DX builders, classification, parameter/address decoding, byte-count and checksum validation.
- reface_dx_parameters.h: voice common/operator address map, semantic validation and Yamaha MIDI Control Mode CC mapping.
- reface_dx_system.h: 32-byte system-common data, parameter sizes, value ranges and validation.
- reface_dx_voice_assembler.h: fixed-storage, out-of-order five-data-block voice assembler; optional header/footer.
- reface_dx_sysex_handler.h: identity reply, system-common bulk receive/transmit, parameter change/request, voice bulk receive, dump request and seven-block response.
- reface_dx_midi_adapter.h: MIDI note, CC, pitch bend, channel-mode and program-change dispatch; MIDI Control Mode gating, omni receive, Active Sensing timeout recovery and explicit outgoing SysEx operations.
- MIDI parser and SysEx helpers use bounded buffers and no heap allocation in the byte-stream path.

## Program and system storage

The program store uses the versioned .rdxv codec for 4 banks × 8 programs. System settings use the separate .rdxs codec. These file formats are private to MiniRefaceDX and are not Yamaha SysEx formats. SysEx output is supplied by the platform adapter.

See docs/REFACE_DX_SYSEX.md and docs/VALIDATION.md.
