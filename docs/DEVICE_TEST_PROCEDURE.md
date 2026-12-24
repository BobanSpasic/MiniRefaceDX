# Raspberry Pi 4 and Reface DX device test procedure

This procedure is the final hardware release gate. Host CI and a successful cross-build cannot replace these tests.

## 1. Build and prepare the SD card

- Clone MiniRefaceDX, initialize the pinned Circle dependencies with `scripts/init-circle-submodules.sh`, and build with `scripts/build-circle-pi4.sh` using the documented Arm GNU 13.2.rel1 toolchain.
- Copy the generated Circle firmware/kernel image and the repository's `minirefacedx.ini` to the SD card as required by the Circle boot setup. The INI file belongs at the SD-card root.
- The default INI selects an HD44780 16×2 display with a PCF8574 I²C backpack at address `0x27`. Verify backpack address and 3.3 V-safe I²C pull-ups before connecting.
- Configure only the panel GPIO pins that are physically wired. GPIO numbers in the INI are Broadcom (BCM) numbers; panel buttons/encoder use zero as disabled.
- Confirm the application mounts the SD card, initializes voice/system storage and reports the selected display. If the display fails to initialize, verify console fallback while audio/MIDI startup continues.

## 2. Connect MIDI

Verify DIN and USB paths separately:

- DIN: Reface DX MIDI OUT → Raspberry Pi DIN MIDI IN; Raspberry Pi DIN MIDI OUT → Reface DX MIDI IN. The default Circle UART device is 0 (normally GPIO14 RX / GPIO15 TX); confirm the selected UART and electrical MIDI interface before connecting.
- USB: connect one class-compliant USB MIDI interface/device, then connect multiple interfaces simultaneously. The firmware supports up to eight active USB MIDI interfaces. Send overlapping fragmented voice dumps from different interfaces; confirm independent assembly and that every reply returns to the originating interface and virtual cable. Unplug one interface during/after a dump and confirm no queued reply is sent to a different device.

DIN MIDI defaults to 31.25 kbit/s, 8-N-1. Avoid a MIDI-thru loop. Select a known channel on both devices, then repeat with MiniRefaceDX omni receive enabled. Verify running status, one-data-byte Program Change/Channel Pressure messages, real-time bytes interleaved with data/SysEx and complete fragmented voice SysEx transfers. Repeat with DIN and USB traffic active simultaneously.

## 3. Verify identity and system SysEx

- Send the universal identity request to MiniRefaceDX and verify the Reface DX identity reply.
- Request System Common from the Reface DX and verify the 32-byte block and checksum.
- Change receive channel and MIDI Control Mode in MiniRefaceDX, save settings, power-cycle and confirm persistence.
- Request individual system parameters and compare returned values with the instrument.

## 4. Verify voice SysEx round-trip

- Select a known voice on the Reface DX and request its bulk voice dump.
- Capture the seven-message dump to a `.syx` file.
- Import the file into a chosen MiniRefaceDX program slot.
- Compare the ten-character voice name, common parameters and all four operator blocks in the editor.
- Export the selected program as `.syx` and transmit it back to the Reface DX.
- Read the voice back from the Reface DX and compare block data/checksums.
- Repeat with a concatenated multi-voice file and with header/footer blocks omitted if the source format permits.

Do not mark Soundmondo compatibility complete until an actual Soundmondo export/import has been exercised with the instrument.

## 5. Verify synthesis, displays and controls

- Test all twelve algorithms with a repeatable note sequence.
- Test operator envelopes, frequency mode, coarse/fine, detune, feedback and output level.
- Test pitch envelope, LFO, pitch bend, velocity, sustain and portamento.
- Test each effect type in both effect slots, then combinations and effect order.
- Test program changes across all four banks and all eight slots.
- Test MIDI Control Mode off/on, mapped extended CCs and omni receive.
- Stop Active Sensing and verify all notes are released after the configured timeout.
- Verify the HD44780 I²C backpack first, including correct address and safe I²C voltage. Also test direct GPIO HD44780, SSD1306 and ST7789 when those displays are available.
- Verify button debounce, encoder direction, short press Select, long press Save, page navigation and program selection.

## 6. Verify audio deadlines

Run maximum intended polyphony with both effect slots active and sustained notes. Record:

- Sample rate and audio block size.
- Maximum and average render time per block and calculated block deadline.
- Audio underrun/dropout counters and minimum queue depth.
- CPU load and memory use.
- Whether UI edits, program changes and SysEx transfers cause audible glitches.

At 44.1 kHz, a 64-frame block is approximately 1.45 ms; at 48 kHz it is approximately 1.33 ms. The worst-case render time must remain comfortably below the actual queue deadline. Preserve the runtime diagnostic logs with the measurements.

## 7. Verify storage recovery

- Save all 32 programs and system settings.
- Power-cycle and reload every slot.
- Interrupt a save only in a controlled test setup; verify that backup recovery restores the last valid file.
- Confirm corrupt CRCs are reported/rejected rather than loaded as patches.

## Release evidence

Attach the Circle build log, Pi 4 boot log, timing/underrun results, display/control test notes, MIDI captures, voice round-trip comparison and matched audio recording to the release issue. Until those artifacts exist, the project is CI-tested and cross-buildable but not hardware-validated.
