#include "../src/engine/rdx/rdx_engine_adapter.h"

#include <cassert>
#include <cmath>
#include <cstdint>

using namespace minirefacedx;

static RDX_Patch makeTestPatch() {
    RDX_Patch patch{};
    patch.common.transpose = 64;
    patch.common.monoPoly = RDX_MODE_POLY;
    patch.common.algorithm = 0;
    patch.common.lfoWave = 0;
    patch.common.lfoSpeed = 0;
    for (size_t op = 0; op < 4; ++op) {
        patch.ops[op].enable = 1;
        patch.ops[op].egRate[0] = 127;
        patch.ops[op].egRate[1] = 96;
        patch.ops[op].egRate[2] = 96;
        patch.ops[op].egRate[3] = 96;
        patch.ops[op].egLevel[0] = 127;
        patch.ops[op].egLevel[1] = 100;
        patch.ops[op].egLevel[2] = 80;
        patch.ops[op].egLevel[3] = 0;
        patch.ops[op].outLevel = 100;
        patch.ops[op].freqMode = RDX_FREQ_RATIO;
        patch.ops[op].freqCoarse = 1;
    }
    return patch;
}

int main() {
    rdx::RefaceDxEngine engine;
    assert(!engine.isReady());
    assert(engine.noteOn(60, 100) == rdx::EngineStatus::NotReady);

    reface_dx::VoiceData voice{};
    const RDX_Patch patch = makeTestPatch();
    assert(rdx::encodeVoiceData(patch, voice) == rdx::VoiceAdapterStatus::Ok);
    assert(engine.loadVoice(voice) == rdx::EngineStatus::Ok);
    assert(engine.isReady());

    assert(engine.noteOn(60, 100) == rdx::EngineStatus::Ok);
    float left[128] = {};
    float right[128] = {};
    assert(engine.render(left, right, 128) == rdx::EngineStatus::Ok);
    for (size_t i = 0; i < 128; ++i) {
        assert(std::isfinite(left[i]));
        assert(std::isfinite(right[i]));
        assert(left[i] == right[i]);
    }
    assert(engine.noteOff(60) == rdx::EngineStatus::Ok);
    assert(engine.noteOn(60, 0) == rdx::EngineStatus::Ok);
    assert(engine.controlChange(0, 7, 100) == rdx::EngineStatus::Ok);
    assert(engine.noteOn(128, 100) == rdx::EngineStatus::InvalidArgument);
    return 0;
}
