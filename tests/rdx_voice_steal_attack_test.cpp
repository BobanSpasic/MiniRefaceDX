#include "../src/engine/rdx/RDX_Voice.h"
#include <cassert>
#include <cstdint>

int main() {
    SynthState& state = RDX_State::getState();
    RDX_Patch& patch = state.workingPatch;
    patch = RDX_Patch{};
    patch.common.transpose = 64;
    patch.common.algorithm = 0;
    patch.common.monoPoly = RDX_MODE_POLY;
    patch.common.lfoWave = 0;
    patch.common.lfoSpeed = 0;
    for (int op = 0; op < 4; ++op) {
        patch.ops[op].enable = 1;
        patch.ops[op].outLevel = 100;
        patch.ops[op].freqMode = RDX_FREQ_RATIO;
        patch.ops[op].freqCoarse = 1;
        patch.ops[op].freqDetune = 64;
        patch.ops[op].egRate[0] = 127;
        patch.ops[op].egRate[1] = 80;
        patch.ops[op].egRate[2] = 80;
        patch.ops[op].egRate[3] = 80;
        patch.ops[op].egLevel[0] = 127;
        patch.ops[op].egLevel[1] = 100;
        patch.ops[op].egLevel[2] = 80;
    }
    for (int op = 0; op < 4; ++op) {
        state.controls.freqCoef[op] = 1.0f;
        state.controls.detuneCoef[op] = 1.0f;
    }
    RDX_Voice voice;
    voice.init();
    voice.cacheParams();
    voice.noteOn(60, 100);
    assert(voice.isActive());
    assert(voice.isAttacking());
    const float attackScore = voice.calcScore();
    assert(attackScore >= 1000000.0f);

    // Once the carrier attack is no longer in ATTACK, the large protection
    // bonus disappears and ordinary amplitude/velocity scoring takes over.
    for (int i = 0; i < 200000 && voice.isAttacking(); ++i) voice.step();
    assert(!voice.isAttacking());
    const float settledScore = voice.calcScore();
    assert(settledScore < 1000000.0f);

    // An inaudible carrier (zero output level) must not receive attack priority.
    patch.ops[0].outLevel = 0;
    voice.cacheParams();
    voice.noteOn(62, 100);
    assert(!voice.isAttacking());
    assert(voice.calcScore() < 1000000.0f);
    return 0;
}
