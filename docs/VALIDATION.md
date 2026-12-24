# Validation plan and current status

A test passing on the host is not proof of Reface DX sound or hardware compatibility. The following gates remain mandatory before release.

## Engine

- Compare all twelve algorithm routings with Yamaha's diagrams.
- Verify operator frequency, coarse/fine, detune, feedback, key scaling, velocity response and envelope behavior.
- Verify amplitude and pitch envelopes, LFO waveform/rate/delay/depth and modulation routing.
- Verify note priority, repeated notes, sustain, voice stealing and release tails.
- Measure both effects slots individually and in combinations.
- Measure worst-case Pi 4 CPU time, memory and audio underruns at target sample rate and polyphony.

## Audio reference comparison

Use `tools/compare_audio.py` to compare a 16-bit PCM WAV captured from a
physical Reface DX with a WAV rendered by MiniRefaceDX. Keep the sample rate,
channel count, note, velocity, MIDI channel, effects and recording gain the
same. The tool does not auto-align or normalize audio; supply explicit start
offsets for leading silence or trigger latency.

```sh
python3 tools/compare_audio.py ref-dx.wav minirefacedx.wav \
  --reference-start 0.05 --candidate-start 0.05 --duration 3.0 \
  --json comparison.json
```

It reports per-channel DC offset, RMS/peak level, level difference, RMSE,
MAE, SNR, correlation and clipping fraction. Optional `--max-rmse` and
`--min-correlation` arguments make a capture pair suitable for scripted
regression gates. No Yamaha reference recordings or factory preset bank are
bundled with the repository.

## Voice model and persistence

- Round-trip common and four operator blocks without changing bytes.
- Verify every mapped parameter range and reserved address.
- Verify versioned .rdxv encoding, CRC-16, invalid/truncated files and interrupted writes.
- Verify versioned system settings, CRC-16, receive-channel and MIDI Control Mode persistence.
- Verify bank/program mapping and save/load on the MiniDexed SD card.

## SysEx and MIDI

- Verify manufacturer/model/device framing and message lengths against Yamaha documentation and hardware captures.
- Test system-common bulk dump, parameter change/request and dump request.
- Test identity reply, voice dump request, outgoing voice dump and seven-block bulk voice exchange.
- Test block ordering, optional header/footer markers, duplicate blocks, malformed checksums and device-number mismatch. Test multi-voice .syx file import/export, including system-common data.
- Test MIDI note, velocity-zero note-off, CC, pitch bend, channel modes, MIDI Control Mode gating, algorithm/operator CC mappings, omni channel and Active Sensing timeout.
- Verify fragmented SysEx input and bounded input/output queue overflow behavior.
- Compare transmitted voice dumps and parameter replies with a physical Reface DX.

## User interface

- Verify the editor model's common, voice-name, operator, effects and system pages against actual MiniDexed display/button navigation.
- Confirm all parameter ranges, multi-byte fields and edit/save workflows on the device. Voice-name editing is implemented character-by-character; multi-byte system fields are editable byte-by-byte using Yamaha-defined byte ranges. Semantic numeric formatting still requires verified Yamaha field encoding.

## Interoperability

- Physical Yamaha Reface DX is the primary reference for sound and protocol behavior.
- Dexed and Soundmondo should only be claimed compatible for workflows they actually support.

See [DEVICE_TEST_PROCEDURE.md](DEVICE_TEST_PROCEDURE.md) for the required Raspberry Pi 4 and physical Reface DX test sequence.

## Current evidence

GitHub Actions run [51544388649](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51544388649) passed all 32 registered CTest tests and the Python WAV-comparison utility tests, including all twelve algorithm render paths, effects rendering, voice/system file persistence, MIDI routing, system/voice SysEx transmit/receive, editor model, callback bridge, transmit queue, amplitude-modulation clamping, exact block-renderer equivalence the two-slot effect parameter-boundary sweep and full-synth multi-voice block/sample equivalence.

The 32-sample block renderer matches the sample renderer bit-for-bit across 12 algorithms, all three play modes, chunk lengths 0–32, note-off/retrigger and live operator edits; scratch-tail sentinels are checked. The merged Circle platform integration has a successful Pi 4 cross-build, but no Pi 4 hardware boot/timing measurement, physical Reface DX test, Soundmondo test or audio-reference comparison has been completed. Do not describe this as a finished hardware product until those gates pass.
