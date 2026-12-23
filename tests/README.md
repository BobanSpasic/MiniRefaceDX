# Host tests

Portable host tests do not require Circle or Raspberry Pi hardware.

- sysex_stream_parser_test.cpp: fragmented SysEx, real-time interleaving, malformed statuses, restarts and overflow.
- reface_dx_sysex_test.cpp: parameter change/request, dump request, bulk lengths, Yamaha checksums and addresses.
- reface_dx_voice_test.cpp: seven-block voice dump serialization.
- reface_dx_parameters_test.cpp: common/operator address mapping, value ranges and semantic validation.
- reface_dx_sysex_handler_test.cpp: identity reply, voice dump receive, parameter request/change and dump response.
- reface_dx_midi_adapter_test.cpp: channel messages, pitch bend, CC, program load/save contract and SysEx stream dispatch.
- reface_dx_voice_assembler_test.cpp: out-of-order assembly, optional markers, duplicate and device handling.
- reface_dx_voice_file_test.cpp: versioned voice file round-trip, CRC and malformed-file rejection.
- reface_dx_file_store_test.cpp: SD/newlib-style file program store, bank mapping and corruption detection.
- rdx_engine_smoke_test.cpp: imported engine compile/render smoke test.
- rdx_voice_adapter_test.cpp: raw voice ↔ packed patch conversion.
- rdx_engine_adapter_test.cpp: engine facade, live parameter updates and effects rendering.

Run CMake configure, build and CTest from the repository root. Hardware interoperability and Pi 4 timing results belong in docs/VALIDATION.md.
