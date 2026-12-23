# Reface DX MIDI and SysEx

## Implemented

- sysex_stream_parser.h: bounded incremental framing; payload callback excludes F0/F7; real-time bytes are reported separately.
- reface_dx_sysex.h: Yamaha Reface DX builders, classification, parameter/address decoding, byte-count and checksum validation.
- reface_dx_parameters.h: voice common/operator address map, semantic validation and Yamaha MIDI Control Mode CC mapping.
- reface_dx_system.h: 32-byte system-common data, parameter sizes, value ranges and validation.
- reface_dx_voice_assembler.h: fixed-storage, out-of-order five-data-block voice assembler; optional header/footer.
- reface_dx_sysex_handler.h: identity reply, system-common bulk receive/transmit, parameter change/request, voice bulk receive, dump request and seven-block response.
- reface_dx_midi_adapter.h: MIDI note, CC, pitch bend, channel-mode and program-change dispatch; MIDI Control Mode gating and omni receive; platform-supplied program store.
- MIDI parser and SysEx helpers use bounded buffers and no heap allocation in the byte-stream path.

## Program storage

The file store uses the versioned .rdxv codec and stores 4 banks × 8 programs. The format is private to MiniRefaceDX and is not a Yamaha SysEx file format. SysEx output is supplied by the platform adapter.

See the protocol reference and validation status in docs.
