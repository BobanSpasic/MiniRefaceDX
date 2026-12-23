# MiniDexed integration findings

MiniRefaceDX remains a separate repository; these notes define the adapter boundary and do not modify the original MiniDexed tree.

## Existing MiniDexed responsibilities

The original MiniDexed application uses Circle bare-metal services and provides audio, MIDI device enumeration/routing, configuration, SD-card access, display, buttons and its Dexed-specific menus. Its MIDI layer currently routes MIDI to DX7/TG instances and has DX7-oriented SysEx handling. Those structures cannot be reused as if Reface DX's voice blocks or parameter addresses were DX7-compatible.

The existing MiniDexed SD-card loader uses standard C file operations (opendir, fopen, fread) for SysEx banks. The MiniRefaceDX file store uses the same standard-library style but a separate versioned per-program format. The platform must create the configured directory before constructing the store.

## Adapter boundary now available

- RefaceDxEngine: portable synthesis facade; one global-state engine instance; fixed-size render blocks.
- RefaceDxMidiAdapter: MIDI channel-message and incremental SysEx dispatch.
- RefaceDxSysExHandler: Yamaha identity, parameter and voice-dump commands.
- VoiceProgramStore: abstract 4-bank × 8-slot persistence contract.
- RefaceDxFileProgramStore: SD/newlib-compatible implementation using .rdxv files.

## Circle work still outstanding

1. Add the engine/effects objects to the MiniDexed application lifetime (static/member storage, not a small interrupt stack).
2. Route the MiniDexed audio callback into 64-frame engine blocks and confirm the configured sample rate matches the compile-time engine rate.
3. Feed USB/DIN MIDI messages to RefaceDxMidiAdapter, preserving complete SysEx framing and channel filtering.
4. Queue SysEx responses for the MIDI transmit task; do not perform USB/DIN writes in audio context.
5. Create the voice directory on the SD card and connect the file store.
6. Replace Dexed menu/parameter pages with Reface DX common, four operator and two effect-slot pages.
7. Build and boot on Pi 4; measure worst-case render time with eight voices and both effects slots.

The repository currently has a host build only. It does not yet contain the Circle application, the actual Circle callback glue or a firmware target.
