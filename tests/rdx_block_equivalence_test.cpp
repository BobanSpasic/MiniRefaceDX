#include "../src/engine/rdx/RDX_Synth.h"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>

static RDX_Patch makePatch(uint8_t algorithm, uint8_t mode) {
    RDX_Patch patch{};
    patch.common.transpose = 64;
    patch.common.pbRange = 72;
    patch.common.monoPoly = mode;
    patch.common.algorithm = algorithm;
    patch.common.lfoWave = 0; // deterministic sine; no shared PRNG state
    patch.common.lfoSpeed = 48;
    patch.common.lfoDelay = 0;
    patch.common.lfoPMD = 96;
    patch.common.portaTime = 40;
    for (unsigned i = 0; i < 4; ++i) {
        patch.common.pegRate[i] = static_cast<uint8_t>(80 + i * 8);
        patch.common.pegLevel[i] = static_cast<uint8_t>(48 + i * 12);
        patch.ops[i].enable = 1;
        patch.ops[i].egRate[0] = 127;
        patch.ops[i].egRate[1] = static_cast<uint8_t>(80 + i * 5);
        patch.ops[i].egRate[2] = 72;
        patch.ops[i].egRate[3] = 96;
        patch.ops[i].egLevel[0] = 127;
        patch.ops[i].egLevel[1] = 96;
        patch.ops[i].egLevel[2] = 72;
        patch.ops[i].egLevel[3] = 0;
        patch.ops[i].pegEnable = static_cast<uint8_t>(i & 1);
        patch.ops[i].lfoPMDEnable = static_cast<uint8_t>((i + 1) & 1);
        patch.ops[i].lfoAMD = static_cast<uint8_t>(i * 32);
        patch.ops[i].outLevel = static_cast<uint8_t>(96 + i * 7);
        patch.ops[i].feedback = static_cast<uint8_t>(i * 18);
        patch.ops[i].fbType = static_cast<uint8_t>(i & 1);
        patch.ops[i].freqMode = RDX_FREQ_RATIO;
        patch.ops[i].freqCoarse = static_cast<uint8_t>(1 + i);
        patch.ops[i].freqFine = static_cast<uint8_t>(i * 11);
        patch.ops[i].freqDetune = 64;
    }
    return patch;
}

static void compareChunk(RDX_Voice& reference, RDX_Voice& block,
                         RdxVoiceBlockScratch& scratch, uint32_t count,
                         bool mono) {
    float expected[RDX_RENDER_CHUNK] = {};
    const float sentinel = 3.125f;
    for (unsigned op = 0; op < 4; ++op) {
        for (unsigned i = 0; i < RDX_RENDER_CHUNK; ++i) {
            scratch.ratio[op][i] = sentinel;
            scratch.amp[op][i] = sentinel;
            scratch.wave[op][i] = sentinel;
        }
    }
    for (unsigned i = 0; i < RDX_RENDER_CHUNK; ++i)
        scratch.input[i] = sentinel;

    reference.updateLfo();
    block.updateLfo();
    for (uint32_t i = 0; i < count; ++i)
        expected[i] = reference.step();
    block.renderChunk(scratch, count, mono);

    for (uint32_t i = 0; i < count; ++i) {
        assert(std::isfinite(expected[i]));
        assert(std::isfinite(scratch.wave[0][i]));
        assert(std::memcmp(&expected[i], &scratch.wave[0][i],
                           sizeof(float)) == 0);
    }
    for (unsigned op = 0; op < 4; ++op) {
        for (uint32_t i = count; i < RDX_RENDER_CHUNK; ++i) {
            assert(scratch.ratio[op][i] == sentinel);
            assert(scratch.amp[op][i] == sentinel);
            assert(scratch.wave[op][i] == sentinel);
        }
    }
    for (uint32_t i = count; i < RDX_RENDER_CHUNK; ++i)
        assert(scratch.input[i] == sentinel);
}

int main() {
    RDX_Synth derive;
    derive.init();
    RdxVoiceBlockScratch scratch;

    unsigned cases = 0;
    for (uint8_t algorithm = 0; algorithm < 12; ++algorithm) {
        for (uint8_t mode = 0; mode < 3; ++mode) {
            for (uint32_t length = 0; length <= RDX_RENDER_CHUNK; ++length) {
                RDX_State::getState().controls = RDX_Controls{};
                RDX_Patch patch = makePatch(algorithm, mode);
                derive.applyPatch(patch);
                RDX_State::getState().controls.modWheelFactor = 0.25f;
                RDX_State::getState().controls.pitchbendSemitones = 1.5f;

                RDX_Voice reference;
                RDX_Voice block;
                reference.init();
                block.init();
                reference.cacheParams();
                block.cacheParams();
                reference.noteOn(60, 110);
                block.noteOn(60, 110);

                compareChunk(reference, block, scratch, length,
                             mode != RDX_MODE_POLY);

                // Exercise mono legato, release, retrigger and live operator
                // parameter refresh while the two render paths remain aligned.
                reference.noteOn(67, 100);
                block.noteOn(67, 100);
                compareChunk(reference, block, scratch, 17,
                             mode != RDX_MODE_POLY);
                reference.noteOff();
                block.noteOff();
                compareChunk(reference, block, scratch, 31,
                             mode != RDX_MODE_POLY);
                patch.ops[0].enable = static_cast<uint8_t>((algorithm + mode) & 1);
                RDX_State::getState().workingPatch = patch;
                reference.cacheParams();
                block.cacheParams();
                compareChunk(reference, block, scratch, 23,
                             mode != RDX_MODE_POLY);
                ++cases;
            }
        }
    }
    assert(cases == 12u * 3u * (RDX_RENDER_CHUNK + 1u));
    return 0;
}
