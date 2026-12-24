# MiniRefaceDX

A separate Reface DX-inspired four-operator FM synthesizer project targeting the original MiniDexed hardware platform (Raspberry Pi 4 / Circle).

The goal is a close, playable Yamaha Reface DX reproduction with native Reface DX MIDI and SysEx voice exchange. This repository does not modify the original MiniDexed repository or the TX81Z project.

## Implemented portable runtime

- Imported GPLv3 RDX four-operator synthesis core and all twelve algorithm paths.
- Two-slot effects host: Thru, Distortion, Touch Wah, Chorus, Flanger, Phaser, Delay and Reverb; FM1-RDX DC filtering, provisional post-effect level compensation and a stereo-linked lookahead output limiter are integrated.
- Reface DX voice and system-common data models, parameter address mapping and Yamaha range validation.
- Yamaha SysEx identity, system-common dump, voice bulk dump, parameter change/request and dump request/reply handling.
- Explicit outgoing voice/system dump, parameter change and request APIs; concatenated Yamaha .syx import/export for multiple voices and system data.
- Channel-aware MIDI note, CC, pitch bend, channel modes, program change, MIDI Control Mode CC mapping, omni receive and Active Sensing recovery.
- Four banks × eight programs saved as versioned CRC-protected .rdxv files; system settings persist in a separate .rdxs file.
- Portable RefaceDxRuntime, mono/stereo audio adapter, bounded Circle MIDI callback bridge, deferred SysEx transmit queue, front-panel editor model and a tested RefaceDxPanel controller for navigation, editing, program selection and saving.
- Engine state lock serializes control/patch changes against audio rendering; MIDI callbacks enqueue rather than mutating the synth.

## Circle platform dependencies

The Circle standard library is tracked as a pinned recursive submodule. It supplies Circle itself and the Circle-specific Newlib port; see [Circle dependencies and Pi 4 build](docs/CIRCLE_SUBMODULES_AND_BUILD.md). The initial firmware build does not require the optional TLS submodule, nor MiniDexed's DX7-only Synth_Dexed/CMSIS dependencies.

Initialize the platform dependencies with `scripts/init-circle-submodules.sh`. Build the current Pi 4 Circle application with `scripts/build-circle-pi4.sh` after installing the `aarch64-none-elf-` toolchain.

## Current integration boundary

The portable runtime and host tests are in place. RefaceDxEngine still wraps the imported engine's global RDX_State and is therefore single-instance. A first standalone Circle application now connects the runtime to PWM audio, USB MIDI, 31.25 kbit/s DIN UART MIDI input/output, deferred SysEx replies over the originating transport and SD-card persistence. The DIN stream parser handles running status, interleaved real-time bytes and fragmented large SysEx. It is not yet the finished MiniDexed-style synthesizer: the original MiniDexed screen/button wiring, Pi 4 hardware boot/timing validation and real-device testing remain outstanding.

## Validation status

GitHub Actions run [51545816534](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51545816534) built and passed all 26 registered host tests, including RefaceDxPanel navigation, editing, save/program-selection and Circle character-display adapter coverage. Circle Pi 4 workflow run [51543666454](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51543666454) cross-built the DIN-UART-enabled firmware with runtime audio deadline/queue diagnostics. This includes protocol, system and voice persistence, MIDI routing, explicit SysEx transmission, editor model, all twelve algorithm render paths, effects, fragmented MIDI input, callback queue overflow and SysEx transmit queue tests. Host tests do not establish sound equivalence, real-device SysEx interoperability or Raspberry Pi 4 real-time performance.

## Target platform and compatibility goals

- Raspberry Pi 4 running Circle with MiniDexed audio, MIDI, display, buttons and configuration infrastructure.
- Four-operator FM synthesis, all twelve algorithms, Reface DX envelopes/LFO/operator behavior and two effects slots.
- Native Reface DX system/voice SysEx, parameter changes, requests, voice dumps and program changes.
- Patch and system save/load, plus real Reface DX interoperability.

Compatibility is a validation target, not a claim that this is already a finished hardware product.

## Source and license

The imported RDX engine and effects originate from [PicoFaceDX](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX), derived from [RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu). The synthesis engine license was confirmed as GPLv3 for this project. See [third-party notices](docs/THIRD_PARTY_NOTICES.md) and the root LICENSE.

## Documentation

- [Porting plan](docs/PORTING_PLAN.md)
- [MiniDexed integration findings](docs/MINIDEXED_INTEGRATION.md)
- [Circle integration hooks](docs/MINIDEXED_CIRCLE_HOOKS.md)
- [Reface DX SysEx protocol reference](docs/REFACE_DX_SYSEX.md)
- [FM1-RDX effects port status](docs/FM1_EFFECTS_PORT.md)
- [Circle dependencies and Pi 4 build](docs/CIRCLE_SUBMODULES_AND_BUILD.md)
- [Third-party notices](docs/THIRD_PARTY_NOTICES.md)
- [Validation plan and status](docs/VALIDATION.md)
- [Pi 4 and Reface DX device test procedure](docs/DEVICE_TEST_PROCEDURE.md)

Host build:

```sh
cmake -S . -B build
cmake --build build -- -j4
cd build && ctest --output-on-failure
```

The host build is not a Circle firmware build.
