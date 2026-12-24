# MiniDexed integration and hardware configuration

MiniRefaceDX is a standalone Circle application in its own repository. The original MiniDexed source tree is not modified. This document describes the platform boundary, the current standalone implementation and its runtime hardware configuration.

## Platform boundary

The original MiniDexed project provides useful reference implementations for Circle audio, MIDI, SD-card access, display and input hardware. Its DX7/TG engine, DX7 SysEx assumptions and Dexed-specific `CUIMenu` are not reused as the Reface DX engine or panel model.

MiniRefaceDX instead uses:
- `RefaceDxRuntime` for the portable single-instance engine, MIDI/SysEx, voice store and system store.
- `RefaceDxAudioAdapter` for mono/stereo audio buffers.
- Circle application code under `platform/circle` for PWM audio, USB/DIN MIDI, SD-card storage, panel polling and display setup.
- `RefaceDxEditor` and `RefaceDxPanel` for display-independent parameter navigation and editing.

## Standalone Circle application

The application mounts the SD card through Circle/Newlib, loads `minirefacedx.ini` from the card root, initializes the selected display and panel GPIO, then starts the portable runtime and audio/MIDI services.

- Stereo audio is rendered in the main application loop into Circle's PWM sound queue. Synthesis is not run from the DMA interrupt.
- DIN MIDI uses a configurable Circle UART at the configured baud rate (default 31,250 bit/s).
- Up to eight USB MIDI devices are connected concurrently. Each port has its own callback context, fragmented SysEx state and stable reply destination. Replies are routed to the originating transport and cable.
- The panel polls active-low GPIO buttons and a quadrature encoder in the main loop. The GPIO scanner uses 20 ms debounce; a short encoder press selects and a long press saves.
- Voice and system settings are persisted on the SD card. Voice slots are stored in four banks of eight programs.

This is a standalone Circle app, not a patch to MiniDexed's original `CMiniDexed` lifecycle or display/menu application.

## Panel controls and navigation

The panel provides Voice Common, Operator, Effects and System pages. Previous/Next select parameters; Select enters editing; Back returns/exits editing; Home returns to Voice Common or advances the selected operator/effect slot; program up/down changes the selected program; a long encoder press saves.

Single-byte parameters are edited within their declared ranges. The ten-character voice name is edited one character at a time. Multi-byte fields can be edited byte-by-byte using Yamaha-defined byte ranges; the current UI intentionally shows these as raw bytes, not semantic numeric values. Voice edits are saved before program changes; voice and system dirty states are tracked separately.

## INI configuration

The Circle application reads `minirefacedx.ini` from the SD-card root. The repository root contains a complete example. The format is one `key=value` pair per line; blank lines and lines beginning with `#` or `;` are ignored, and inline `#` / `;` comments are accepted. Numeric values accept decimal or `0x`-prefixed hexadecimal notation. Unknown keys are ignored. Missing or invalid values retain/clamp to safe defaults. Editing the file does not require rebuilding firmware.

The explicit `Display` key takes precedence. Without it, legacy MiniDexed-compatible selection uses `ST7789Enabled`, `SSD1306LCDI2CAddress` and `LCDEnabled`.

| `Display` | Circle device | Connection |
|---|---|---|
| `HD44780` | `CHD44780Device` | PCF8574 I²C backpack or direct 4-bit GPIO |
| `SSD1306` | `CSSD1306Device` | I²C, 128×32 or 128×64 |
| `ST7789` | `CST7789Display` + `CST7789Device` | SPI colour LCD |
| `Console` | stdio/ANSI adapter | serial console |

### HD44780

The default configuration is a 16×2 HD44780 with a PCF8574 I²C backpack at address `0x27`:

```ini
Display=HD44780
LCDEnabled=1
LCDI2CAddress=0x27
LCDColumns=16
LCDRows=2
```

Use `0x3F` if that is the backpack's address. Set `LCDI2CAddress=0` for direct 4-bit GPIO wiring, then configure `LCDPinEnable`, `LCDPinRegisterSelect`, `LCDPinReadWrite` and `LCDPinData4` through `LCDPinData7`.

### SSD1306

Set `Display=SSD1306`, `SSD1306LCDI2CAddress=0x3C` (or `0x3D`), `SSD1306LCDWidth=128` and `SSD1306LCDHeight=32` or `64`. `SSD1306LCDRotate` and `SSD1306LCDMirror` control orientation. If the address is omitted/zero, the driver defaults to `0x3C`.

### ST7789

Set `Display=ST7789`. Configure `SPIBus`, `SPIMode`, `SPIClockKHz`, `ST7789Data` (D/C GPIO), `ST7789Select` (0=CE0, 1=CE1), optional `ST7789Reset` and `ST7789Backlight`, `ST7789Width`, `ST7789Height` and `ST7789Rotation` (0, 90, 180 or 270). `ST7789SmallFont=1` selects 8×16 cells; zero selects double-width/double-height text.

### GPIO buttons and encoder

All GPIO numbers are Broadcom (BCM) numbers. GPIO 0 is the disabled/unconfigured sentinel for panel buttons and encoder pins. Configure only connected controls and do not assign one GPIO to multiple functions.

| Function | INI key |
|---|---|
| Previous / Next / Back / Select / Home | `ButtonPinPrev`, `ButtonPinNext`, `ButtonPinBack`, `ButtonPinSelect`, `ButtonPinHome` |
| Program previous / next | `ButtonPinPgmUp`, `ButtonPinPgmDown` |
| Encoder enable | `EncoderEnabled` |
| Encoder A / B / switch | `EncoderPinClock`, `EncoderPinData`, `EncoderPinSwitch` |
| Long-press save threshold | `LongPressTimeout` (milliseconds; default 800) |

Buttons are active-low with internal pull-ups. The encoder's short press maps to Select; a long press maps to Save.

### DIN MIDI

`MIDIBaudRate=31250` is the default DIN MIDI baud rate. The UART device and associated GPIO pin mapping are selected at build time using `DIN_UART_DEVICE`; see [Circle build instructions](CIRCLE_SUBMODULES_AND_BUILD.md). USB MIDI does not use this baud setting.

## Raspberry Pi electrical precautions

The default Pi 4 I²C controller is normally I²C1 on GPIO2/SDA and GPIO3/SCL. Confirm the selected Circle mapping and wiring for the actual board. SPI bus/chip-select pins follow Circle's Pi 4 mapping.

All connected devices must share ground. Raspberry Pi GPIO is not 5 V tolerant. Many 5 V-powered LCD backpacks pull I²C SDA/SCL up to 5 V; use a suitable bidirectional level shifter or ensure pull-ups are safely referenced to 3.3 V before connecting the backpack.

## Display failure behavior

If the selected physical display cannot initialize, the application falls back to stdio/serial panel output; audio and MIDI startup continue. The host test suite covers INI parsing and selection/fallback configuration, but it does not verify physical display wiring, controller variants or panel operation on a Pi 4.

## Remaining hardware validation

The Circle Pi 4 firmware cross-build and host tests pass in CI. The following still require physical hardware:
1. Boot the image on a Raspberry Pi 4 and verify SD-card mount, audio and MIDI.
2. Verify the user's HD44780 I²C backpack, then test SSD1306 and ST7789 on their respective hardware.
3. Test buttons/encoder and simultaneous USB/DIN traffic, including USB hot-plug and independent SysEx replies.
4. Measure render deadlines, queue depth and audio underruns at maximum intended polyphony with both effects slots active.
5. Exchange voice/system dumps with a physical Reface DX and compare captured audio.

See [the device test procedure](DEVICE_TEST_PROCEDURE.md) for the test sequence.
