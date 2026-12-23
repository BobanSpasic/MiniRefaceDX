# Imported RDX synthesis core

The four-operator engine and effects processors are imported from PicoFaceDX in PicoVintageSynthCollection, revision 37ba4b86e8f3c98a9b56d06ddf47914210ce1625. Original SPDX and copyright notices are retained. See root LICENSE and docs/THIRD_PARTY_NOTICES.md.

## Included

- Four-operator DSP, all twelve algorithm paths, operator envelopes, pitch envelope, LFO and voice allocator.
- Shared Reface DX patch/state structures and synthesis constants.
- Two-slot effect host and all eight effect processors.
- Portability shims for upstream RAM_HOT attributes.
- rdx_voice_adapter.h: raw Yamaha voice blocks ↔ packed RDX_Patch, with layout assertions and 7-bit checks.
- rdx_engine_adapter.h: voice load, live parameter updates, channel-aware note/control/pitch-bend operations and bounded stereo rendering.

## Integration constraints

The upstream engine still references the singleton RDX_State; only one synthesizer instance is supported. A small atomic state lock serializes patch/MIDI control changes against each 64-frame audio/effects block. MIDI callbacks must enqueue through RefaceDxCircleBridge; they must not call the engine directly from an ISR. Program file reads happen outside the engine lock, while patch application is protected.

The facade updates the imported engine's voice caches and runs both effect slots after each fixed-size render block. Large effects scratch buffers are held in static storage, not on the audio task stack. The current default build is 44.1 kHz with 64-frame engine blocks; compile-time overrides exist, but alternate rates need dedicated timing and DSP validation.

The engine adapter rejects render lengths that are not multiples of DMA_BUFFER_LEN. The MiniDexed audio adapter splits larger callbacks into those fixed blocks. No render-time allocation is used by the imported effect host.

## Remaining work

- Replace global singleton state with explicit per-engine state if multiple engines are needed.
- Audit upstream algorithms and parameter curves against Yamaha reference behavior.
- Measure worst-case Pi 4 CPU time and audio deadline margin with both effect slots active.
- Integrate with the MiniDexed/Circle audio callback and verify real MIDI hardware.
- Verify audio and SysEx compatibility against a physical Reface DX.
