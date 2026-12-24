# MiniDexed platform adapter

The platform boundary is designed to keep Circle classes out of the portable engine.

## Available pieces

- RefaceDxRuntime: owns the single engine, audio adapter, MIDI/SysEx adapter, voice file store and system settings store.
- RefaceDxCircleBridge: bounded callback queue for MIDI input; dispatches MIDI/SysEx from the main loop before audio, and handles fragmented SysEx.
- RefaceDxAudioAdapter: converts planar stereo engine buffers into interleaved stereo or mono float buffers for MiniDexed's PCM conversion path.
- RefaceDxMidiAdapter: consumes MIDI channel messages and incremental SysEx bytes, including MIDI Control Mode and Active Sensing.
- CallbackSysExOutput and RefaceDxSysExTxQueue: defer replies to the MIDI transmit task while preserving device/cable routing.
- RefaceDxFileProgramStore and RefaceDxSystemFileStore: newlib/FAT-compatible persistence for 4 banks × 8 programs and system settings.
- RefaceDxRuntime: import concatenated Yamaha .syx voice/system dumps and export one voice, a program range or system settings.
- RefaceDxEditor: parameter/menu model for voice common/name, operators 1–4, effects 1–2 and system settings.

Voice files are named B0P0.rdxv through B3P7.rdxv. System settings are stored in system.rdxs. Both stores use versioned CRC-protected formats and require the root directory to exist on the mounted SD card.

## Standalone Circle application now present

`platform/circle` uses these adapters in a separate Circle/Newlib application:
PWM audio is fed through Circle's signed-16 stereo sound queue, USB MIDI
callbacks enqueue channel and fragmented SysEx packets, the main loop processes
the bridge and drains Yamaha SysEx replies through the originating USB MIDI
device, and the runtime uses the SD/Newlib file stores. The engine is rendered
in the main loop, not from the DMA interrupt.

## Still required in the original MiniDexed application

- Add RefaceDxCircleBridge to CMiniDexed application lifetime (static/member storage, not a small interrupt stack).
- Process the MIDI input queue from the main Process loop; drain the SysEx transmit queue from the MIDI transmit task.
- Replace the current ProcessSound tone-generator mix path with bridge.renderStereo or renderMono output; feed interleaved float samples to the existing float-to-Q23 conversion and sound-device write.
- Confirm MiniDexed queue chunk size, DMA_BUFFER_LEN and compile-time sample rate.
- Create the voice/system directory on the SD card and configure the store path.
- Bind RefaceDxEditor pages to the original display, buttons and encoder; implement actual navigation and save confirmation.
- Cross-build and boot the standalone Circle target on Pi 4, then measure worst-case render time with eight voices and both effects slots.

Circle is included through the pinned `circle-stdlib` submodule; no successful Pi 4 cross-build or hardware boot is claimed yet.
