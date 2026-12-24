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
- RefaceDxCircleCharacterDisplay: wraps any Circle character device (HD44780, SSD1306 or ST7789) and writes the two panel rows using MiniDexed's ANSI cursor-positioning convention.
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
3. HD44780 (GPIO or I2C backpack), SSD1306 (I2C) and ST7789 (SPI) display
   drivers are now selectable from minirefacedx.ini. Physical wiring and
   hardware verification are still required.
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
"not configured" sentinel). Set the following values in `minirefacedx.ini`
for a wired panel:

- `PANEL_PREV_PIN`, `PANEL_NEXT_PIN`, `PANEL_BACK_PIN`, `PANEL_SELECT_PIN`,
  `PANEL_HOME_PIN`
- `PANEL_PROGRAM_PREV_PIN`, `PANEL_PROGRAM_NEXT_PIN`
- `PANEL_ENCODER_CLK_PIN`, `PANEL_ENCODER_DT_PIN`, `PANEL_ENCODER_SW_PIN`

Pin numbers are Broadcom GPIO numbers. Configure only pins that are actually
wired, and do not assign the same GPIO to multiple functions. All button
inputs are active-low with internal pull-ups.

## Standalone panel navigation

The standalone panel uses Back to move to the preceding page (Voice Common → System → Effects → Operator → Voice Common). Home returns to Voice Common on the common/system pages; on the Operator page it advances the selected operator (1–4), and on Effects it switches between effect slots (1–2). The header identifies the active operator/effect slot. Select enters/exits one-byte editing. For multi-byte fields, Select advances the byte cursor and Previous/Next adjusts the selected raw 7-bit byte; Back exits editing. For the ten-character voice name, Select advances the character cursor and Previous/Next edits the printable character. A long encoder press saves pending changes.


## Display drivers and configuration

The Circle application reads `minirefacedx.ini` from the SD-card root. The
format follows MiniDexed's properties file convention: one `key=value` pair
per line, with `#` or `;` comments. Values are parsed as decimal or
`0x`-prefixed hexadecimal numbers. Unknown keys are ignored, missing values
retain safe defaults, and invalid dimensions/rotations are clamped before
Circle drivers are constructed. The application does not need to be rebuilt
when the INI file changes.

Select the display with the explicit `Display` key:

| Setting | Circle driver | Connection |
|---|---|---|
| `Display=HD44780` | `CHD44780Device` | 4-bit GPIO or PCF8574 I2C backpack |
| `Display=SSD1306` | `CSSD1306Device` | I2C, 128×32 or 128×64 |
| `Display=ST7789` | `CST7789Display` + `CST7789Device` | SPI colour display |
| `Display=Console` | stdio adapter | serial/console fallback |

### HD44780

Use `LCDI2CAddress=0x27` (or commonly `0x3F`) for a PCF8574 backpack.
Set `LCDI2CAddress=0` to use direct 4-bit GPIO wiring, configured with
`LCDPinEnable`, `LCDPinRegisterSelect`, `LCDPinReadWrite` and
`LCDPinData4` through `LCDPinData7`. Set `LCDColumns` and `LCDRows`
to match the module. The default configuration selects a 16×2 HD44780
backpack at address 0x27.

### SSD1306

Set `Display=SSD1306`, `SSD1306LCDI2CAddress=0x3C` (or 0x3D),
`SSD1306LCDWidth=128`, and `SSD1306LCDHeight=32` or 64.
`SSD1306LCDRotate` and `SSD1306LCDMirror` control orientation. The
Circle character driver uses its 20-column text layout and double-height
characters; the Reface DX panel uses the first two text rows.

### ST7789

Set `Display=ST7789` and configure `SPIBus`, `SPIMode`,
`SPIClockKHz`, `ST7789Data` (D/C GPIO), `ST7789Select` (CE0/CE1),
optional `ST7789Reset` and `ST7789Backlight`, `ST7789Width`,
`ST7789Height`, and `ST7789Rotation` (0, 90, 180 or 270 degrees).
`ST7789SmallFont=1` selects normal 8×16 cells; zero selects the
double-width/double-height text. The visible character grid is reduced to
fit the configured pixel dimensions.

### Panel GPIO and MIDI

The same INI file configures `ButtonPinPrev`, `ButtonPinNext`,
`ButtonPinBack`, `ButtonPinSelect`, `ButtonPinHome`,
`ButtonPinPgmUp`, `ButtonPinPgmDown`, `EncoderEnabled`,
`EncoderPinClock`, `EncoderPinData`, `EncoderPinSwitch`, `LongPressTimeout` and `MIDIBaudRate`.
GPIO values are Broadcom pin numbers. Zero disables an input. The default
button/encoder pins are disabled; enable only the controls physically wired.

On Raspberry Pi 4, the default I2C controller is obtained from Circle's
`CMachineInfo` (normally I2C1 on GPIO2/SDA and GPIO3/SCL). SPI bus and
chip-select pins follow Circle's Raspberry Pi 4 mapping. Ensure all
connections share ground. Raspberry Pi GPIO is not 5 V tolerant: many
5 V-powered LCD backpacks have 5 V I2C pull-ups, so use a suitable
bidirectional level shifter or ensure the pull-ups are safely referenced
to 3.3 V.

If the selected display cannot initialize, the panel automatically falls
back to stdio/serial output and audio/MIDI startup continues. The Circle
display addon is built by `scripts/build-circle-pi4.sh`. The host test suite
includes INI parser tests for all three physical display types. Actual
display, wiring, and hardware operation still need validation on a Pi 4.
