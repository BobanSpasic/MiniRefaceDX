# MiniDexed integration findings

MiniRefaceDX remains a separate repository; these notes define the adapter boundary and do not modify the original MiniDexed tree.

## Existing MiniDexed responsibilities

The original MiniDexed application uses Circle bare-metal services and provides audio, MIDI device enumeration/routing, configuration, SD-card access, display, buttons and its Dexed-specific menus. Its MIDI layer currently routes MIDI to DX7/TG instances and has DX7-oriented SysEx handling. Those structures cannot be reused as if Reface DX voice blocks or parameter addresses were DX7-compatible.

The audio output path is CMiniDexed::ProcessSound. In the stereo/multi-core build it mixes TG output, adds MiniDexed's shared reverb, interleaves left/right samples, converts float to Q23 and writes the sound device. MiniRefaceDX should replace the tone-generator mix/reverb segment with RefaceDxAudioAdapter output while retaining the sound-device conversion and DMA write path. The mono build can use the mono adapter.

The existing MiniDexed SD-card loader uses standard C file operations (opendir, fopen, fread) for SysEx banks. MiniRefaceDX uses the same standard-library style for its per-program voice files and system settings file. The configured root directory must exist before runtime initialization.

## Adapter boundary now available

- RefaceDxRuntime: portable single-instance composition of engine, MIDI/SysEx, voice store, system store and audio adapter.
- RefaceDxAudioAdapter and RefaceDxCircleBridge: planar engine output to interleaved stereo/mono float buffers and callback routing.
- RefaceDxMidiAdapter: MIDI channel-message and incremental SysEx dispatch, including MIDI Control Mode, omni channel and Active Sensing.
- RefaceDxSysExHandler: Yamaha identity, system-common and voice-dump commands.
- RefaceDxFileProgramStore and RefaceDxSystemFileStore: SD/newlib-compatible persistence.
- RefaceDxEditor: display-independent menu/parameter model.
- RefaceDxPanel: portable front-panel controller with page navigation, bounded parameter editing, program selection (including empty slots), automatic preservation of unsaved voice edits when changing programs and explicit voice/system save operations. It accepts a tiny two-line display interface and normalized button/encoder events; it does not depend on MiniDexed's DX7 CUIMenu.
- RefaceDxCircleDisplayAdapter: wraps a Circle-compatible character device and writes the two panel rows using MiniDexed's ANSI cursor-positioning convention. Board-specific LCD initialization and GPIO/encoder event wiring remain platform responsibilities.
- RefaceDxCirclePanelInput: maps the original MiniDexed button actions (previous/next/back/select/home/program up/down) and rotary-encoder turn/press/long-press gestures onto RefaceDxPanel events. It is deliberately a callback bridge, not a GPIO driver; the standalone app still needs its configured physical pin/display setup before these callbacks are registered.

See [the Circle hook guide](MINIDEXED_CIRCLE_HOOKS.md) for the concrete CMiniDexed, CMIDIDevice and ProcessSound integration points.

## Circle bootstrap now present

The repository now tracks the upstream-compatible `circle-stdlib` dependency
as a pinned submodule. Its nested Circle and Circle-Newlib gitlinks are
initialized by `scripts/init-circle-submodules.sh`; optional mbedTLS is not
needed for the initial firmware.

A standalone `platform/circle` application and Pi 4 build script are present.
It mounts the SD card through `CStdlibAppStdio`, initializes the portable
runtime, renders audio in the main application loop into Circle's PWM sound
queue, receives class-compliant USB MIDI packets and DIN UART MIDI at 31.25
kbit/s, and drains queued Yamaha SysEx replies through the transport that
originated the request. It deliberately keeps synthesis out of the DMA
interrupt. Runtime diagnostics report render deadline and queue low-water
statistics every five seconds. This is a separate Circle application, not yet
a patch to CMiniDexed's original display/menu application.

## Circle work still outstanding

1. Decide whether to keep the standalone Circle bootstrap or move the runtime
   into the original CMiniDexed lifecycle. The original MiniDexed
   `CUserInterface` hardware/display and `CUIButtons`/encoder drivers are
   reusable, but its `CUIMenu` is coupled to `CMiniDexed` and Dexed-specific
   parameter APIs. Reuse the display/input layer and bind it to
   `RefaceDxEditor`; do not reuse the DX7 menu model.
2. Multiple USB MIDI interfaces are now supported (up to eight simultaneously).
   Each interface has its own callback context, SysEx framing state and stable
   reply destination; USB virtual cables remain independently routed. DIN UART
   remains an additional independent transport. Physical multi-interface hot-plug
   testing is still required.
3. Initialize the configured Circle display and map physical MiniDexed GPIO
   buttons/encoder events to RefaceDxPanel. The portable controller and
   character-device output adapter now exist and are host-tested; the physical
   display/input drivers are not yet wired into the standalone app.
4. Add graceful shutdown/recovery and richer storage diagnostics.
5. Boot on Pi 4 and measure worst-case render time, queue depth and underruns
   with eight voices and both effects slots. The runtime now logs deadline and
   low-queue diagnostics, but no hardware measurements exist yet.
6. Verify physical Reface DX SysEx and audio interoperability, then compare
   hardware/reference WAV captures with `tools/compare_audio.py`.

The Pi 4 Circle cross-build now succeeds and uploads the ELF/kernel-image
artifact. No Pi 4 hardware boot, timing measurement or physical Reface DX
interoperability test has yet been recorded.


### Standalone Circle panel wiring

The Circle kernel now owns a `RefaceDxPanel` backed by the runtime and polls
`RefaceDxCircleGPIOInput` from the main application loop. The GPIO scanner
uses active-low pull-up inputs, 20 ms button debounce, quadrature encoder
decoding, a short encoder press for Select, and an 800 ms hold for Save. It
does not run panel/editor work in an interrupt handler.

The default pin assignments are all disabled (GPIO 0 is reserved as the
"not configured" sentinel). Set the following Make variables when building
`platform/circle` for a wired panel:

- `PANEL_PREV_PIN`, `PANEL_NEXT_PIN`, `PANEL_BACK_PIN`, `PANEL_SELECT_PIN`,
  `PANEL_HOME_PIN`
- `PANEL_PROGRAM_PREV_PIN`, `PANEL_PROGRAM_NEXT_PIN`
- `PANEL_ENCODER_CLK_PIN`, `PANEL_ENCODER_DT_PIN`, `PANEL_ENCODER_SW_PIN`

For example, pass `PANEL_PREV_PIN=...` etc. to `make`; pin numbers are
Broadcom GPIO numbers. Configure only pins that are actually wired, and do
not assign the same GPIO to multiple functions. All button inputs are
active-low with internal pull-ups.

The standalone app currently renders the two-line panel to its stdio console
using ANSI cursor positioning. This makes the controller usable and
diagnosable before a physical LCD is configured. The existing
`RefaceDxCircleDisplayAdapter` can target a Circle character device, but
board-specific HD44780/SSD1306/ST7789 initialization is still a separate
hardware setup task; no physical LCD support is claimed yet.


## Standalone panel navigation

The standalone panel uses Back to move to the preceding page (Voice Common → System → Effects → Operator → Voice Common). Home returns to Voice Common on the common/system pages; on the Operator page it advances the selected operator (1–4), and on Effects it switches between effect slots (1–2). The header identifies the active operator/effect slot. Select enters/exits one-byte editing. For multi-byte fields, Select advances the byte cursor and Previous/Next adjusts the selected raw 7-bit byte; Back exits editing. For the ten-character voice name, Select advances the character cursor and Previous/Next edits the printable character. A long encoder press saves pending changes.


## HD44780 character LCD with I2C backpack

The standalone Pi 4 application now uses Circle's `CHD44780Device` driver and `CI2CMaster` for an HD44780-compatible character LCD connected through a PCF8574-style I2C backpack. The default is a 16x2 display at I2C address `0x27`. The driver uses the common backpack mapping RS=P0, RW=P1, Enable=P2, backlight=P3 and LCD data D4-D7=P4-P7. The console display remains an automatic fallback if I2C or LCD initialization fails.

The following Make variables configure the display:

- `LCD_I2C_ADDRESS=0x27` (common alternatives include `0x3F`; use the address actually configured on the backpack).
- `LCD_COLUMNS=16` and `LCD_ROWS=2` (set these to the physical LCD dimensions).
- `LCD_I2C_CONFIG=0` (Circle GPIO mapping configuration).
- `LCD_I2C_FAST_MODE=FALSE` (standard 100 kHz mode; enable fast mode only if the backpack and wiring support it).

On Raspberry Pi 4, Circle obtains the I2C controller device number from `CMachineInfo`; the default mapping is the board's I2C1 pins GPIO2 (SDA) and GPIO3 (SCL). Connect backpack SDA/SCL to those pins and share ground. Power the backpack from a suitable supply and ensure its pull-ups do not pull Pi GPIO lines above 3.3 V. Many LCD backpacks are powered at 5 V and have 5 V pull-ups; use a bidirectional I2C level shifter or verify the backpack's pull-up arrangement before connecting directly to the Pi.

Build the optional Circle display addon before linking the application; `scripts/build-circle-pi4.sh` now does this automatically. If the configured address, pin mapping or backpack wiring is incorrect, firmware startup logs a warning and the panel falls back to stdio/serial output rather than stopping audio/MIDI initialization.

This driver uses Circle's standard PCF8574 bit mapping. Some non-standard backpacks wire the expander pins differently; those require a matching mapping adjustment in Circle's HD44780 driver.
