# Validation plan

This document defines tests required before claiming Reface DX compatibility.

## Engine

- Verify all twelve algorithm routings against the documented Reface DX algorithm diagrams.
- Verify each operator's frequency mode, coarse/fine frequency, detune, level and envelope behavior.
- Verify amplitude and pitch envelopes, key scaling, velocity response and LFO modulation.
- Verify note-on, note-off, sustain, repeated notes, voice stealing and release tails.
- Verify effects individually and in two-slot combinations.
- Measure worst-case CPU time, memory use and audio underruns on Raspberry Pi 4.

## Patch model

- Round-trip a known patch through decode/encode without changing any parameter.
- Test minimum, maximum and reserved parameter values.
- Test voice name encoding and all operator/common parameter blocks.
- Reject malformed lengths and out-of-range values safely.

## SysEx

- Verify manufacturer/device/model framing and message lengths against Yamaha documentation and reference captures.
- Verify parameter-change and parameter-request address/data mapping.
- Verify single-voice and bulk voice dump receive/transmit.
- Verify checksum calculation and 7-bit packing rules for every supported dump format.
- Test fragmented input, interleaved real-time MIDI, truncated messages and oversized input.
- Compare transmitted dumps with a Reface DX and verify round-trip loading.

## Interoperability

- Real Reface DX: primary reference for sound, patch exchange and protocol behavior.
- Dexed: test only the voice formats and workflows it actually supports; do not assume full Reface DX compatibility.
- Soundmondo: test connection and voice transfer on supported host/MIDI configurations.

## Status

Authored host test suites cover SysEx stream framing, Reface DX message
builders, bulk-block checksum validation, seven-block voice serialization,
out-of-order voice-block assembly, raw voice-to-engine patch conversion and
an initial RDX engine compile/render smoke test. The engine smoke test is wired into CMake and GitHub Actions, but
has been confirmed by GitHub Actions on commit
`95fa9c26ef991f8c1b0839bd1779a7a2d67d0cd6`: all seven registered host tests
passed, including the raw voice-to-engine render facade test. This is Linux
host validation only; it does not establish Reface DX sound accuracy or Pi 4
real-time performance. No hardware interoperability or
Raspberry Pi 4 real-time measurements have been performed.
