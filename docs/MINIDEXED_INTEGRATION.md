# MiniDexed integration findings

MiniRefaceDX remains a separate repository; these notes define the adapter boundary and do not modify the original MiniDexed tree.

## Existing MiniDexed responsibilities

The original MiniDexed application uses Circle bare-metal services and provides audio, MIDI device enumeration/routing, configuration, SD-card access, display, buttons and its Dexed-specific menus. Its MIDI layer currently routes MIDI to DX7/TG instances and has DX7-oriented SysEx handling. Those structures cannot be reused as if Reface DX voice blocks or parameter addresses were DX7-compatible.

The audio output path is CMiniDexed::ProcessSound. In the stereo/multi-core build it mixes TG output, adds MiniDexed's shared reverb, interleaves left/right samples, converts float to Q23 and writes the sound device. MiniRefaceDX should replace the tone-generator mix/reverb segment with RefaceDxAudioAdapter output while retaining the sound-device conversion and DMA write path. The mono build can use the mono adapter.

The existing MiniDexed SD-card loader uses standard C file operations (opendir, fopen, fread) for SysEx banks. MiniRefaceDX uses the same standard-library style for its per-program voice files and system settings file. The configured root directory must exist before runtime initialization.

## Adapter boundary now available

- RefaceDxRuntime: portable single-instance composition of engine, MIDI/SysEx, voice store, system store and audio adapter.
- RefaceDxAudioAdapter and RefaceDxCircleBridge: planar engine output to interleaved stereo/mono float buffers and callback routing.
- RefaceDxMidiAdapter: MIDI channel-message and incremental SysEx dispatch, including MIDI Control Mode, omni channel and Active Sensing.
- RefaceDxSysExHandler: Yamaha identity, system-common and voice-dump commands.
- RefaceDxFileProgramStore and RefaceDxSystemFileStore: SD/newlib-compatible persistence.
- RefaceDxEditor: display-independent menu/parameter model.

See [the Circle hook guide](MINIDEXED_CIRCLE_HOOKS.md) for the concrete CMiniDexed, CMIDIDevice and ProcessSound integration points.

## Circle bootstrap now present

The repository now tracks the upstream-compatible `circle-stdlib` dependency
as a pinned submodule. Its nested Circle and Circle-Newlib gitlinks are
initialized by `scripts/init-circle-submodules.sh`; optional mbedTLS is not
needed for the initial firmware.

A first `platform/circle` smoke application and Pi 4 build script are present.
The smoke app mounts the SD card through `CStdlibAppStdio`, initializes the
portable runtime, sends a test note, renders one stereo block and checks that
the output is finite. This validates the Circle/Newlib build integration when
the cross-toolchain is available, but it does not yet connect physical audio
or MIDI.

## Circle work still outstanding

1. Add RefaceDxRuntime to CMiniDexed lifetime, with static/member storage.
2. In ProcessSound, replace the Dexed tone-generator/reverb signal path with adapter output, then retain MiniDexed's PCM conversion and sound-device write. Verify the configured sample rate and DMA_BUFFER_LEN.
3. Route MIDI note, CC, pitch bend, program change and SysEx events from the existing CMIDIDevice callback into RefaceDxRuntime.
4. Queue SysEx responses for the MIDI transmit task; do not perform USB/DIN writes in audio context.
5. Create the voice/system directory on the SD card and connect the file store.
6. Bind RefaceDxEditor pages to the original display, buttons and encoder.
7. Replace the smoke-only kernel with the full Pi 4 application, boot it on hardware and measure worst-case render time with eight voices and both effects slots.

The repository now contains a Circle smoke firmware target, but not the final
Circle synthesizer application. No successful Pi 4 cross-build or hardware
boot has yet been recorded. Actual audio DMA, MIDI device callback glue,
SysEx transmit routing and MiniDexed screen/button integration remain
outstanding.
