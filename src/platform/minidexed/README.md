# MiniDexed platform adapter

The platform boundary is designed to keep Circle classes out of the portable engine.

## Available pieces

- RefaceDxEngine: fixed-block stereo render and MIDI-facing synthesis facade.
- RefaceDxMidiAdapter: consumes MIDI channel messages and incremental SysEx bytes.
- VoiceProgramStore: platform storage interface used for Reface DX program change and save.
- RefaceDxFileProgramStore: newlib/FAT-compatible file implementation. It stores 32 programs in four banks of eight as B0P0.rdxv through B3P7.rdxv. The root directory must already exist.
- reface_dx_voice_file.h: 160-byte versioned voice file with CRC-16/CCITT-FALSE.

## Still required in the Circle application

- Register the engine as the active audio generator and split callbacks into 64-frame blocks (or compile with a matching engine block size).
- Connect the existing USB/DIN MIDI input callback to RefaceDxMidiAdapter; schedule SysEx output on the MIDI task, never in the audio callback.
- Create the voice directory on the SD card and configure the file store path.
- Replace Dexed-specific menus with Reface DX voice/operator/effect pages and connect buttons/encoder.
- Add a Circle firmware target and verify the Pi 4 build.

No Circle source has been copied into this repository, and no Pi 4 firmware build is claimed yet.
