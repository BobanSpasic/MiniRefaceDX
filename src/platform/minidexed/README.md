# MiniDexed platform adapter

This directory will contain the adapter between the portable engine and the
MiniDexed/Circle runtime on Raspberry Pi 4.

Responsibilities:
- Feed MIDI and controller events into the engine.
- Render into MiniDexed's existing audio buffers at the platform's native rate.
- Bridge SysEx input/output without blocking the audio path.
- Connect patch persistence, display and physical controls.

The exact interfaces will be selected after auditing the MiniDexed baseline.
No MiniDexed source has been copied into this repository.
