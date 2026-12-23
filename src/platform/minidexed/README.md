# MiniDexed platform adapter

The platform boundary is designed to keep Circle classes out of the portable engine.

## Available pieces

- RefaceDxRuntime: owns the single engine, audio adapter, MIDI/SysEx adapter, voice file store and system settings store.
- RefaceDxCircleBridge: callback-facing wrapper for MIDI input, same-device/cable SysEx replies, Active Sensing and audio rendering.
- RefaceDxAudioAdapter: converts planar stereo engine buffers into interleaved stereo or mono float buffers for MiniDexed's PCM conversion path.
- RefaceDxMidiAdapter: consumes MIDI channel messages and incremental SysEx bytes, including MIDI Control Mode and Active Sensing.
- CallbackSysExOutput: sends replies through a callback that can enqueue on the active CMIDIDevice and cable.
- RefaceDxFileProgramStore and RefaceDxSystemFileStore: newlib/FAT-compatible persistence for 4 banks × 8 programs and system settings.
- RefaceDxEditor: parameter/menu model for voice common/name, operators 1–4, effects 1–2 and system settings.

Voice files are named B0P0.rdxv through B3P7.rdxv. System settings are stored in system.rdxs. Both stores use versioned CRC-protected formats and require the root directory to exist on the mounted SD card.

## Still required in the Circle application

- Add RefaceDxCircleBridge to CMiniDexed application lifetime (static/member storage, not a small interrupt stack).
- Replace the current ProcessSound tone-generator mix path with bridge.renderStereo or renderMono output; feed interleaved float samples to the existing float-to-Q23 conversion and sound-device write.
- Split the sound callback into DMA_BUFFER_LEN blocks; current default is 64 frames. Confirm MiniDexed queue chunk size and compile-time sample rate.
- Connect USB/DIN MIDI input callbacks to the bridge and queue SysEx responses on the MIDI transmit task, never in the audio callback.
- Create the voice/system directory on the SD card and configure the store path.
- Bind RefaceDxEditor pages to the original display, buttons and encoder; implement actual navigation and save confirmation.
- Add a Circle firmware target, build and boot on Pi 4, then measure worst-case render time with eight voices and both effects slots.

No Circle source has been copied into this repository, and no Pi 4 firmware build is claimed yet.
