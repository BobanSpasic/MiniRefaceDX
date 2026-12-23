# Host tests

Host tests cover portable components without Circle or Raspberry Pi hardware.

Current suites:

- `sysex_stream_parser_test.cpp`: split MIDI SysEx input, real-time-byte
  interleaving, empty messages, malformed statuses, restarts and overflow.
- `reface_dx_sysex_test.cpp`: Yamaha Reface DX parameter-change, parameter
  request, dump request, bulk-block byte counts, checksums, address mapping and
  output-buffer boundaries.
- `reface_dx_voice_test.cpp`: complete seven-block voice dump serialization,
  addresses, block lengths, checksums and transport failure.
- `reface_dx_voice_assembler_test.cpp`: out-of-order receive assembly,
  optional header/footer markers, duplicate policy, device consistency,
  malformed blocks and unsupported addresses.
- `rdx_engine_smoke_test.cpp`: compiles the imported RDX synthesis core,
  initializes a patch, renders note-on samples and checks finite output.
- `rdx_voice_adapter_test.cpp`: verifies raw Yamaha voice-block conversion to
  and from the packed RDX patch structure, including transactional rejection
  of non-7-bit bytes.
- `rdx_engine_adapter_test.cpp`: loads a raw voice through the project facade,
  exercises note/CC calls and checks rendered stereo samples for finite output.

Run from the repository root:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

These are source-level tests. Until the suite has actually run successfully,
and until the hardware tests are complete, no Reface DX interoperability or
Raspberry Pi 4 real-time compatibility is claimed.

Hardware-only measurements and Reface DX interoperability results belong in
[the validation log](../docs/VALIDATION.md).
