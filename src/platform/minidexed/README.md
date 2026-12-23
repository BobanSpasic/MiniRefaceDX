# MiniDexed platform adapter

The platform boundary is designed to keep Circle classes out of the portable engine.

## Available pieces

- RefaceDxEngine: fixed-block stereo render and MIDI-facing synthesis facade.
- RefaceDxAudioAdapter: converts the engine's planar stereo buffers into interleaved stereo or mono float buffers for MiniDexed's PCM conversion path.
- RefaceDxMidiAdapter: consumes MIDI channel messages and incremental SysEx bytes.
- VoiceProgramStore: platform storage interface used for Reface DX program change and save.
- RefaceDxFileProgramStore: newlib/FAT-compatible file implementation. It stores 32 programs in four banks of eight as B0P0.rdxv through B3P7.rdxv. The root directory must already exist.
- reface_dx_voice_file.h: 160-byte versioned voice file with CRC-16/CCITT-FALSE.

## Still required in the Circle application

- Add RefaceDxEngine, RefaceDxAudioAdapter, RefaceDxMidiAdapter and the file store to the CMiniDexed application lifetime (static/member storage, not a small interrupt stack).
- Replace the current ProcessSound tone-generator mix path with RefaceDxAudioAdapter output; feed interleaved stereo to the existing float-to-Q23 conversion and sound-device write. Use mono adapter only if the selected sound device is configured mono.
- Split the sound callback into DMA_BUFFER_LEN blocks; the current default is 64 frames. Confirm MiniDexed's queue chunk size and compile-time sample rate.
- Connect USB/DIN MIDI input callbacks to RefaceDxMidiAdapter. Queue SysEx responses on the MIDI transmit task, never in the audio callback.
- Create the voice directory on the SD card and configure the file store path.
- Replace Dexed-specific menus with Reface DX common, four operator and two effect-slot pages; connect buttons/encoder and system settings.
- Add a Circle firmware target, build and boot on Pi 4, then measure worst-case render time with eight voices and both effects slots.

No Circle source has been copied into this repository, and no Pi 4 firmware build is claimed yet.
