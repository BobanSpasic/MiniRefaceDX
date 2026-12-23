# MiniRefaceDX

A separate Reface DX-inspired four-operator FM synthesizer project targeting the original MiniDexed hardware platform (Raspberry Pi 4 / Circle).

The goal is a close, playable Yamaha Reface DX reproduction with native Reface DX MIDI and SysEx voice exchange. This repository does not modify the original MiniDexed repository or the TX81Z project.

## Implemented in the portable project

- Imported GPLv3 RDX four-operator synthesis core, including envelopes, pitch envelope, LFO, voice allocation and all twelve algorithm code paths.
- Imported two-slot effects host and eight effect processors: Thru, Distortion, Touch Wah, Chorus, Flanger, Phaser, Delay and Reverb.
- Reface DX voice and system-common data models, parameter address mapping and Yamaha range validation.
- Yamaha SysEx identity reply, parameter changes/requests, system-common dump receive/transmit, voice bulk dump receive/transmit and checksum validation.
- Channel-aware MIDI note, CC, pitch-bend, channel-mode and program-change dispatch; Yamaha MIDI Control Mode CC mappings and all-channel receive mode.
- Versioned CRC-protected .rdxv voice files and an SD/newlib-compatible 4-bank × 8-program file store.
- MiniDexed-facing mono/stereo float-buffer adapter.
- Host tests for protocol, voice/system data, persistence, MIDI routing and all twelve algorithm render paths.

## Current integration boundary

The engine and protocol layers are host-buildable and separate from Circle. RefaceDxEngine currently wraps the imported engine's global RDX_State, so it is a single-instance engine. The platform directory provides audio-buffer and file-store adapters, but not yet the final Circle audio callback, USB/DIN MIDI registration, MiniDexed menu replacement or complete firmware target.

## Validation status

GitHub Actions passed all 13 registered host tests on commit 2566869, including all twelve algorithm selections, effects rendering, SysEx, MIDI Control Mode and voice persistence. A MiniDexed-facing audio-buffer adapter and its test have since been added; the newest CI run is pending. Host tests do not establish sound equivalence, real-device SysEx interoperability or Raspberry Pi 4 real-time performance.

## Target platform and compatibility goals

- Raspberry Pi 4 running Circle with MiniDexed audio, MIDI, display, buttons and configuration infrastructure.
- Four-operator FM synthesis, all twelve algorithms, Reface DX envelopes/LFO/operator behavior and two effects slots.
- Native Reface DX system/voice SysEx, parameter changes, requests, voice dumps and program changes.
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
