# FM1-RDX DSP solutions port

This branch ports the applicable DSP and performance solutions identified in the
MiniRefaceDX/FM1-RDX comparison. It deliberately does not import FM1's GUI,
looper, panel implementation, USB audio stack, or ESP-specific event queues.

Reference: [copych/FM1-RDX](https://github.com/copych/FM1-RDX), release 1.0.2
(commit 3950099ab3ca59a4691cbae0daaad3cefa819aa1). Preserve the existing
PicoFaceDX/RDX provenance and GPLv3 notices in this repository.

## Ported in this branch

- **Operator pitch modulation:** added an interpolated semitone-to-frequency
  ratio lookup and applied PEG/LFO/pitch modulation to oscillator frequency.
  The operator phase now wraps correctly for negative offsets and increments
  spanning more than one cycle.
- **Frequency/detune coefficients:** ratio-mode, fixed-frequency and detune
  coefficients are derived when a patch is applied, after SysEx parameter
  edits and after frequency-control CC changes. Operators consume these cached
  values at note-on rather than repeating `powf` calculations.
- **Envelope lifecycle:** note-off always enters RELEASE, including mono and
  portamento modes. Disabled operators continue advancing their envelopes so
  muted operators cannot remain active indefinitely.
- **LFO timing:** delay is a true wait before modulation begins; fade-in starts
  after the delay and uses separate start/end gains to preserve block-boundary
  continuity.
- **Keyboard scaling:** ported FM1's breakpoint-relative linear/exponential attenuation and boost curves using the extended level-gain lookup, with bounded interpolation.
- **Voice allocation:** developing audible carrier attacks receive a temporary
  stealing penalty. Modulator-only operators and carriers with zero output
  level do not receive that protection.
- **Amplitude modulation:** store the clamped LFO AMD result, preventing
  negative or over-range carrier amplitudes when LFO and modulation-wheel
  contributions exceed the valid range.
- **Block renderer:** a fixed 32-sample operator-lane renderer processes
  per-sample ratios, amplitude modulation, phase, feedback and envelopes.
  Routing covers all twelve algorithms and retains the sample renderer as a
  reference path.
- **Effects stability sweep:** host tests exercise all eight effect types in
  both slots at low/mid/high parameter boundaries and reject non-finite or
  runaway output. This is not a sound-calibration result.
- **Audio comparison tool:** `tools/compare_audio.py` compares external
  hardware/emulator WAV captures using per-channel RMS, peak, DC, RMSE, SNR,
  correlation and clipping metrics; no proprietary preset bank is bundled.
- **Mono/portamento lifecycle:** the first note after voice initialization
  cannot glide from an uninitialized pitch, and zero-time portamento resolves
  immediately without division by zero.
- **Regression coverage:** added tests for semitone ratios/phase wrapping, LFO
  block continuity, mono envelope release, muted-operator retirement, and
  attack-aware voice stealing.

## Already present before this branch

- A dedicated DC-removal stage, post-effect level compensation and a
  stereo-linked output limiter were integrated before this branch.
- The portable runtime's existing bounded audio callback and active-voice
  synchronization remain in place; the new 32-sample block renderer is inside
  the FM engine and does not change MIDI or SysEx callback behavior.

## Remaining port work

1. Validate the ported keyboard-scaling curves numerically against FM1's
   current implementation and reference behavior; add boundary tests across
   all notes, depths and curve modes.
2. Compare each of the two MiniRefaceDX effects slots against FM1's latest
   effect implementations and calibration. Verify wet/dry level, DC offset,
   clipping and tail behavior for every effect and combinations; do not blindly
   replace effects whose implementation or parameter semantics differ.
3. Record a licensed/authorized factory-preset reference capture set and use
   the WAV comparison utility for deterministic patch, note/event and effect
   comparisons. Capture dry and wet PCM, add spectral/error metrics and
   document tolerances; do not bundle proprietary preset banks or recordings.
4. Audit and port the remaining envelope curves/stage timing, PEG, LFO sample
   and hold behavior, mono note priority and portamento transitions against
   FM1's regression cases and Yamaha behavior.
5. Measure actual Raspberry Pi 4 worst-case render time, complete audio
   callback time, memory and deadline margin at 44.1 kHz with both effects
   slots, all algorithms and overlapping notes. The separate Circle platform
   branch now logs per-block render deadlines and queue low-water marks; actual
   hardware measurements are still required. Host timings are not a substitute.
6. Only after those measurements, decide whether to introduce adaptive
   polyphony. Keep a conservative fixed limit until the Pi 4 budget model has
   repeatable worst-case evidence; never copy FM1's ESP-specific limits or
   timing thresholds.

## Validation status

GitHub Actions run [51543959418](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51543959418) passed all 32 CTest tests and the Python WAV-comparison utility tests. The block renderer is bit-identical to the sample path across 12 algorithms, all three play modes, chunk lengths 0–32, note-off/retrigger and live operator edits; scratch-tail sentinels are checked. Full-synth multi-voice mixing also matches the sample `process()` path bit-for-bit across all algorithms and variable render lengths. No Raspberry Pi 4 timing measurement, physical Reface DX audio comparison or Soundmondo interoperability test is claimed by this port. The existing Yamaha SysEx, voice/system persistence and
MiniDexed adapter code remain outside the DSP changes.
