# Porting plan and implementation status

MiniRefaceDX is a separate Raspberry Pi 4 / Circle project targeting close Yamaha Reface DX reproduction and native Reface DX SysEx compatibility. The original MiniDexed repository and TX81Z code are not modified.

## 1. Platform baseline — implemented

- Pinned the MiniDexed-compatible Circle/Newlib dependency chain.
- Added a standalone Circle Pi 4 application, build script and CI cross-build.
- Added PWM stereo audio, SD-card persistence, DIN UART MIDI and up to eight USB MIDI interfaces.
- Added independent per-USB-device SysEx assembly and same-transport/cable reply routing.
- Added runtime INI configuration and HD44780, SSD1306, ST7789 and console display support.

See [Circle dependencies and build](CIRCLE_SUBMODULES_AND_BUILD.md) and [hardware configuration](MINIDEXED_INTEGRATION.md).

## 2. Engine provenance and source audit — integrated, compliance obligations ongoing

The synthesis engine originates from [PicoFaceDX](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX), derived from [RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu). The candidate engine license was confirmed as GPLv3, and the project includes GPLv3 terms.

Continue to:
- Preserve upstream copyright/license notices and local modification records.
- Review provenance for imported/adapted files.
- Verify bundled factory presets and other assets separately; engine licensing does not automatically cover assets.
- Provide corresponding source and GPLv3-required materials when distributing binaries.

See [third-party notices](THIRD_PARTY_NOTICES.md).

## 3. Portable synthesis core — implemented, sound calibration pending

Integrated four operators, all twelve algorithms, envelopes, LFO, pitch envelope, voice allocation and two effects slots. FM1-RDX DSP/performance work includes operator coefficient derivation, AM clamping, attack-aware allocation and a bounded block-render path with host equivalence tests.

Remaining: verify behavior against Yamaha documentation and physical reference captures, calibrate envelopes/keyboard scaling/effects, and measure Pi 4 worst-case CPU/render time at target polyphony.

## 4. Platform adapter and panel — integrated, physical validation pending

The standalone Circle app binds the runtime to PWM audio, MIDI, SD storage, display and GPIO input. The panel provides Voice Common, Operator, Effects and System pages, voice-name editing, byte-wise multi-byte editing, program navigation and save operations.

The panel is independent of MiniDexed's DX7-specific menu. The engine remains single-instance because the imported engine uses global `RDX_State`.

Remaining: boot the firmware on Pi 4, validate display wiring and controls, measure audio deadlines and stress-test simultaneous USB/DIN MIDI.

## 5. Reface DX MIDI and SysEx — implemented in software, hardware interoperability pending

Implemented Yamaha identity, voice/system dumps, parameter change/request, dump request/reply, channel MIDI, extended MIDI Control Mode mappings, concatenated `.syx` import/export and bounded fragmented SysEx processing.

Remaining: compare captures and complete voice/system round-trips with a physical Reface DX. Do not infer DX7 or TX81Z compatibility from shared Yamaha branding.

## 6. Validation and release gates

- Host CTest and WAV utility tests pass in CI.
- Circle Pi 4 firmware cross-build passes in CI.
- Physical Pi 4 boot, real-time audio timing/underruns, display/control tests, USB/DIN stress tests and Reface DX SysEx/audio comparisons are not yet evidenced.

Use [VALIDATION.md](VALIDATION.md) and [DEVICE_TEST_PROCEDURE.md](DEVICE_TEST_PROCEDURE.md) to record results. A successful host build or cross-build is not a substitute for hardware validation.
