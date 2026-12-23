# MiniRefaceDX

A separate Reface DX-inspired four-operator FM synthesizer project targeting the original MiniDexed hardware platform (Raspberry Pi 4 / Circle).

The goal is a close, playable Yamaha Reface DX reproduction with native Reface DX MIDI and SysEx voice exchange. This repository does not modify the original MiniDexed repository or the TX81Z project.

## Implemented in the portable project

- Imported GPLv3 RDX four-operator synthesis core, including envelopes, pitch envelope, LFO, voice allocation and all twelve algorithm code paths.
- Imported two-slot effects host and eight effect processors: Thru, Distortion, Touch Wah, Chorus, Flanger, Phaser, Delay and Reverb.
- Reface DX raw voice representation, parameter address mapping and parameter-range validation.
- Yamaha SysEx framing/builders, checksum validation, parameter changes, parameter requests, dump requests, voice-block receive assembly and seven-message voice dump transmission.
- Universal identity request/reply.
- Channel-aware MIDI note, CC, pitch-bend, channel-mode and program-change dispatch.
- Versioned CRC-protected .rdxv voice files and an SD/newlib-compatible 4-bank × 8-program file store.
- Host tests for protocol, voice model, file persistence, MIDI adapter and synthesis/effects rendering.

## Current integration boundary

The engine and protocol layers are host-buildable and deliberately separate from Circle. RefaceDxEngine currently wraps the imported engine's global RDX_State, so it is a single-instance engine. The platform directory contains a file-backed program store and adapter contracts, but not yet the final Circle audio callback, USB/DIN MIDI registration, MiniDexed menu replacement or full firmware build.

## Validation status

GitHub Actions has confirmed the earlier 10-test host suite. Two additional tests for voice-file encoding and SD program persistence have since been added; their CI run is pending. Host tests do not establish sound equivalence, real-device SysEx interoperability or Raspberry Pi 4 real-time performance. Those require hardware testing.

## Target platform and compatibility goals

- Raspberry Pi 4 running Circle with MiniDexed audio, MIDI, display, buttons and configuration infrastructure.
- Four-operator FM synthesis, all twelve algorithms, Reface DX envelopes/LFO/operator behavior and two effects slots.
- Native Reface DX parameter changes, requests, single-voice/bulk voice dumps and program changes.
- Patch save/load and real Reface DX interoperability.

Compatibility is a validation target, not a claim that the current repository is already a finished hardware product.

## Source and license

The imported RDX engine and effects originate from [PicoFaceDX](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX), derived from [RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu). The synthesis engine license was confirmed as GPLv3 for this project. See [third-party notices](docs/THIRD_PARTY_NOTICES.md) and the root LICENSE.

## Documentation

- [Porting plan](docs/PORTING_PLAN.md)
- [MiniDexed integration findings](docs/MINIDEXED_INTEGRATION.md)
- [Reface DX SysEx protocol reference](docs/REFACE_DX_SYSEX.md)
- [Third-party notices](docs/THIRD_PARTY_NOTICES.md)
- [Validation plan and status](docs/VALIDATION.md)

## Host build

Run CMake configure, build and CTest from the repository root. The host build is not a Circle firmware build.
