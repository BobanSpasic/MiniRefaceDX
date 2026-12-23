# Circle / MiniDexed application integration guide

This guide targets MiniDexed main revision 3f0fb34f80247c393afa91684407aff135b86f1c. It is an integration recipe, not a claim that the Circle firmware has already been built.

MiniRefaceDX supplies the portable runtime, editor model, bounded MIDI callback bridge and SysEx transmit queue. The remaining work is to bind these pieces to the actual Circle objects and application lifecycle.

## 1. Add long-lived objects to CMiniDexed

Include the Circle bridge, SysEx transmit queue and editor headers. Add application-lifetime members for RefaceDxSysExTxQueue, a stable RefaceDxQueuedSysExDestination per MIDI device, RefaceDxCircleBridge constructed with enqueueRefaceDxSysEx, and RefaceDxEditor bound to bridge.runtime().

Initialize the bridge only after the SD filesystem is mounted and the voice directory has been created. Keep these objects alive for the whole application; do not construct them on the audio callback stack.

The default voice directory is /reface/voice. It must exist before runtime initialization. The runtime creates default voice 0 and default system settings if their files do not exist and storage is writable.

## 2. Keep MIDI callbacks bounded

CMIDIDevice::MIDIMessageHandler receives complete channel messages and complete SysEx messages after CMIDIKeyboard has assembled USB packets. Add an early RefaceDX-mode dispatch after MIDI-thru forwarding and before normal TG routing:

- For F0-prefixed messages, set the queued destination's device pointer to this CMIDIDevice, then call bridge.onSysExBytes with the complete message, the stable destination object, nCable and current milliseconds.
- For fragmented serial SysEx, call bridge.onMidiStreamBytes for each ordered fragment.
- For one-byte real-time messages, call bridge.onRealtimeByte.
- For channel messages, call bridge.onMidiMessage with status, data1, data2 (zero for two-byte Program Change) and current milliseconds.
- Return after dispatch so the same event is not also sent to the DX7 TGs.

These callback methods only copy bounded packets into a fixed-size ring queue. They do not load files, update the synth, or transmit SysEx. If an enqueue returns false, count/log the dropped event; check bridge.droppedPackets().

## 3. Process queued MIDI outside the audio callback

Call bridge.processPendingMidi(nowMs) from the regular MiniDexed main Process loop. It drains the input queue, performs program file reads and SysEx assembly, and queues any replies. The engine facade serializes short patch/control updates against audio rendering with a state lock. Do not call engine methods directly from USB/serial interrupt callbacks.

Drain RefaceDxSysExTxQueue from the MIDI transmit task:

1. Dequeue a packet into a fixed 130-byte buffer.
2. Cast its device pointer to CMIDIDevice.
3. Call device->Send(buffer, length, cable).
4. Check droppedMessages() for queue overflow.

This keeps USB/DIN writes out of the audio path. A seven-message voice dump fits in the queue without allocating memory in the MIDI callback. Keep one stable destination record per active MIDI device; do not reuse or mutate a record while queued packets still refer to it.

## 4. Replace the audio signal path

MiniDexed's CMiniDexed::ProcessSound is the audio hook. In the mono build, use bridge.renderMono. In the stereo/multi-core build, use renderStereo and bypass the MiniDexed TG mixer and shared reverb for the RefaceDX runtime path; the RDX engine already owns the two Reface DX effects slots.

The adapter produces interleaved float samples. Continue using MiniDexed's existing arm_float_to_q23 conversion and CSoundBaseDevice::Write path. Apply MiniDexed master volume as the adapter's masterGain argument. Preserve the existing PCM510x anti-mute last-sample guard.

The default RDX block is 64 frames. Verify that nFrames chosen by the MiniDexed sound queue is a multiple of DMA_BUFFER_LEN. If the target build uses another block size, set DMA_BUFFER_LEN at compile time and rebuild/test the engine with that setting. The engine sample rate is also a compile-time setting; it must match the Circle sound device.

Disable normal Dexed TG initialization and MiniDexed shared reverb for this mode. Reface DX uses one eight-voice engine and its own effects chain. Do not leave old TGs consuming CPU in the background.

## 5. Bind the original display and buttons

RefaceDxEditor is a display-independent menu model. Bind its pages to the MiniDexed UI: Voice Common/name, Operator 1–4, Effects 1–2 and System. Use parameter() for labels/addresses/ranges, read() to display values, and write() to apply edits. Program selection and save can call bridge.runtime().selectProgram, saveCurrentProgram and saveSystemSettings. The runtime also imports concatenated Yamaha .syx files into a chosen program range and exports a voice, program range or system dump.

The original MiniDexed screen/button event loop still needs an actual menu implementation. The editor model does not draw the UI itself.

## 6. Build and hardware gates

Follow [the device test procedure](DEVICE_TEST_PROCEDURE.md) for the full MIDI, SysEx, sound and persistence checklist.

Build Circle firmware for Raspberry Pi 4 with the actual sample rate and block size; confirm SD read/write behavior; verify USB/DIN MIDI and same-device/cable SysEx; test note, sustain, pitch bend, program changes and Active Sensing; compare SysEx with a physical Reface DX; measure worst-case render time with eight voices and both effects slots; and test power-cycle persistence of all 32 programs and system settings.

The host CI suite does not cover Circle APIs, DMA scheduling, Pi 4 timing, the actual MiniDexed display, or physical Reface DX interoperability. Those steps must be completed on hardware before calling the product finished.
