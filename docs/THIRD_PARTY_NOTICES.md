# Third-party notices and licensing

## Candidate synthesis engine

The initial technical candidate is:

- [PicoFaceDX](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX)
- [RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu)

The PicoVintageSynthCollection repository contains a GPLv3 license and identifies PicoFaceDX's engine as ported from an ESP32/Arduino Reface DX reference. The original RDX-Reface-DX-emu repository's public GitHub metadata still reports no detected license, and its README does not itself state a license.

**Licensing status for this project:** the project has received confirmation that the candidate Reface DX synthesis engine is licensed under GNU GPL version 3. This confirmation resolves the previous reuse gate for the engine. The project records this confirmation separately because the original repository's public metadata has not been updated to reflect it. The source port will preserve upstream copyright notices and document every imported or adapted file.

## Provenance and compliance checklist

- Candidate source: [PicoFaceDX](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX), derived from [RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu).
- Reference collection revision inspected: `37ba4b86e8f3c98a9b56d06ddf47914210ce1625`.
- Engine license status: GPLv3 confirmed for this project; the repository-level license text is included as `LICENSE`.
- Preserve original copyright and license headers; mark modified files and dates as required by GPLv3.
- Keep a per-file provenance ledger for imported and adapted engine files.
- Independently verify factory voice data, presets and other assets; the engine's GPLv3 confirmation does not automatically establish their licensing.
- When distributing firmware or binaries, provide the corresponding source and other GPLv3-required materials for the conveyed build.

## Project license

MiniRefaceDX is released under GNU GPL version 3. See the root `LICENSE` file. Third-party assets may have separate terms and are tracked independently.
