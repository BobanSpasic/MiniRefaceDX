# Circle / MiniDexed application integration guide

This guide targets MiniDexed main revision 3f0fb34f80247c393afa91684407aff135b86f1c. It is an integration recipe, not a claim that the Circle firmware has already been built.

MiniRefaceDX supplies the portable runtime, editor model and Circle callback bridge. The remaining work is to bind these pieces to the actual Circle objects and application lifecycle.

## 1. Add the runtime to CMiniDexed lifetime

Include:

- src/platform/minidexed/reface_dx_circle_bridge.h
- src/ui/reface_dx_editor.h

Add a long-lived RefaceDxCircleBridge member (or a pointer created during Initialize) to CMiniDexed, plus a RefaceDxEditor bound to bridge.runtime(). The bridge owns the callback SysEx output, runtime, engine, MIDI adapter, audio adapter and file stores. Its callback forwards replies to the currently selected CMIDIDevice and cable.

Initialize the bridge only after the SD filesystem is mounted and the voice directory has been created. Keep it as an application-lifetime object; do not construct it on the audio callback stack.

The default voice directory is /reface/voice. It must exist before runtime initialization. The runtime creates default voice 0 and default system settings if their files do not exist and storage is writable.

## 2. Route MIDI input and SysEx replies

CMIDIDevice::MIDIMessageHandler receives complete channel messages and complete SysEx messages after CMIDIKeyboard has assembled USB packets. Add an early RefaceDX-mode dispatch after MiniDexed's MIDI-thru forwarding and before normal TG routing:

- For F0-prefixed messages, call RefaceDxCircleBridge::onSysExBytes with the complete message, this device, nCable and current milliseconds.
- For one-byte real-time messages, call onRealtimeByte.
- For channel messages, call onMidiMessage with status, data1, data2 (zero for two-byte Program Change) and current milliseconds.
- Return after dispatch so the same event is not also sent to the DX7 TGs.

The bridge callback calls the current device's Send(bytes, length, cable). CMIDIKeyboard::Send already queues USB MIDI output; CSerialMIDIDevice::Send supplies the DIN path. Do not write USB/DIN MIDI from the audio callback.

Call RefaceDxCircleBridge::processMidiTimeouts from the regular application process loop with the monotonic millisecond counter. This enables the 350 ms Active Sensing recovery timer.

## 3. Replace the audio signal path

MiniDexed's CMiniDexed::ProcessSound is the audio hook. In the mono build, use RefaceDxCircleBridge::renderMono. In the stereo/multi-core build, use renderStereo and bypass the MiniDexed TG mixer and shared reverb for the RefaceDX runtime path; the RDX engine already owns the two Reface DX effects slots.

The adapter produces interleaved float samples. Continue using MiniDexed's existing arm_float_to_q23 conversion and CSoundBaseDevice::Write path. Apply MiniDexed master volume as the adapter's masterGain argument. Preserve the existing PCM510x anti-mute last-sample guard.

The default RDX block is 64 frames. Verify that the nFrames value chosen by the MiniDexed sound queue is a multiple of DMA_BUFFER_LEN. If the target build uses another block size, set DMA_BUFFER_LEN at compile time and rebuild/test the engine with that setting. The engine sample rate is also a compile-time setting; it must match the Circle sound device.

Disable normal Dexed TG initialization and MiniDexed shared reverb for this mode. Reface DX uses one eight-voice engine and its own effects chain. Do not leave old TGs consuming CPU in the background.

## 4. Bind the original display and buttons

RefaceDxEditor is a display-independent menu model. Bind its pages to the MiniDexed UI:

- Voice Common: name, transpose, part mode, portamento, pitch bend, algorithm, LFO and pitch envelope.
- Operator: select OP1–OP4 and edit envelopes, scaling, sensitivity, output, feedback and frequency.
- Effects: select FX1/FX2 and edit type and two parameters.
- System: MIDI TX/RX channel, tune, transpose, tempo, contrast, sustain, auto power, speaker and MIDI Control Mode.

Use parameter() to obtain the label/address/range, read() to display current values, and write() to apply edits. Program selection and save can call bridge.runtime().selectProgram, saveCurrentProgram and saveSystemSettings.

The original MiniDexed screen/button event loop still needs an actual menu implementation. The editor model does not draw the UI itself.

## 5. Build and hardware gates

Before enabling the mode by default:

1. Build the Circle firmware for Raspberry Pi 4 with the actual sample rate and block size.
2. Confirm SD directory and read/write behavior on FAT.
3. Verify USB MIDI and DIN MIDI receive/transmit, including same-cable SysEx replies.
4. Verify note-on/off, sustain, pitch bend, program changes and Active Sensing.
5. Compare Reface DX system and voice SysEx dumps with a physical instrument.
6. Measure worst-case render time with eight voices and both effects slots active; verify no audio underruns.
7. Test power-cycle persistence of all 32 programs and system settings.

The host CI suite does not cover Circle APIs, DMA scheduling, Pi 4 timing, the actual MiniDexed display, or physical Reface DX interoperability. Those steps must be completed on hardware before calling the product finished.
