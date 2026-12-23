# MiniRefaceDX

A Reface DX-inspired four-operator FM synthesizer for the original MiniDexed
hardware platform: Raspberry Pi 4 running Circle.

The goal is a close, playable reproduction of the Yamaha Reface DX, with native
Reface DX MIDI and SysEx compatibility. This is a separate MiniDexed-based
project; it does not use or modify the TX81Z engine or the original MiniDexed
repository.

## Target platform

- Raspberry Pi 4 / Circle bare-metal runtime
- MiniDexed audio, MIDI, display, buttons and configuration infrastructure
- Four-operator FM synthesis and all 12 Reface DX algorithms
- Reface DX operator, envelope, LFO and pitch-envelope behavior
- Reface DX effects and voice allocation
- Native Reface DX SysEx receive/transmit, including parameter changes,
  requests and voice dumps

## Project status

**Early infrastructure milestone.** A portable, bounded MIDI SysEx byte-stream framer, Reface DX message builders
(parameter change, parameter request, dump request and bulk blocks), bulk-block
checksum validation, a raw voice-block model, a seven-message voice-dump
serializer and host tests are now present. The MiniDexed integration
boundaries have been inspected and documented. No Reface DX synthesis engine,
complete voice-dump assembler, parameter decoder, voice model or Pi 4 firmware
build is implemented yet.

The initial engine candidate is the DX engine in
[Michi71/PicoVintageSynthCollection](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX),
which is itself derived from
[copych/RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu).
The latter repository currently has no explicit license file or GitHub license
metadata. We will not copy or adapt that engine until its reuse and derivative
licensing terms are confirmed with its author. See
[THIRD_PARTY_NOTICES.md](docs/THIRD_PARTY_NOTICES.md).

## Architecture

The port will separate the synthesizer core from MiniDexed/Circle integration:

- `src/engine/`: portable Reface DX synthesis engine
- `src/platform/minidexed/`: audio, MIDI, timing and hardware adapters
- `src/midi/`: Reface DX MIDI and SysEx protocol implementation
- `src/voice/`: patch model, voice serialization and validation
- `tests/`: host-side engine, patch and SysEx tests
- `docs/`: porting notes, protocol references and compatibility results

The engine must not depend on Circle, MiniDexed UI classes, Raspberry Pi
registers or hardware drivers. The platform adapter owns those boundaries.

## Compatibility goals

1. Correct 4-op topology and all 12 algorithms.
2. Reface DX patch parameter model and sound-shaping behavior.
3. Correct MIDI channel messages and Reface DX SysEx framing, addressing,
   checksums and message lengths.
4. Single-voice and bulk voice transfer, parameter change and parameter request.
5. Interoperability tests with a real Reface DX where available, plus Dexed and
   Soundmondo for the applicable voice/SysEx workflows.

Compatibility is a test target, not a claim that every behavior is already
implemented.

## Documentation

- [Porting plan](docs/PORTING_PLAN.md)
- [MiniDexed integration findings](docs/MINIDEXED_INTEGRATION.md)
- [Reface DX SysEx protocol reference](docs/REFACE_DX_SYSEX.md)
- [Third-party notices and licensing gate](docs/THIRD_PARTY_NOTICES.md)
- [Validation plan](docs/VALIDATION.md)

## Host tests

Build and run the portable tests with:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

GitHub Actions runs this host test suite on pushes and pull requests. This is
not a firmware build and does not validate Pi 4 real-time audio performance.
