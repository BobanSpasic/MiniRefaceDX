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

A standalone `platform/circle` application and Pi 4 build script are present.
It mounts the SD card through `CStdlibAppStdio`, initializes the portable
runtime, renders audio in the main application loop into Circle's PWM sound
queue, receives class-compliant USB MIDI packets, and drains queued Yamaha
SysEx replies through the originating USB MIDI device. It deliberately keeps
synthesis out of the DMA interrupt. This is a separate Circle application,
not yet a patch to CMiniDexed's original display/menu application.

## Circle work still outstanding

1. Port the working standalone Circle audio/MIDI path into the original CMiniDexed lifecycle if retaining its exact UI/configuration infrastructure remains the preferred integration route.
2. Add DIN UART MIDI input/output and support multiple USB MIDI devices/cables.
3. Bind RefaceDxEditor pages to the original MiniDexed display, buttons and encoder.
4. Add graceful shutdown/recovery and storage diagnostics for the Circle application.
5. Cross-build with the documented AArch64 toolchain, boot on Pi 4 and measure worst-case render time with eight voices and both effects slots.

The repository now contains a Circle application that connects PWM audio,
USB MIDI and queued SysEx transmission, but no successful Pi 4 cross-build or
hardware boot has yet been recorded. DIN MIDI, the original MiniDexed screen/
button integration, real-time performance measurements and physical Reface DX
interoperability remain outstanding.
