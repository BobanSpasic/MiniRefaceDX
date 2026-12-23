# Porting plan

## 1. Establish the platform baseline

- Pin the MiniDexed source revision and Circle version used as the hardware baseline.
- Identify the existing audio callback/block size, sample format, sample rate and timing budget on Raspberry Pi 4.
- Map MiniDexed MIDI input/output, display, buttons, configuration and patch storage interfaces.
- Keep this repository independent; do not modify the original MiniDexed repository or TX81Z code.

## 2. Engine provenance and source audit

Candidate: PicoFaceDX in [PicoVintageSynthCollection](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX), derived from [RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu). The project has confirmation that the candidate engine is GPLv3, and MiniRefaceDX now includes the GPLv3 license text.

Before and during the source port:
- Review source headers and attribution requirements file by file.
- Identify code specific to RP2350, Arduino/ESP32, Pico SDK, and the source project's UI, MIDI dispatch and persistence.
- Port the portable `dx_engine` layer first; do not carry over the PicoFace instrument adapter or board-specific glue.
- Keep a provenance record for every imported or adapted file, including source path, upstream revision and local modifications.
- Verify factory presets and other bundled assets separately; the engine license confirmation does not automatically cover them.

Engine source import may now proceed under GPLv3, subject to the source audit and asset-specific checks above.

## 3. Portable synthesis core

Port only the engine layer initially:
- Four operators and all twelve algorithms.
- Operator frequency modes, detune, feedback and output levels.
- Reface DX amplitude envelopes and pitch envelope.
- LFO behavior and modulation routing.
- Voice allocation, note priority, sustain and release behavior.
- Effects chain, with explicit memory and CPU budgets for Raspberry Pi 4.

The engine interface should accept note, controller and patch events and render audio into a MiniDexed-compatible buffer. It must not depend on Circle or hardware registers.

## 4. MiniDexed adapter

Implement a narrow adapter for:
- Audio rendering and sample-rate/block-size conversion if required.
- MIDI event delivery and outgoing SysEx.
- Timing and any required lookup-table initialization.
- Patch loading/saving using MiniDexed's storage conventions.
- Display and physical controls after the synthesis and protocol layers are stable.

## 5. Reface DX MIDI and SysEx

Implement and test:
- Channel voice messages, program changes and relevant controllers.
- Yamaha identity and device handling where appropriate.
- Parameter change and parameter request.
- Single voice and bulk voice dump receive/transmit.
- Exact address layout, payload lengths, 7-bit data constraints and checksums.
- Safe handling of malformed, truncated and oversized SysEx messages.

Use documented Yamaha specifications and captured reference-device traffic as the authority. Do not assume that a similarly named DX7 or TX81Z message is interchangeable.

## 6. Validation gates

- Host tests for patch parsing, serialization, parameter mapping and SysEx checksums.
- Deterministic engine render tests and regression audio fixtures.
- Build and runtime tests on Raspberry Pi 4.
- Measure worst-case render time with effects enabled and maximum intended polyphony.
- Test voice exchange with Reface DX hardware; test compatible workflows with Dexed and Soundmondo where supported.

A milestone is complete only when its tests and limitations are documented.
