#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

# The root dependency is circle-stdlib. Its pinned nested gitlinks provide
# Circle itself and the Circle-specific Newlib port. mbedTLS is optional and
# is intentionally not initialized for the initial offline synth firmware.
git submodule update --init circle-stdlib
git -C circle-stdlib submodule update --init libs/circle libs/circle-newlib
# circle-stdlib's default Circle build also builds the WLAN addon; its
# makeall script requires this pinned hostap/WPA supplicant source tree.
git -C circle-stdlib/libs/circle submodule update --init addon/wlan/hostap

printf '\nCircle dependency revisions:\n'
git submodule status
git -C circle-stdlib submodule status
