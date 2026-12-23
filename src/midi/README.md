# Reface DX MIDI and SysEx

## Implemented

- sysex_stream_parser.h: bounded incremental framing; payload callback excludes F0/F7; real-time bytes are reported separately.
- reface_dx_sysex.h: Yamaha Reface DX builders, classification, parameter/address decoding, byte-count and checksum validation.
- reface_dx_parameters.h: voice common/operator address map and Yamaha value-range validation.
- reface_dx_voice_assembler.h: fixed-storage, out-of-order five-data-block voice assembler; optional bulk header/footer.
- reface_dx_sysex_handler.h: identity reply, parameter change/request, bulk voice receive, dump request and seven-block response.
- reface_dx_midi_adapter.h: MIDI note, CC, pitch bend, channel-mode and program-change dispatch; uses a platform-supplied program store.
- MIDI protocol code uses bounded buffers and does not allocate in the byte parser.

## Program storage

The file store uses the versioned .rdxv codec and stores 4 banks × 8 programs. The format is private to MiniRefaceDX and is not a Yamaha SysEx file format. SysEx output is supplied by the platform adapter.

See the protocol reference and validation status in docs.
