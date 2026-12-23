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
- Verify bank/program mapping and save/load on the MiniDexed SD card.

## SysEx and MIDI

- Verify manufacturer/model/device framing and message lengths against Yamaha documentation and hardware captures.
- Test system-common bulk dump, parameter change/request and dump request.
- Test identity reply, voice dump request and seven-block bulk voice exchange.
- Test block ordering, optional header/footer markers, duplicate blocks, malformed checksums and device-number mismatch.
- Test MIDI note, velocity-zero note-off, CC, pitch bend, channel modes, MIDI Control Mode gating, algorithm/operator CC mappings and omni channel.
- Compare transmitted voice dumps and parameter replies with a physical Reface DX.

## Interoperability

- Physical Yamaha Reface DX is the primary reference for sound and protocol behavior.
- Dexed and Soundmondo should only be claimed compatible for workflows they actually support.

## Current evidence

GitHub Actions run 51454610707 passed all 13 registered host tests, including all twelve algorithm render paths, MIDI Control Mode mapping, system-common SysEx, voice persistence, effects rendering and the RDX engine facade. A MiniDexed-facing audio buffer adapter and an additional test have since been added; the newest CI run is pending.

No Circle firmware build, Pi 4 timing measurement, physical Reface DX test, Soundmondo test or audio-reference comparison has been completed. Do not describe this as a finished hardware product until those gates pass.
