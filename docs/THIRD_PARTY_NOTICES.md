# Third-party notices and licensing gate

## Candidate synthesis engine

The initial technical candidate is:

- [PicoFaceDX](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX)
- [RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu)

The PicoVintageSynthCollection repository describes its collection as GPL-3.0-or-later and identifies PicoFaceDX's engine as derived from an ESP32 Reface DX emulation. Its README points to the upstream project for the engine's licence. The upstream RDX-Reface-DX-emu repository currently exposes no GitHub licence metadata or explicit licence file, and its README does not grant a reuse licence.

A downstream GPL declaration does not by itself establish that upstream code was permissively licensed for copying. Therefore this project will not copy, adapt, or redistribute the RDX-derived engine until the original author confirms the applicable licence or grants permission.

## Required clearance

Before importing candidate code, record:
1. The original engine author's explicit licence or written permission.
2. Whether that permission covers modification and redistribution in a GPL-3.0-or-later project.
3. Required copyright notices and attribution.
4. Separate provenance/licensing status for factory voice data, samples, tables and other assets.

If clearance is unavailable, implement an independent engine from documented Reface DX behavior and independently authored code, without copying protected implementation.

## Project code

No project-wide licence is asserted yet. A licence will be added once the provenance and compatibility strategy are settled.
