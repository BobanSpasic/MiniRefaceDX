# Circle dependencies and Raspberry Pi 4 build

## Submodule layout

MiniRefaceDX tracks one top-level platform dependency:

- `circle-stdlib` — pinned to the upstream MiniDexed-compatible revision
  `3d081d2888f48f1d416917363b13baaacf35062e`.

That revision's own `.gitmodules` declares:

- `circle-stdlib/libs/circle` — Circle bare-metal Raspberry Pi framework.
- `circle-stdlib/libs/circle-newlib` — Circle-compatible Newlib port.
- `circle-stdlib/libs/mbedtls` — optional TLS implementation.

The initial MiniRefaceDX firmware does not enable TLS, so the helper initializes
Circle and circle-newlib but leaves mbedTLS uninitialized. A normal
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

Then run:

```sh
scripts/build-circle-pi4.sh
```

The script configures circle-stdlib for Pi 4, builds Circle/Newlib libraries,
and builds the current Circle smoke application in `platform/circle`.

The smoke application initializes the portable Reface DX runtime, sends a
test note through the engine, renders one 64-frame stereo block and checks the
samples for finite values. It is a toolchain/runtime integration milestone,
not the finished synthesizer: physical audio DMA, USB/DIN MIDI callbacks,
SysEx transmission, original MiniDexed UI wiring and full Circle application
integration remain to be implemented and tested.

## Why these are the selected modules

The original MiniDexed build uses circle-stdlib for Circle and Newlib. Its
`.gitmodules` also includes Synth_Dexed and CMSIS_5 for its DX7 engine. Those
are not dependencies of this project. TLS support is optional in circle-stdlib
and is not enabled by the current MiniRefaceDX build.
