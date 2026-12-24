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
- Portable RefaceDxRuntime, mono/stereo audio adapter, bounded Circle MIDI callback bridge, deferred SysEx transmit queue and front-panel editor/menu model.
- Engine state lock serializes control/patch changes against audio rendering; MIDI callbacks enqueue rather than mutating the synth.
- FM1-RDX DSP work includes derived operator frequency/detune coefficients, amplitude-modulation clamping, attack-aware voice allocation and a bounded 32-sample operator-block renderer with bit-exact sample-path tests.
- `tools/compare_audio.py` compares physical Reface DX and emulator PCM WAV captures without automatic normalization or alignment.

## Current integration boundary

The portable runtime and host tests are in place. RefaceDxEngine still wraps the imported engine's global RDX_State and is therefore single-instance. The standalone Circle application is now integrated on `main`: PWM audio, up to eight USB MIDI interfaces, DIN UART MIDI, SD-card persistence, deferred SysEx replies, panel navigation and configurable GPIO buttons/encoder are included. Each MIDI transport assembles its own bounded SysEx messages before dispatch to the shared protocol runtime, preventing interleaved input fragments from different devices. The panel supports voice-common, operator, effects and system pages, bounded single-byte editing, and character-by-character editing of the ten-character voice name. Multi-byte system parameters can be edited byte-by-byte using the Yamaha-defined range for each data byte; values are shown as raw bytes rather than a semantic numeric conversion. The standalone app currently uses a two-line stdio/ANSI console display; the generic character-device adapter is available, but selecting and initializing the correct physical display remains a board-configuration task. Pi 4 hardware boot/timing validation and real Reface DX testing are also release gates.

## Validation status

GitHub Actions host CI validates the 32 registered CTest tests plus the Python WAV-comparison utility tests; the latest multi-USB branch run is [51550604299](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51550604299). The Circle Pi 4 cross-build for this change is [51550604252](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51550604252) and must complete successfully before merge. Coverage includes all twelve algorithm paths, sample-identical voice and full-synth block rendering, effects parameter boundaries, MIDI/SysEx routing, persistence, editor model, voice stealing and modulation regression. Host tests do not establish Yamaha sound equivalence, real-device SysEx interoperability or Raspberry Pi 4 real-time performance.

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
- [Circle dependencies and Pi 4 build](docs/CIRCLE_SUBMODULES_AND_BUILD.md)
- [MiniDexed integration findings](docs/MINIDEXED_INTEGRATION.md)
- [Circle integration hooks](docs/MINIDEXED_CIRCLE_HOOKS.md)
- [Reface DX SysEx protocol reference](docs/REFACE_DX_SYSEX.md)
- [FM1-RDX effects port status](docs/FM1_EFFECTS_PORT.md)
- [FM1-RDX DSP port status](docs/FM1_RDX_DSP_PORT.md)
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


### Display and hardware configuration

The Circle Pi 4 application reads `minirefacedx.ini` from the SD-card root using MiniDexed's simple `key=value` format. Copy the repository's example file to the SD card and select one display:

- `Display=HD44780` — GPIO 4-bit wiring or a PCF8574 I²C backpack (default address `0x27`).
- `Display=SSD1306` — 128×32 or 128×64 I²C OLED (usually address `0x3C`).
- `Display=ST7789` — SPI colour display, configurable size, rotation and text size.
- `Display=Console` — serial/stdio fallback.

Edit `minirefacedx.ini` on the SD card; no rebuild is needed for display, SPI, GPIO button, encoder or DIN MIDI baud-rate changes. The file contains documented MiniDexed-compatible keys such as `LCDI2CAddress`, `SSD1306LCDHeight`, `SPIBus`, `ST7789Rotation`, `ButtonPinSelect` and `EncoderPinClock`, `EncoderPinData`, `EncoderPinSwitch` and `LongPressTimeout`.

See [the hardware integration guide](docs/MINIDEXED_INTEGRATION.md#display-drivers-and-configuration) for wiring, supported settings and electrical precautions.
