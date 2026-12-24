#include "../src/engine/rdx/RDX_Operator.h"
#include <cassert>
#include <cstdint>

int main() {
    SynthState& state = RDX_State::getState();
    RDX_Patch& patch = state.workingPatch;
    patch = RDX_Patch{};
    patch.common.monoPoly = RDX_MODE_MONO_LEGATO;
    patch.common.portaTime = 100;
    for (int op = 0; op < 4; ++op) {
        patch.ops[op].enable = 1;
        patch.ops[op].outLevel = 100;
        patch.ops[op].freqMode = RDX_FREQ_RATIO;
        patch.ops[op].freqCoarse = 1;
        patch.ops[op].freqDetune = 64;
        patch.ops[op].egRate[0] = 127;
        patch.ops[op].egRate[1] = 100;
        patch.ops[op].egRate[2] = 100;
        patch.ops[op].egRate[3] = 127;
        patch.ops[op].egLevel[0] = 127;
        patch.ops[op].egLevel[1] = 100;
        patch.ops[op].egLevel[2] = 90;
        patch.ops[op].egLevel[3] = 0;
        state.controls.freqCoef[op] = 1.0f;
        state.controls.detuneCoef[op] = 1.0f;
    }

    // Mono/portamento must not suppress note-off release.
    RDX_Envelope env;
    env.initAEG(patch.ops[0].egRate, patch.ops[0].egLevel);
    env.gate(true);
    for (int i = 0; i < 32; ++i) env.processAEG();
    env.gate(false);
    assert(env.getStage() == RDX_Envelope::Stage::RELEASE);
    for (int i = 0; i < 100000 && env.isActive(); ++i) env.processAEG();
    assert(!env.isActive());

    // Disabled operators still advance their envelopes and retire after release.
    patch.ops[0].enable = 0;
    RDX_Operator muted(0);
    muted.setParams(60, 100, 261.6256f);
    muted.gate(true);
    for (int i = 0; i < 32; ++i) assert(muted.compute(0.0f) == 0.0f);
    muted.gate(false);
    for (int i = 0; i < 100000 && muted.isActive(); ++i) assert(muted.compute(0.0f) == 0.0f);
    assert(!muted.isActive());
    return 0;
}
