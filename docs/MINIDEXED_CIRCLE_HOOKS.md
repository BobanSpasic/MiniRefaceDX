# Circle application architecture and integration hooks

This document describes the current standalone MiniRefaceDX Circle application and the reusable adapter boundaries. It is not a recipe for patching the original MiniDexed `CMiniDexed` application: the standalone app is built in `platform/circle`, and the original MiniDexed repository remains untouched.

## Runtime composition

The portable layer is deliberately independent of Circle:

- `RefaceDxRuntime` composes the engine, MIDI/SysEx protocol, voice program store and system settings store.
- `RefaceDxAudioAdapter` renders mono/stereo floating-point audio into platform-provided buffers.
- `RefaceDxEditor` exposes voice common/name, operator, effects and system parameters without depending on a display.
- `RefaceDxPanel` maps normalized button/encoder events to navigation, editing, program selection and save operations.
- Circle adapters connect the runtime to PWM audio, USB/DIN MIDI, SD-card files, display devices and GPIO input.

The engine currently wraps a global `RDX_State`, so one runtime/engine instance is supported.

## Audio path

The Circle application renders audio from its regular application loop into the PWM sound queue. The DMA/audio interrupt consumes queued PCM; synthesis and panel editing are not run in that interrupt. Keep this separation when adapting the runtime to another Circle application.

The renderer includes a bounded 32-sample operator-block path with host regression tests for bit-identical output against the sample path. The standalone application currently uses the Circle PWM stereo output path. Physical Pi 4 deadline/underrun measurements remain outstanding.

## MIDI and SysEx path

DIN UART MIDI and USB MIDI are handled as independent transports. The USB host scans for Circle USB MIDI device names and attaches up to eight active interfaces. Each attached interface has a stable callback context, bounded SysEx reassembly buffer/state and a reply destination with a generation counter so disconnect/reconnect does not redirect queued messages to a different device.

MIDI callbacks only parse/enqueue bounded data. Runtime MIDI/SysEx processing and file operations occur in the main application loop. Queued replies are sent through the transport and virtual cable that originated the request. DIN MIDI uses the configured UART device and `MIDIBaudRate` (default 31,250 bit/s).

## Panel and display path

The portable panel consumes normalized events: Previous, Next, Back, Select, Home, ProgramPrevious, ProgramNext and Save. The Circle GPIO adapter polls active-low buttons and a quadrature encoder in the main loop. Buttons use 20 ms debounce; encoder short press selects and configurable long press saves (default 800 ms).

A generic Circle character-display adapter wraps a Circle character device. The standalone kernel initializes one of:
- `CHD44780Device` for HD44780 LCD (I²C backpack or direct GPIO).
- `CSSD1306Device` for SSD1306 I²C OLED.
- `CST7789Device` backed by `CST7789Display` for ST7789 SPI LCD.
- stdio/ANSI console fallback if physical display initialization fails.

Display geometry, bus pins/settings and panel GPIO pins are read from `minirefacedx.ini`; see [the hardware configuration guide](MINIDEXED_INTEGRATION.md#ini-configuration). The panel currently writes two text rows. Physical device/controller testing is not implied by successful compilation.

## Persistence

The standalone application mounts the SD card through Circle/Newlib and initializes the runtime's voice and system file stores. Voice slots are organized as four banks of eight programs. The host tests cover serialization, CRC validation and transactional file behavior; power-loss and SD-card recovery behavior still require device testing.

## Building

Use [the Circle dependencies and Pi 4 build guide](CIRCLE_SUBMODULES_AND_BUILD.md). Do not follow older instructions that say to insert the bridge into `CMiniDexed::ProcessSound` or replace its DX7 TG mixer: that was an integration sketch for an earlier approach, not the current standalone target.

## Remaining integration/validation work

- Boot the generated image on a Pi 4 and verify SD, audio, displays and controls.
- Measure worst-case render time and underruns with eight voices and both effects slots active.
- Stress-test multiple USB MIDI devices, hot-plug and simultaneous DIN/USB SysEx.
- Verify voice/system SysEx round-trips with a physical Reface DX.
- Compare matched Reface DX and MiniRefaceDX WAV captures using `tools/compare_audio.py`.

The original MiniDexed hardware drivers are reference material; this project does not claim its DX7-specific menu or engine integration is complete or required.
