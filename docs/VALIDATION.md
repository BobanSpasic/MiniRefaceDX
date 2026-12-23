# Validation plan and current status

A test passing on the host is not proof of Reface DX sound or hardware compatibility. The following gates remain mandatory before release.

## Engine

- Compare all twelve algorithm routings with Yamaha's diagrams.
- Verify operator frequency, coarse/fine, detune, feedback, key scaling, velocity response and envelope behavior.
- Verify amplitude and pitch envelopes, LFO waveform/rate/delay/depth and modulation routing.
- Verify note priority, repeated notes, sustain, voice stealing and release tails.
- Measure both effects slots individually and in combinations.
- Measure worst-case Pi 4 CPU time, memory and audio underruns at target sample rate and polyphony.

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
- Confirm all parameter ranges, multi-byte fields and edit/save workflows on the device.

## Interoperability

- Physical Yamaha Reface DX is the primary reference for sound and protocol behavior.
- Dexed and Soundmondo should only be claimed compatible for workflows they actually support.

See [DEVICE_TEST_PROCEDURE.md](DEVICE_TEST_PROCEDURE.md) for the required Raspberry Pi 4 and physical Reface DX test sequence.

## Current evidence

GitHub Actions run [51458358714](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51458358714) passed all 22 registered host tests, including all twelve algorithm render paths, effects rendering, voice/system file persistence, MIDI routing, system/voice SysEx transmit/receive, editor model, callback bridge and transmit queue.

All host targets also passed with -fno-exceptions and -fno-rtti enabled. A Circle application now connects the runtime to PWM audio, USB MIDI and queued SysEx output; the Pi 4 build script is present, but no successful Circle cross-build or Pi 4 boot has yet been recorded. No Pi 4 timing measurement, physical Reface DX test, Soundmondo test or audio-reference comparison has been completed. Do not describe this as a finished hardware product until those gates pass.
