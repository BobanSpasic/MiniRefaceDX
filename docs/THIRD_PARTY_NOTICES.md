# Third-party notices and licensing

## RDX synthesis engine and effects

The imported synthesis and effects implementation originates from:

- [PicoFaceDX](https://github.com/Michi71/PicoVintageSynthCollection/tree/main/instruments/PicoFaceDX)
- [RDX-Reface-DX-emu](https://github.com/copych/RDX-Reface-DX-emu)

The PicoVintageSynthCollection revision inspected for the original port is 37ba4b86e8f3c98a9b56d06ddf47914210ce1625. Additional effect-processing references were ported from [FM1-RDX](https://github.com/copych/FM1-RDX), including its DC blocker and measured effect-level calibration data. The imported code retains GPL SPDX headers and upstream source comments. The calibration coefficients are provisional in this port until independently measured against MiniRefaceDX's exact effect processors and voices.

The project received confirmation that the candidate Reface DX synthesis engine is licensed under GPLv3. The original RDX-Reface-DX-emu repository's public GitHub license metadata has not been updated; this confirmation is recorded separately here. This project includes GPL-3.0-or-later terms in its root LICENSE.

## Compliance

- Preserve upstream copyright and license notices.
- Mark local modifications clearly and retain per-file provenance.
- Do not assume that factory presets, voice banks, screenshots or other bundled assets are covered by the engine license; review each asset separately.
- When distributing firmware or binaries, provide corresponding source and all GPLv3-required materials.
- Circle and MiniDexed remain external projects with their own licensing and attribution requirements.
