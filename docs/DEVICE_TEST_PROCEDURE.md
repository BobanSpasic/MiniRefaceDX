# Raspberry Pi 4 and Reface DX device test procedure

This procedure is the final release gate after the Circle application hooks have been applied. Host CI cannot replace these tests.

## 1. Prepare the MiniDexed image

- Build the MiniDexed/Circle application with the Reface DX bridge enabled.
- Match SAMPLE_RATE to the configured sound device.
- Confirm DMA_BUFFER_LEN and the MiniDexed audio queue block size are compatible with the engine's 64-frame render blocks.
- Create /reface/voice on the mounted SD card.
- Confirm the application reports initialized voice and system storage.

## 2. Connect MIDI

Verify both transport paths separately:

- DIN: Reface DX MIDI OUT → Raspberry Pi DIN MIDI IN; Raspberry Pi DIN MIDI OUT → Reface DX MIDI IN. The default Circle UART device is 0 (GPIO14 RX / GPIO15 TX); confirm the configured UART and electrical MIDI interface before connecting.
- USB: connect one class-compliant USB MIDI interface or device and verify the USB host path. Then connect at least two interfaces simultaneously (the firmware supports up to eight) and verify notes and SysEx on each. Send overlapping fragmented voice dumps from different interfaces; confirm each dump is assembled independently and every reply returns to the originating interface and virtual cable. Unplug one interface during/after a dump and confirm no queued reply is sent to a different device.

DIN MIDI uses 31.25 kbit/s, 8-N-1. Avoid a MIDI-thru loop while testing. Select a known channel on both devices, then repeat the tests with MiniRefaceDX omni receive enabled. Verify channel running status, one-data-byte Program Change/Channel Pressure messages, real-time clock/active sensing between data bytes, and a complete fragmented voice SysEx transfer over each transport. Confirm replies return through the same transport that received the request. Repeat with DIN and USB traffic active simultaneously, including real-time clock bytes inside SysEx.

## 3. Verify identity and system SysEx

- Send the universal identity request to MiniRefaceDX and verify the Reface DX identity reply.
- Request System Common from the Reface DX and verify the 32-byte block and checksum.
- Change receive channel and MIDI Control Mode in MiniRefaceDX, save settings, power-cycle, and confirm persistence.
- Request individual system parameters and compare returned values with the instrument.

## 4. Verify voice SysEx round-trip

- Select a known voice on the Reface DX and request its bulk voice dump.
- Capture the seven-message dump to a .syx file.
- Import the file into a chosen MiniRefaceDX program slot.
- Compare the ten-character voice name, common parameters and all four operator blocks in the editor.
- Export the selected program as .syx and transmit it back to the Reface DX.
- Read the voice back from the Reface DX and compare the block data/checksums.
- Repeat with a concatenated multi-voice file and with header/footer blocks omitted if the source file format permits.

Do not mark Soundmondo compatibility complete until an actual Soundmondo export/import has been exercised with the instrument.

## 5. Verify synthesis and controls

- Test all twelve algorithms with a repeatable note sequence.
- Test each operator's envelope, frequency mode, coarse/fine, detune, feedback and output level.
- Test pitch envelope, LFO, pitch bend, velocity, sustain and portamento.
- Test each effect type in both effect slots, then combinations and effect order.
- Test program changes across all four banks and all eight slots.
- Test MIDI Control Mode off/on and each mapped extended CC.
- Test omni mode with multiple MIDI channels.
- Stop Active Sensing and verify all notes are released after the 300 ms timeout.

## 6. Verify audio deadlines

Run the maximum intended polyphony with both effect slots active and sustained notes.

Record:

- Sample rate and DMA_BUFFER_LEN.
- Maximum and average render time per 64-frame block.
- Audio underrun/dropout counters.
- CPU load and memory use.
- Whether UI edits, program changes and SysEx transfers cause audible glitches.

At 44.1 kHz, a 64-frame block is approximately 1.45 ms; at 48 kHz it is approximately 1.33 ms. The worst-case render time must remain comfortably below the selected block deadline.

## 7. Verify storage recovery

- Save all 32 programs and system settings.
- Power-cycle and reload every slot.
- Interrupt a save only in a controlled test setup; verify that the backup recovery path restores the last valid file.
- Confirm that corrupt CRCs are reported/rejected rather than loaded as patches.

## Release evidence

Attach the Circle build log, Pi 4 timing results, MIDI capture files, voice round-trip comparison and a short audio recording to the release issue. Until those artifacts exist, the project is host-tested but not hardware-validated.
