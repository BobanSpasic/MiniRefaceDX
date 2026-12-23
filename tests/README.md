# Host tests

Portable host tests do not require Circle or Raspberry Pi hardware.

- sysex_stream_parser_test.cpp: fragmented SysEx, real-time interleaving, malformed statuses, restarts and overflow.
- reface_dx_sysex_test.cpp: parameter change/request, dump request, bulk lengths, Yamaha checksums and addresses.
- reface_dx_voice_test.cpp: seven-block voice dump serialization.
- reface_dx_parameters_test.cpp: common/operator address mapping, value ranges and MIDI Control Mode CC mapping.
- reface_dx_system_test.cpp: 32-byte system-common data and parameter sizes/ranges.
- reface_dx_system_file_test.cpp and reface_dx_system_store_test.cpp: system settings file codec, CRC and persistence.
- reface_dx_sysex_handler_test.cpp: identity reply, system-common/voice dump receive, parameter requests/changes and dump responses.
- reface_dx_midi_adapter_test.cpp: channel messages, pitch bend, CC, MIDI Control Mode gating, omni channel, Active Sensing, program store and outgoing SysEx.
- reface_dx_voice_assembler_test.cpp: out-of-order assembly, optional markers, duplicate and device handling.
- reface_dx_voice_file_test.cpp and reface_dx_file_store_test.cpp: versioned voice file round-trip, CRC and program bank persistence.
- rdx_engine_smoke_test.cpp: imported engine compile/render smoke test.
- rdx_voice_adapter_test.cpp: raw voice ↔ packed patch conversion.
- rdx_engine_adapter_test.cpp: engine facade, live parameter updates, all twelve algorithm paths and effects rendering.
- reface_dx_audio_adapter_test.cpp: mono/stereo MiniDexed buffer adapter, gain and block validation.
- reface_dx_runtime_test.cpp: runtime initialization, audio, program save/load and system-settings persistence across restart.
- reface_dx_editor_test.cpp: common/name, operator, effects and system menu model.
- reface_dx_callback_output_test.cpp: callback SysEx output and MIDI cable routing.
- reface_dx_circle_bridge_test.cpp: deferred MIDI processing, fragmented SysEx, queue overflow and Active Sensing.
- reface_dx_sysex_tx_queue_test.cpp: bounded transmit queue, device/cable preservation and overflow accounting.
- reface_dx_syx_file_test.cpp: concatenated multi-voice Yamaha .syx bank export/import with system settings.

Run CMake configure, build and CTest from the repository root. Hardware interoperability and Pi 4 timing results belong in docs/VALIDATION.md.
