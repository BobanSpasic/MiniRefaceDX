#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

TOOLCHAIN_PREFIX="${TOOLCHAIN_PREFIX:-aarch64-none-elf-}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"

for tool in "${TOOLCHAIN_PREFIX}gcc" "${TOOLCHAIN_PREFIX}g++" "${TOOLCHAIN_PREFIX}ar"; do
    command -v "$tool" >/dev/null 2>&1 || {
        echo "Missing toolchain command: $tool" >&2
        echo "Install the Arm GNU bare-metal AArch64 toolchain and add it to PATH." >&2
        exit 2
    }
done

if [[ ! -f circle-stdlib/libs/circle/Rules.mk || ! -f circle-stdlib/libs/circle-newlib/configure ]]; then
    echo "Circle submodules are not initialized. Run scripts/init-circle-submodules.sh first." >&2
    exit 2
fi

# Match the core Pi 4 settings used by MiniDexed. Networking/TLS is not enabled.
./circle-stdlib/configure -r 4 -p "$TOOLCHAIN_PREFIX" \
    -o USE_PWM_AUDIO_ON_ZERO \
    -o SAVE_VFP_REGS_ON_IRQ \
    -o REALTIME \
    -o SCREEN_DMA_BURST_LENGTH=1 \
    -o ARM_ALLOW_MULTI_CORE

make -C circle-stdlib -j"$JOBS"
# Circle's optional character-display addon is not part of makeall --nosample.
# Build it explicitly for the HD44780 I2C backpack driver.
make -C circle-stdlib/libs/circle/addon/display -j"$JOBS"
make -C platform/circle -j"$JOBS"

echo "Circle Pi 4 firmware built:"
find platform/circle -maxdepth 1 -type f \( -name '*.img' -o -name '*.elf' \) -print
