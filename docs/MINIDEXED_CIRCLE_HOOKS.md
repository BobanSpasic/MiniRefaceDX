# Circle / MiniDexed application integration guide

This guide targets MiniDexed main revision 3f0fb34f80247c393afa91684407aff135b86f1c. It is deliberately kept as an integration guide rather than an unverified patch against a moving upstream tree.

MiniRefaceDX already supplies the portable runtime and callback contracts. The remaining work is to bind them to the actual Circle objects and application lifecycle.

## 1. Add the runtime to CMiniDexed lifetime

Include these headers in the MiniDexed application translation unit:

- src/platform/minidexed/reface_dx_runtime.h
- src/platform/minidexed/reface_dx_callback_output.h
- src/ui/reface_dx_editor.h

Add long-lived members to CMiniDexed:

- CallbackSysExOutput for MIDI transmit.
- RefaceDxRuntime for engine, MIDI, voice files and system settings.
- RefaceDxEditor bound to that runtime.

Construct the output bridge before the runtime. Initialize the runtime only after the SD filesystem is mounted and the voice directory has been created. Keep the runtime as an application-lifetime object; do not construct it on the audio callback stack.

The default voice directory is /reface/voice. It must exist before runtime initialization. The runtime creates default voice 0 and default system settings if their files do not exist and storage is writable.

## 2. Route MIDI input and SysEx replies

CMIDIDevice::MIDIMessageHandler receives complete channel messages and complete SysEx messages after CMIDIKeyboard has assembled USB packets. Add an early RefaceDX-mode dispatch after MiniDexed's MIDI-thru forwarding and before the normal TG routing:

- For F0-prefixed messages, set the CallbackSysExOutput destination to the current CMIDIDevice and nCable, then pass the complete message to RefaceDxRuntime::feedMidiBytes.
- For one-byte real-time messages, update the runtime clock and pass the byte to feedMidiByte.
- For channel messages, pass status, data1 and data2 (zero for two-byte Program Change) to RefaceDxRuntime::onMidiMessage.
- Return after dispatch so the same event is not also sent to the DX7 TGs.

Use CallbackSysExOutput's callback to call the current device's Send(bytes, length, cable). CMIDIKeyboard::Send already queues USB MIDI output; CSerialMIDIDevice::Send supplies the DIN path. Do not write USB/DIN MIDI from the audio callback.

Call RefaceDxRuntime::setClockMs with the platform monotonic millisecond counter before input dispatch and call pollActiveSensing from the regular application process loop. This enables the 350 ms Active Sensing recovery timer.

## 3. Replace the audio signal path

MiniDexed's CMiniDexed::ProcessSound is the audio hook. In the mono build, use RefaceDxRuntime::renderMono. In the stereo/multi-core build, use renderStereo and bypass the MiniDexed TG mixer and shared reverb for the RefaceDX runtime path; the RDX engine already owns the two Reface DX effects slots.

The adapter produces interleaved float samples. Continue using MiniDexed's existing arm_float_to_q23 conversion and CSoundBaseDevice::Write path. Apply MiniDexed master volume as the adapter's masterGain argument. Preserve the existing PCM510x anti-mute last-sample guard.

The default RDX block is 64 frames. Verify that the nFrames value chosen by the MiniDexed sound queue is a multiple of DMA_BUFFER_LEN. If the target build uses another block size, set DMA_BUFFER_LEN at compile time and rebuild/test the engine with that setting. The engine sample rate is also a compile-time setting; it must match the Circle sound device.

Disable the normal Dexed TG initialization and MiniDexed shared reverb for this mode. Reface DX uses one eight-voice engine and its own effects chain. Do not leave the old TGs consuming CPU in the background.

## 4. Bind the original display and buttons

RefaceDxEditor is a display-independent menu model. Bind its pages to the MiniDexed UI:

- Voice Common: name, transpose, part mode, portamento, pitch bend, algorithm, LFO and pitch envelope.
- Operator: select OP1–OP4 and edit envelopes, scaling, sensitivity, output, feedback and frequency.
- Effects: select FX1/FX2 and edit type and two parameters.
- System: MIDI TX/RX channel, tune, transpose, tempo, contrast, sustain, auto power, speaker and MIDI Control Mode.

Use parameter() to obtain the label/address/range, read() to display current values, and write() to apply edits. Program selection and save can call RefaceDxRuntime::selectProgram, saveCurrentProgram and saveSystemSettings.

The original MiniDexed screen/button event loop still needs an actual menu implementation. The editor model does not draw the UI itself.

## 5. Build and hardware gates

Before enabling the mode by default:

1. Build the Circle firmware for Raspberry Pi 4 with the actual sample rate and block size.
2. Confirm the SD directory and read/write behavior on FAT.
3. Verify USB MIDI and DIN MIDI receive/transmit, including same-cable SysEx replies.
4. Verify note-on/off, sustain, pitch bend, program changes and Active Sensing.
5. Compare Reface DX system and voice SysEx dumps with a physical instrument.
6. Measure worst-case render time with eight voices and both effects slots active; verify no audio underruns.
7. Test power-cycle persistence of all 32 programs and system settings.

The host CI suite does not cover Circle APIs, DMA scheduling, Pi 4 timing, the actual MiniDexed display, or physical Reface DX interoperability. Those steps must be completed on hardware before calling the product finished.
