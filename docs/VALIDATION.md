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
- Test parameter change/request, identity reply, voice dump request and seven-block bulk voice exchange.
- Test block ordering, optional header/footer markers, duplicate blocks, malformed checksums and device-number mismatch.
- Test MIDI note, velocity-zero note-off, CC, pitch bend, channel modes and program changes.
- Compare transmitted voice dumps and parameter replies with a physical Reface DX.

## Interoperability

- Physical Yamaha Reface DX is the primary reference for sound and protocol behavior.
- Dexed and Soundmondo should only be claimed compatible for workflows they actually support.

## Current evidence

GitHub Actions run 51453593180 passed all 10 registered host tests, including SysEx dispatch, MIDI events, voice loading, effects rendering and the RDX engine facade. A CRC-protected voice-file codec and SD program-store implementation plus two additional tests have since been committed; the newest CI run is pending.

No Circle firmware build, Pi 4 timing measurement, physical Reface DX test, Soundmondo test or audio-reference comparison has been completed. Do not describe this as a finished hardware product until those gates pass.
