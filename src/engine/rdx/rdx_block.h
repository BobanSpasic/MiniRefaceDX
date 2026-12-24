#pragma once
#include <cstdint>

// Scratch shared by the single audio-rendering owner. Each lane contains
// independently evaluated per-sample modulation or operator output; no
// envelope, pitch or feedback state is held at block rate.
static const uint32_t RDX_RENDER_CHUNK = 32;

struct RdxVoiceBlockScratch {
    float ratio[4][RDX_RENDER_CHUNK];
    float amp[4][RDX_RENDER_CHUNK];
    float wave[4][RDX_RENDER_CHUNK];
    float input[RDX_RENDER_CHUNK];
};
