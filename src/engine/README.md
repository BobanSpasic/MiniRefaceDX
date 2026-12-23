# Portable synthesis engine

This directory will contain the Reface DX synthesis implementation after source
provenance is cleared or an independent implementation is selected.

Boundary requirements:
- No Circle, MiniDexed, Raspberry Pi register or peripheral dependencies.
- No dynamic allocation in the real-time render path.
- Explicit sample-rate, block-size, polyphony and memory limits.
- Patch state changes are applied at safe audio-block boundaries.
- Host-buildable tests exercise the same engine code used on hardware.

The engine is not present yet; this file records the intended boundary.
