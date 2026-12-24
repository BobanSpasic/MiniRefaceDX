# MiniRefaceDX

A standalone Reface DX-inspired four-operator FM synthesizer for the Raspberry Pi 4 / Circle platform. The goal is a close, playable Yamaha Reface DX reproduction with native Reface DX MIDI and SysEx voice exchange.

MiniRefaceDX is a separate project. It does not modify the original MiniDexed repository or the TX81Z project.

## Implemented

- Imported GPLv3 RDX four-operator synthesis core with all twelve algorithms.
- Two-slot effects host: Thru, Distortion, Touch Wah, Chorus, Flanger, Phaser, Delay and Reverb. FM1-RDX-derived DSP improvements include DC filtering, provisional effect-level compensation, stereo-linked lookahead limiting, derived operator coefficients, amplitude-modulation clamping, attack-aware voice allocation and a bounded 32-sample operator-block renderer.
- Reface DX voice/system-common data models, parameter mapping and Yamaha range validation.
- Yamaha identity, system-common and voice bulk dumps; parameter change/request and dump request/reply handling.
- MIDI note/CC/pitch bend/channel modes, program changes, MIDI Control Mode mappings, omni receive and Active Sensing recovery.
- Four banks × eight programs stored as CRC-protected .rdxv files; system settings stored separately as .rdxs.
- Concatenated Yamaha .syx voice-bank import/export.
- Standalone Circle Pi 4 application with PWM stereo audio, DIN UART MIDI and up to eight simultaneous USB MIDI interfaces. Each USB device has independent SysEx assembly and reply routing.
- SD-card persistence, bounded MIDI/SysEx queues, panel navigation and configurable GPIO buttons/rotary encoder.
- Front panel pages for Voice Common, Operator, Effects and System; bounded parameter editing, ten-character voice-name editing, byte-wise multi-byte field editing, program navigation and save.
- Runtime-selectable HD44780, SSD1306 and ST7789 display drivers, plus console fallback.
- Runtime hardware configuration from `minirefacedx.ini` on the SD-card root.
- `tools/compare_audio.py` for comparing captured reference and emulator PCM WAV files without automatic normalization or alignment.

The engine currently wraps the imported engine's global `RDX_State` and is single-instance. The panel currently displays multi-byte fields as raw bytes; semantic formatting requires verified Yamaha field encodings.

## Build

### Host tests

Requires CMake and a C++17 compiler:

```sh
cmake -S . -B build
cmake --build build -- -j4
cd build && ctest --output-on-failure
```

The host build is not a Circle firmware build.

### Raspberry Pi 4 Circle firmware

Initialize the pinned Circle dependencies and build with the Arm GNU bare-metal AArch64 toolchain 13.2.rel1:

```sh
git clone https://github.com/BobanSpasic/MiniRefaceDX.git
cd MiniRefaceDX
scripts/init-circle-submodules.sh
scripts/build-circle-pi4.sh
```

See [Circle dependencies and Pi 4 build](docs/CIRCLE_SUBMODULES_AND_BUILD.md) for toolchain and submodule details. The CI workflow also publishes firmware/kernel-image and ELF artifacts.

## Display and hardware configuration

Copy `minirefacedx.ini` to the SD-card root. The default selects the user's common HD44780 16×2 LCD with a PCF8574 I²C backpack at address `0x27`.

- `Display=HD44780` — PCF8574 I²C backpack or direct 4-bit GPIO.
- `Display=SSD1306` — I²C OLED, 128×32 or 128×64.
- `Display=ST7789` — SPI colour display.
- `Display=Console` — stdio/serial fallback.

Change the INI file on the SD card; no firmware rebuild is required for supported display, GPIO panel, encoder or DIN MIDI baud settings. See [MiniDexed integration and hardware configuration](docs/MINIDEXED_INTEGRATION.md).

**HD44780 backpack example:**

```ini
Display=HD44780
LCDEnabled=1
LCDI2CAddress=0x27
LCDColumns=16
LCDRows=2
```

The address may be `0x3F` on some backpacks. Raspberry Pi GPIO is 3.3 V only; ensure an I²C backpack does not pull SDA/SCL up to 5 V.

## Validation status

The latest merged display/configuration revision passed both:
- [Host tests](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51672371140)
- [Raspberry Pi 4 Circle cross-build](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51672371221)

These are software/CI checks, not physical hardware tests. A Pi 4 boot, audio deadline/underrun measurements, physical display checks and real Reface DX MIDI/SysEx/audio interoperability are still required before a hardware-validated release. See [validation status](docs/VALIDATION.md) and the [device test procedure](docs/DEVICE_TEST_PROCEDURE.md).

## Source and license

The imported RDX engine and effects originate from [PicoFaceDX](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX), derived from [RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu). The candidate engine license was confirmed as GPLv3. Preserve upstream attribution and GPLv3 compliance; review bundled assets separately. See [third-party notices](docs/THIRD_PARTY_NOTICES.md) and the root LICENSE.

## Documentation

- [Porting plan](docs/PORTING_PLAN.md)
- [Circle dependencies and Pi 4 build](docs/CIRCLE_SUBMODULES_AND_BUILD.md)
- [MiniDexed integration and hardware configuration](docs/MINIDEXED_INTEGRATION.md)
- [Circle application architecture and integration hooks](docs/MINIDEXED_CIRCLE_HOOKS.md)
- [Reface DX SysEx protocol reference](docs/REFACE_DX_SYSEX.md)
- [FM1-RDX effects port status](docs/FM1_EFFECTS_PORT.md)
- [FM1-RDX DSP port status](docs/FM1_RDX_DSP_PORT.md)
- [Third-party notices](docs/THIRD_PARTY_NOTICES.md)
- [Validation plan and status](docs/VALIDATION.md)
- [Pi 4 and Reface DX device test procedure](docs/DEVICE_TEST_PROCEDURE.md)
