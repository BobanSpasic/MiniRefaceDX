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
- Exercise RefaceDxPanel navigation, bounded value edits, program changes and voice/system save on host; then verify the same actions using the physical Circle display/buttons/encoder.
- Confirm all parameter ranges, multi-byte fields and edit/save workflows on the device.

## Interoperability

- Physical Yamaha Reface DX is the primary reference for sound and protocol behavior.
- Dexed and Soundmondo should only be claimed compatible for workflows they actually support.

See [DEVICE_TEST_PROCEDURE.md](DEVICE_TEST_PROCEDURE.md) for the required Raspberry Pi 4 and physical Reface DX test sequence.

## Current evidence

GitHub Actions run [51545816534](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51545816534) passed all 26 registered host tests, including all twelve algorithm render paths, effects rendering, voice/system file persistence, MIDI routing, system/voice SysEx transmit/receive, editor model, the new RefaceDxPanel navigation/edit/save/program-selection test, callback bridge, transmit queue and DIN MIDI stream parsing. The RefaceDxPanel test exercises page navigation, value bounds, program selection (including empty slots), save operations and automatic saving of unsaved voice edits before switching programs. The same test checks the Circle character-device adapter's ANSI row positioning and padding. The controller is not yet connected to physical Circle display hardware.

All host targets also passed with -fno-exceptions and -fno-rtti enabled. A standalone Circle application connects the runtime to PWM audio, USB MIDI, DIN UART MIDI at 31.25 kbit/s and queued SysEx output over the originating transport. A Pi 4 Circle cross-build succeeded and produced an ELF and kernel image after selecting C++17 and pinning Arm GNU Toolchain 13.2.rel1. GitHub Actions run [51543666454](https://github.com/BobanSpasic/MiniRefaceDX/actions/runs/51543666454) successfully cross-built the DIN-UART-enabled revision with render-deadline and queue low-water diagnostics and uploaded its ELF and kernel image. The Circle app now records five-second windows of render deadline misses and audio-queue low-water marks for later hardware measurement. The current diagnostics revision is undergoing another cross-build. No Pi 4 hardware boot or actual timing measurement, physical Reface DX test, Soundmondo test or audio-reference comparison has been completed. Do not describe this as a finished hardware product until those gates pass.
