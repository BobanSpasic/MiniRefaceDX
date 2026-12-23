# FM1-RDX effects work port

This note records the first effects-focused port from FM1-RDX into MiniRefaceDX.

## Ported into the current MiniRefaceDX audio path

- The 2 Hz, 44.1 kHz leaky-mean DC blocker is applied before the two-slot chain, after each active slot, and at the end of the chain. Its state is fixed-size and audio-thread-owned; non-finite input samples are rejected.
- FM1-RDX's generated effect-level calibration table and interpolation model are integrated into the two-slot host. Makeup gain is smoothed after each effect; no gain is placed before an effect, so its drive/input behavior is preserved.
- Touch Wah uses bounded input/output power tracking and the bounded binary32 inverse-square-root approximation. Makeup is held through silence and tails.
- The common 0.90 output scale reserves digital headroom.
- A fixed-memory, stereo-linked 128-frame lookahead output stage applies a -1 dBFS sample-peak ceiling, immediate lookahead attack and approximately 200 ms gain release. It starts with two silent DMA blocks while the lookahead buffer primes.
- A host regression test covers DC convergence, split-block continuity and non-finite input handling.

## Not yet a completed port / validation gate

The lookahead stage is now adapted to MiniRefaceDX's 64-frame DMA contract. It adds 128 frames (about 2.9 ms at 44.1 kHz) of latency. It has host tests for linked stereo limiting and priming; panic/maintenance reset hooks and real-time behavior still require review on the actual Circle integration.

The FM1-RDX calibration coefficients were measured on its own engine/effect build. They are carried over as a starting point, not asserted to be calibrated for MiniRefaceDX. Re-measure dry/wet AC RMS on MiniRefaceDX itself before treating the coefficients as final. In particular, test both slots in series, distortion drive, high-resonance Touch Wah, tails, low notes and all supported effect parameter extremes.

No Raspberry Pi 4 timing, physical output capture, real Reface DX comparison or hardware validation is implied by the host test.

## Reference

- FM1-RDX DC implementation: `src/rdx_dc.h`
- FM1-RDX effects processing and calibration: `src/rdx_effects.cpp`, `src/fx/level_calibration.h`
- FM1-RDX technical notes: `docs/dc-audit/implementation.md`, `docs/level-calibration/README.md`, `docs/level-calibration/dc-corrected/README.md`
