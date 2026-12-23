# MiniDexed integration findings

This document records an inspection of the public `BobanSpasic/MiniDexed`
source tree. MiniRefaceDX remains a separate repository; these findings are
used to define an adapter boundary, not to copy or modify the MiniDexed tree.

## Existing host responsibilities

The MiniDexed application is a Circle bare-metal program. Its kernel initializes
Circle services, USB MIDI, configuration, and the `CMiniDexed` application
object. The main processing loop calls `CMiniDexed::Process()`, updates the
screen, and services CPU throttling.

The source tree separates several concerns:

- `kernel.cpp` / `kernel.h`: Circle startup, USB setup, scheduler and main loop.
- `mididevice.cpp` / `mididevice.h`: MIDI device enumeration/routing, channel
  mapping, MIDI thru and incoming SysEx dispatch.
- `uimenu.cpp` / `uimenu.h`: current Dexed-oriented menu and parameter editor.
- `config.cpp` / `config.h`: persistent configuration.
- `Synth_Dexed`: a separate Git submodule used by the current build.
- `dexedadapter.h`: synchronization wrapper around the Dexed synthesis API.

The current `mididevice.h` defines `MAX_DX7_SYSEX_LENGTH` as 4104 bytes.
That is a MiniDexed/DX7 implementation limit, not evidence of the correct
maximum Reface DX message size. MiniRefaceDX must define its own limit based on
verified Reface DX message formats and the available memory budget.

## Proposed MiniRefaceDX boundary

The new engine should expose a small platform-neutral interface:

1. Load and serialize one internal voice model.
2. Receive note-on, note-off, controllers, pitch bend and channel pressure.
3. Render a bounded block of stereo or mono samples.
4. Apply voice-level parameter changes without depending on Circle classes.
5. Report engine capabilities and resource usage for the Pi 4 target.

The MiniDexed/Circle adapter should own hardware-specific concerns: audio
buffers, scheduling, MIDI device callbacks, locking/interrupt constraints,
configuration persistence, buttons and display drawing. The portable engine
must not include Circle headers.

The existing MIDI device layer can be adapted to route Reface DX SysEx bytes
to a protocol decoder, but the current DX7-oriented voice dump path and
parameter menus must not be reused as if their formats were compatible.

## Initial host-testable implementation

`src/midi/sysex_stream_parser.h` provides only incremental MIDI SysEx framing.
It handles split input chunks, real-time bytes interleaved in SysEx, malformed
status bytes, message restart and bounded-buffer overflow. It deliberately does
not decode Yamaha manufacturer/model IDs, addresses, parameter IDs, dump
formats or checksums. Those must be implemented only after verification against
authoritative Reface DX documentation and captured hardware traffic.

Run the host test suite with:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Current status

The parser and host tests are scaffolding, not a Reface DX SysEx implementation.
No audio engine, voice compatibility layer, Yamaha protocol decoder or Pi 4
firmware build is claimed by this milestone.
