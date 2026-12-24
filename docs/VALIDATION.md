# Validation plan and current status

A host test passing is not proof of Reface DX sound equivalence or hardware compatibility. CI now covers the portable code and a Circle Pi 4 cross-build; physical-device validation remains a release gate.

## Engine

- Compare all twelve algorithm routings with Yamaha's diagrams and reference captures.
- Verify operator frequency, coarse/fine, detune, feedback, key scaling, velocity response and envelope behavior.
- Verify amplitude and pitch envelopes, LFO waveform/rate/delay/depth and modulation routing.
- Verify note priority, repeated notes, sustain, voice stealing and release tails.
- Measure both effects slots individually and in combinations.
- Measure worst-case Pi 4 CPU time, memory and audio underruns at target sample rate and polyphony.

## Audio reference comparison

Use `tools/compare_audio.py` to compare a 16-bit PCM WAV captured from a physical Reface DX with a WAV rendered by MiniRefaceDX. Keep sample rate, channel count, note, velocity, MIDI channel, effects and recording gain the same. The tool does not auto-align or normalize audio; supply explicit start offsets for leading silence or trigger latency.

```sh
python3 tools/compare_audio.py ref-dx.wav minirefacedx.wav \
  --reference-start 0.05 --candidate-start 0.05 --duration 3.0 \
  --json comparison.json
```

It reports per-channel DC offset, RMS/peak level, level difference, RMSE, MAE, SNR, correlation and clipping fraction. Optional `--max-rmse` and `--min-correlation` arguments make a capture pair suitable for scripted regression gates. No Yamaha reference recordings or factory preset bank are bundled with the repository.

## Voice model and persistence

- Round-trip common and four operator blocks without changing bytes.
- Verify every mapped parameter range and reserved address.
- Verify versioned .rdxv encoding, CRC-16, invalid/truncated files and interrupted writes.
- Verify versioned system settings, CRC-16, receive-channel and MIDI Control Mode persistence.
- Verify bank/program mapping and save/load on the MiniRefaceDX SD card.
- Verify backup recovery after controlled interrupted writes and power cycles.

## SysEx and MIDI

- Verify manufacturer/model/device framing and message lengths against Yamaha documentation and hardware captures.
- Test system-common bulk dump, parameter change/request and dump request.
- Test identity reply, voice dump request, outgoing voice dump and seven-block bulk voice exchange.
- Test block ordering, optional header/footer markers, duplicate blocks, malformed checksums and device-number mismatch. Test multi-voice .syx file import/export, including system-common data.
- Test MIDI note, velocity-zero note-off, CC, pitch bend, channel modes, MIDI Control Mode gating, algorithm/operator CC mappings, omni channel and Active Sensing timeout.
- Test fragmented SysEx input and bounded input/output queue overflow behavior.
- Test up to eight USB MIDI interfaces concurrently, USB hot-plug, independent fragmented SysEx streams, DIN/USB concurrency and same-transport/cable reply routing.
- Compare transmitted voice dumps and parameter replies with a physical Reface DX.

## User interface and displays

- Verify Voice Common, voice-name, Operator, Effects and System pages on the actual panel.
- Confirm single-byte ranges, voice-name character editing, byte-wise multi-byte fields, save and program-change behavior.
- Verify HD44780 PCF8574 I²C backpack (including address and voltage levels), HD44780 direct GPIO, SSD1306 128×32/64 and ST7789 SPI orientation/font geometry.
- Verify button debounce, encoder direction/press, long-press save and disabled-pin behavior.

## Interoperability

The physical Yamaha Reface DX is the primary reference for sound and protocol behavior. Dexed and Soundmondo should only be claimed compatible for workflows they actually support and only after those workflows have been tested.

## Current CI evidence

On the merged display/configuration revision, GitHub Actions reports:
- [Host tests](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51672371140) — success. The workflow builds the host targets, runs the registered CTest suite and tests the Python WAV-comparison utility.
- [Circle Pi 4 firmware](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51672371221) — success. Circle dependencies initialize, the Pi 4 firmware cross-build completes and firmware/ELF artifacts upload.

These runs validate the exact merged PR head `218192b46fe19e4ad63e197c3b1a3dfe3af709d1`; `main` includes that change in merge commit `302fc68252b0bd0edcb3f29934d36ae986ae2e08`.

CI does **not** establish that the firmware boots on a physical Pi 4, that audio meets real-time deadlines, that every display is wired correctly, or that the hardware interoperates with a Yamaha Reface DX. No physical Pi 4 timing report, display test report, Yamaha SysEx capture or matched audio comparison is currently recorded.

See [DEVICE_TEST_PROCEDURE.md](DEVICE_TEST_PROCEDURE.md) for the hardware test sequence and required release evidence.
