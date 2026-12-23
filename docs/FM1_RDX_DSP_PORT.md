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
- **Frequency/detune coefficients:** the operator now consumes the frequency
  and detune coefficients already derived when a patch is applied/edited,
  removing repeated `powf` calculations from note-on setup.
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
- **Mono/portamento lifecycle:** the first note after voice initialization
  cannot glide from an uninitialized pitch, and zero-time portamento resolves
  immediately without division by zero.
- **Regression coverage:** added tests for semitone ratios/phase wrapping, LFO
  block continuity, mono envelope release, muted-operator retirement, and
  attack-aware voice stealing.

## Already present before this branch

- A dedicated DC-removal stage, post-effect level compensation and a
  stereo-linked output limiter had already been integrated in MiniRefaceDX.
- Patch-derived frequency and detune coefficient arrays already existed in
  the MiniRefaceDX runtime; this branch connects the operator to those caches.
- The renderer already uses bounded chunks and an active-voice list. It will
  be compared against FM1's block-renderer behavior before changing chunk size
  or render order.

## Remaining port work

1. Validate the ported keyboard-scaling curves numerically against FM1's
   current implementation and reference behavior; add boundary tests across
   all notes, depths and curve modes.
2. Compare each of the two MiniRefaceDX effects slots against FM1's latest
   effect implementations and calibration. Verify wet/dry level, DC offset,
   clipping and tail behavior for every effect and combinations; do not blindly
   replace effects whose implementation or parameter semantics differ.
3. Add a reproducible factory-preset audio render suite: deterministic patch,
   note/event and effect inputs; dry and wet PCM/reference captures; RMS, peak,
   DC and spectral/error metrics; documented tolerances. This is required before
   sound-matching claims.
4. Audit and port the remaining envelope curves/stage timing, PEG, LFO sample
   and hold behavior, mono note priority and portamento transitions against
   FM1's regression cases and Yamaha behavior.
5. Compare FM1's block-oriented operator renderer with the existing bounded
   MiniRefaceDX renderer. Preserve per-sample update order and compare output
   sample-for-sample before adopting any block optimization.
6. Measure actual Raspberry Pi 4 worst-case render time, complete audio
   callback time, memory and deadline margin at 44.1 kHz with both effects
   slots, all algorithms and overlapping notes. Host timings are not a
   substitute.
7. Only after those measurements, decide whether to introduce adaptive
   polyphony. Keep a conservative fixed limit until the Pi 4 budget model has
   repeatable worst-case evidence; never copy FM1's ESP-specific limits or
   timing thresholds.

## Validation status

The new tests are registered in CMake/CTest. A passing GitHub Actions run for
this branch has not yet been recorded. No Raspberry Pi 4 timing benchmark,
physical Reface DX comparison, or Soundmondo interoperability test is claimed
by this port. The existing Yamaha SysEx, voice/system persistence and
MiniDexed adapter code remain outside the DSP changes.
