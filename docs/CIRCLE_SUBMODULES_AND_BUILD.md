# Circle dependencies and Raspberry Pi 4 build

## Submodule layout

MiniRefaceDX tracks one top-level platform dependency:

- `circle-stdlib` — pinned to the upstream MiniDexed-compatible revision
  `3d081d2888f48f1d416917363b13baaacf35062e`.

That revision's own `.gitmodules` declares:

- `circle-stdlib/libs/circle` — Circle bare-metal Raspberry Pi framework.
- `circle-stdlib/libs/circle-newlib` — Circle-compatible Newlib port.
- `circle-stdlib/libs/circle/addon/wlan/hostap` — pinned WPA supplicant source required by Circle's default WLAN addon build.
- `circle-stdlib/libs/mbedtls` — optional TLS implementation.

The initial MiniRefaceDX firmware does not enable TLS, so the helper initializes
Circle, circle-newlib and the Circle WLAN hostap source but leaves mbedTLS uninitialized. A normal
`git submodule update --init --recursive` may also initialize the optional
mbedTLS dependency.

The MiniDexed `Synth_Dexed` and `CMSIS_5` modules are deliberately omitted:
MiniRefaceDX has its own four-operator synthesis engine and no current CMSIS
source dependency.

## Initialize

```sh
git clone https://github.com/BobanSpasic/MiniRefaceDX.git
cd MiniRefaceDX
git submodule update --init circle-stdlib
git -C circle-stdlib submodule update --init libs/circle libs/circle-newlib
git -C circle-stdlib/libs/circle submodule update --init addon/wlan/hostap
```

Or run:

```sh
scripts/init-circle-submodules.sh
```

The nested submodule commit IDs are pinned by the selected circle-stdlib
commit. Do not replace them with floating branch heads in a reproducible
firmware build.

## Toolchain and build

Install the Arm GNU bare-metal AArch64 toolchain for Raspberry Pi 4 and make
these commands available on `PATH`:

- `aarch64-none-elf-gcc`
- `aarch64-none-elf-g++`
- `aarch64-none-elf-ar`

The CI build pins Arm GNU Toolchain **13.2.rel1**. The bundled Circle-Newlib
snapshot is older; GCC 14.3 promotes missing long-double math declarations
in its libm sources to errors. Use the same 13.2.rel1 toolchain for a
reproducible local build.

Then run:

```sh
scripts/build-circle-pi4.sh
```

The script configures circle-stdlib for Pi 4, builds Circle/Newlib libraries,
and builds the current Circle application in `platform/circle`.
The application Makefile explicitly selects **C++17** because the Reface DX
engine uses inline variables and constexpr `std::array`; Circle's upstream
Rules.mk otherwise defaults application compilation to C++14.

The Circle application mounts the SD card through `CStdlibAppStdio`, initializes
the portable runtime, uses Circle's PWM sound queue for stereo PCM output,
accepts class-compliant USB MIDI packets, reassembles fragmented SysEx through
the bounded bridge and sends queued Yamaha replies back through the same USB
MIDI device. Audio rendering is performed in the application loop and the
Circle DMA driver consumes the PCM queue; the engine is not called from the
DMA interrupt. The app currently supports one USB MIDI device and PWM output.
DIN MIDI is available on the selected Circle UART at 31.25 kbit/s. The default
UART device is 0 (GPIO14 RX / GPIO15 TX on Pi 4). Select another Pi 4 UART
at build time with, for example, `DIN_UART_DEVICE=3 scripts/build-circle-pi4.sh`
(GPIO4 RX / GPIO5 TX). If the selected pins are also used by a serial console,
disable or move that console before connecting DIN MIDI. The app currently
supports one USB MIDI device plus the DIN UART.

Every five seconds the application logs the maximum engine/effects render time
for a 64-frame audio block, the calculated block deadline, over-budget block
count, low-queue events and minimum queued frames. These are runtime diagnostics
for Pi 4 testing, not measured results. The Circle cross-build has succeeded;
original MiniDexed display/button integration, actual Pi 4 boot/timing
measurements and physical Reface DX tests remain outstanding.

## Why these are the selected modules

The original MiniDexed build uses circle-stdlib for Circle and Newlib. Its
`.gitmodules` also includes Synth_Dexed and CMSIS_5 for its DX7 engine. Those
are not dependencies of this project. TLS support is optional in circle-stdlib
and is not enabled by the current MiniRefaceDX build.
