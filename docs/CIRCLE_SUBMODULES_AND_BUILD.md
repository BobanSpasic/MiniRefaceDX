# Circle dependencies and Raspberry Pi 4 build

## Submodule layout

MiniRefaceDX tracks one top-level platform dependency:

- `circle-stdlib` — pinned to the upstream MiniDexed-compatible revision `3d081d2888f48f1d416917363b13baaacf35062e`.

That revision's own `.gitmodules` declares Circle, Circle-Newlib, Circle's WLAN hostap source and optional mbedTLS. The initialization helper initializes the dependencies required by the current build; optional mbedTLS is not needed for this firmware.

The MiniDexed `Synth_Dexed` and `CMSIS_5` modules are deliberately omitted. MiniRefaceDX has its own four-operator engine and no current CMSIS source dependency.

## Initialize

```sh
git clone https://github.com/BobanSpasic/MiniRefaceDX.git
cd MiniRefaceDX
scripts/init-circle-submodules.sh
```

The nested submodule commit IDs are pinned by the selected circle-stdlib commit. Do not replace them with floating branch heads in a reproducible firmware build.

## Toolchain and build

Install the Arm GNU bare-metal AArch64 toolchain for Raspberry Pi 4 and make these commands available on `PATH`:

- `aarch64-none-elf-gcc`
- `aarch64-none-elf-g++`
- `aarch64-none-elf-ar`

CI uses Arm GNU Toolchain **13.2.rel1**. The bundled Circle-Newlib snapshot is older; GCC 14.3 may promote missing long-double math declarations in its libm sources to errors. Use 13.2.rel1 for a reproducible local build.

Then run:

```sh
scripts/build-circle-pi4.sh
```

The script configures circle-stdlib for Pi 4, builds Circle/Newlib libraries and builds the application in `platform/circle`. The application explicitly selects C++17 because the Reface DX engine uses inline variables and constexpr `std::array`; Circle's upstream rules otherwise default to C++14.

The DIN UART can be selected at build time, for example:

```sh
DIN_UART_DEVICE=3 scripts/build-circle-pi4.sh
```

The default UART device is 0 (normally GPIO14 RX / GPIO15 TX on Pi 4); device 3 is commonly mapped to GPIO4 RX / GPIO5 TX. Verify the actual Circle mapping and ensure the selected pins are not also being used by a serial console.

## Current firmware architecture

The standalone Circle application:

- Mounts the SD card through `CStdlibAppStdio`, loads `minirefacedx.ini` from its root and initializes the selected panel display.
- Renders stereo audio in the main application loop into Circle's PWM sound queue. The engine is not called from the DMA interrupt.
- Receives DIN UART MIDI and up to eight simultaneous USB MIDI devices.
- Keeps independent bounded SysEx assembly state and stable reply routing for each USB interface; DIN is a separate transport.
- Persists voice and system data on the SD card.
- Polls configured active-low GPIO buttons and a rotary encoder in the main loop.
- Supports HD44780 (PCF8574 I²C backpack or direct GPIO), SSD1306 I²C OLED, ST7789 SPI colour display and console fallback.

The default INI configuration selects a 16×2 HD44780 with a PCF8574 backpack at address `0x27`. Display and panel GPIO settings are runtime configuration; see [MiniDexed integration and hardware configuration](MINIDEXED_INTEGRATION.md).

## Diagnostics and validation boundary

The application periodically reports render deadline and audio queue diagnostics for hardware testing. These counters are instrumentation, not measured Pi 4 performance results.

The latest merged display/configuration revision passed [host CI](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51672371140) and the [Circle Pi 4 cross-build](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51672371221), including firmware artifact generation. A successful cross-build does not prove the image boots or that audio deadlines are met on physical hardware.

Still outstanding: Pi 4 boot and timing measurements, physical verification of each display type, multi-device USB/DIN stress tests and real Reface DX SysEx/audio interoperability.
