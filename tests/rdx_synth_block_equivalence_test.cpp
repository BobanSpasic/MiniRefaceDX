#include "../src/engine/rdx/RDX_Synth.h"

#include <cassert>
#include <cstdint>
#include <cstring>

static RDX_Patch makePatch(uint8_t algorithm) {
    RDX_Patch patch{};
    patch.common.transpose = 64;
    patch.common.pbRange = 48;
    patch.common.monoPoly = RDX_MODE_POLY;
    patch.common.algorithm = algorithm;
    patch.common.lfoWave = 0;
    patch.common.lfoSpeed = 54;
    patch.common.lfoDelay = 0;
    patch.common.lfoPMD = 64;
    for (unsigned op = 0; op < 4; ++op) {
        patch.ops[op].enable = 1;
        patch.ops[op].outLevel = static_cast<uint8_t>(88 + op * 9);
        patch.ops[op].feedback = static_cast<uint8_t>(op * 12);
        patch.ops[op].freqMode = RDX_FREQ_RATIO;
        patch.ops[op].freqCoarse = static_cast<uint8_t>(1 + op);
        patch.ops[op].freqFine = static_cast<uint8_t>(op * 7);
        patch.ops[op].freqDetune = 64;
        patch.ops[op].lfoAMD = static_cast<uint8_t>(op * 20);
        patch.ops[op].egRate[0] = 127;
        patch.ops[op].egRate[1] = 96;
        patch.ops[op].egRate[2] = 72;
        patch.ops[op].egRate[3] = 96;
        patch.ops[op].egLevel[0] = 127;
        patch.ops[op].egLevel[1] = 96;
        patch.ops[op].egLevel[2] = 80;
        patch.ops[op].egLevel[3] = 0;
    }
    return patch;
}

static void updateReferenceLFO(RDX_Synth& synth) {
    for (int i = 0; i < MAX_VOICES; ++i) {
        if (synth.getVoice(i).isActive())
            synth.getVoice(i).updateLfo();
    }
}

int main() {
    RDX_Synth samplePath;
    RDX_Synth blockPath;
    samplePath.init();
    blockPath.init();

    const uint32_t lengths[] = {64, 31, 32, 1, 96, 17};
    for (uint8_t algorithm = 0; algorithm < 12; ++algorithm) {
        RDX_State::getState().controls = RDX_Controls{};
        const RDX_Patch patch = makePatch(algorithm);
        samplePath.applyPatch(patch);
        blockPath.applyPatch(patch);
        for (int i = 0; i < MAX_VOICES; ++i) {
            samplePath.updateCache();
            blockPath.updateCache();
        }

        samplePath.noteOn(60, 112);
        samplePath.noteOn(67, 96);
        blockPath.noteOn(60, 112);
        blockPath.noteOn(67, 96);
        samplePath.processCC(0, 1, 48);
        blockPath.processCC(0, 1, 48);

        for (unsigned block = 0; block < sizeof(lengths)/sizeof(lengths[0]); ++block) {
            if (block == 2) {
                samplePath.noteOff(60);
                blockPath.noteOff(60);
            } else if (block == 4) {
                samplePath.noteOn(72, 104);
                blockPath.noteOn(72, 104);
            }

            const uint32_t count = lengths[block];
            float reference[96] = {};
            float left[96] = {};
            float right[96] = {};
            updateReferenceLFO(samplePath);
            for (uint32_t i = 0; i < count; ++i)
                reference[i] = samplePath.process();

            blockPath.renderAudioBlock(left, right, count);
            for (uint32_t i = 0; i < count; ++i) {
                assert(std::memcmp(&reference[i], &left[i],
                                   sizeof(float)) == 0);
                assert(std::memcmp(&left[i], &right[i],
                                   sizeof(float)) == 0);
            }
        }
    }
    return 0;
}
