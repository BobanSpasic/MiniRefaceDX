# Imported RDX synthesis core

This directory contains the portable four-operator FM engine headers imported
from PicoFaceDX in PicoVintageSynthCollection, revision
`37ba4b86e8f3c98a9b56d06ddf47914210ce1625`.

The imported engine files retain their upstream SPDX identifiers and source
comments. The source is GPL-3.0-or-later. See the repository root `LICENSE`
and `docs/THIRD_PARTY_NOTICES.md`.

## Scope of this initial import

- Four-operator voice and operator DSP.
- Envelopes, pitch envelope and LFO.
- Voice allocation and the RDX synth facade.
- Shared patch/state structures and synthesis constants.
- A portability shim for the upstream RAM_HOT annotation.
- A raw Yamaha voice-block to packed RDX patch adapter with 7-bit transport validation.
- A single-instance render/MIDI facade that loads a voice and renders stereo audio blocks.
- The two-slot Reface DX effect host and all eight effect processors (Thru, Distortion, Touch Wah, Chorus, Flanger, Phaser, Delay and Reverb).

This is an initial source import, not yet the MiniDexed integration. It still
uses the source engine's global `RDX_State`, configuration constants and
compiler attributes. The PicoFace-specific UI, USB/DIN MIDI dispatch, flash
persistence, presets and effects host are not imported in this step.

## Current integration boundary

`rdx_voice_adapter.h` bridges the existing raw 38-byte common and four 28-byte operator payloads into `RDX_Patch`, and back again. Conversion is transactional: malformed 8-bit data is rejected without partially changing the destination. Compile-time size checks guard the packed structure layout. This is a byte-layout bridge only; it does not yet validate individual Yamaha parameter ranges or reserved-field semantics.

The imported engine still obtains its working patch and controls through the singleton `RDX_State`. The project-owned `RefaceDxEngine` facade therefore documents and enforces a single-instance integration boundary for now. It loads the raw voice model, refreshes all voice caches, accepts basic note and CC events, and renders interleaved-independent left/right output buffers. Multiple independent synth instances are not supported until state ownership is refactored.

## Required follow-up

- Audit and adapt shared state ownership so the engine can be embedded cleanly
  in MiniDexed without hidden global-state collisions.
- Add a project-owned render interface and deterministic patch initialization.
- Validate parameter ranges and voice layout against Yamaha's Reface DX data.
- Measure effects CPU and memory cost on the Pi 4; compare against the audio deadline at full polyphony.
- Run the host smoke test and add deterministic render regression tests.
- Replace singleton state with explicit per-engine state before supporting multiple instances.
- Preserve all upstream attribution and mark local modifications.
