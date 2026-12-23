# Circle / MiniDexed application integration guide

This guide targets MiniDexed main revision 3f0fb34f80247c393afa91684407aff135b86f1c. It is an integration recipe, not a claim that the Circle firmware has already been built.

MiniRefaceDX supplies the portable runtime, editor model, bounded MIDI callback bridge and SysEx transmit queue. The remaining work is to bind these pieces to the actual Circle objects and application lifecycle.

## 1. Add long-lived objects to CMiniDexed

Include:

- src/platform/minidexed/reface_dx_circle_bridge.h
- src/platform/minidexed/reface_dx_sysex_tx_queue.h
- src/ui/reface_dx_editor.h

Add application-lifetime members:

- RefaceDxSysExTxQueue for deferred MIDI output.
- RefaceDxQueuedSysExDestination for the current output device.
- RefaceDxCircleBridge, constructed with enqueueRefaceDxSysEx and the voice directory.
- RefaceDxEditor bound to bridge.runtime().

Initialize the bridge only after the SD filesystem is mounted and the voice directory has been created. Keep these objects alive for the whole application; do not construct them on the audio callback stack.

The default voice directory is /reface/voice. It must exist before runtime initialization. The runtime creates default voice 0 and default system settings if their files do not exist and storage is writable.

## 2. Keep MIDI callbacks bounded

CMIDIDevice::MIDIMessageHandler receives complete channel messages and complete SysEx messages after CMIDIKeyboard has assembled USB packets. Add an early RefaceDX-mode dispatch after MiniDexed's MIDI-thru forwarding and before normal TG routing:

- For F0-prefixed messages, set the queued destination's device pointer to this CMIDIDevice, then call bridge.onSysExBytes with the complete message, the destination object, nCable and current milliseconds.
- For one-byte real-time messages, call bridge.onRealtimeByte.
- For channel messages, call bridge.onMidiMessage with status, data1, data2 (zero for two-byte Program Change) and current milliseconds.
- Return after dispatch so the same event is not also sent to the DX7 TGs.

These callback methods only copy bounded packets into a fixed-size ring queue. They do not load files, update the synth, or transmit SysEx. If an enqueue returns false, count/log the dropped event; check bridge.droppedPackets().

## 3. Process queued MIDI outside the audio callback

Call bridge.processPendingMidi(nowMs) from the regular MiniDexed main Process loop. It drains the input queue, performs program file reads and SysEx assembly, and queues any replies. The engine facade serializes short patch/control updates against audio rendering with a state lock. Do not call runtime engine methods directly from USB/serial interrupt callbacks.

Drain RefaceDxSysExTxQueue from the MIDI transmit task:

1. Dequeue a packet into a fixed 130-byte buffer.
2. Cast its device pointer to CMIDIDevice.
3. Call device->Send(buffer, length, cable).
4. Check droppedMessages() for queue overflow.

This keeps USB/DIN writes out of the audio path. A seven-message voice dump fits in the queue without allocating memory in the MIDI callback.

## 4. Replace the audio signal path

MiniDexed's CMiniDexed::ProcessSound is the audio hook. In the mono build, use bridge.renderMono. In the stereo/multi-core build, use renderStereo and bypass the MiniDexed TG mixer and shared reverb for the RefaceDX runtime path; the RDX engine already owns the two Reface DX effects slots.

The adapter produces interleaved float samples. Continue using MiniDexed's existing arm_float_to_q23 conversion and CSoundBaseDevice::Write path. Apply MiniDexed master volume as the adapter's masterGain argument. Preserve the existing PCM510x anti-mute last-sample guard.

The default RDX block is 64 frames. Verify that nFrames chosen by the MiniDexed sound queue is a multiple of DMA_BUFFER_LEN. If the target build uses another block size, set DMA_BUFFER_LEN at compile time and rebuild/test the engine with that setting. The engine sample rate is also a compile-time setting; it must match the Circle sound device.

Disable normal Dexed TG initialization and MiniDexed shared reverb for this mode. Reface DX uses one eight-voice engine and its own effects chain. Do not leave old TGs consuming CPU in the background.

## 5. Bind the original display and buttons

RefaceDxEditor is a display-independent menu model. Bind its pages to the MiniDexed UI:

- Voice Common: name, transpose, part mode, portamento, pitch bend, algorithm, LFO and pitch envelope.
- Operator: select OP1–OP4 and edit envelopes, scaling, sensitivity, output, feedback and frequency.
- Effects: select FX1/FX2 and edit type and two parameters.
- System: MIDI TX/RX channel, tune, transpose, tempo, contrast, sustain, auto power, speaker and MIDI Control Mode.

Use parameter() to obtain the label/address/range, read() to display current values, and write() to apply edits. Program selection and save can call bridge.runtime().selectProgram, saveCurrentProgram and saveSystemSettings.

The original MiniDexed screen/button event loop still needs an actual menu implementation. The editor model does not draw the UI itself.

## 6. Build and hardware gates

Before enabling the mode by default:

1. Build the Circle firmware for Raspberry Pi 4 with the actual sample rate and block size.
2. Confirm SD directory and read/write behavior on FAT.
3. Verify USB MIDI and DIN MIDI receive/transmit, including same-device/cable SysEx replies.
4. Verify note-on/off, sustain, pitch bend, program changes and Active Sensing.
5. Compare Reface DX system and voice SysEx dumps with a physical instrument.
6. Measure worst-case render time with eight voices and both effects slots active; verify no audio underruns.
7. Test power-cycle persistence of all 32 programs and system settings.

The host CI suite does not cover Circle APIs, DMA scheduling, Pi 4 timing, the actual MiniDexed display, or physical Reface DX interoperability. Those steps must be completed on hardware before calling the product finished.
