#include "../src/engine/rdx/rdx_engine_adapter.h"

#include <cassert>
#include <cmath>
#include <cstdint>

using namespace minirefacedx;

static RDX_Patch makeTestPatch() {
    RDX_Patch patch{};
    const char name[10] = {'H','O','S','T','T','E','S','T',' ',' '};
    for (size_t i = 0; i < 10; ++i)
        patch.common.voiceName[i] = static_cast<uint8_t>(name[i]);
    patch.common.transpose = 64;
    patch.common.pbRange = 64;
    for (size_t i = 0; i < 4; ++i) patch.common.pegLevel[i] = 64;
    patch.common.monoPoly = RDX_MODE_POLY;
    patch.common.algorithm = 0;
    patch.common.lfoWave = 0;
    patch.common.lfoSpeed = 0;
    patch.common.effects[0][0] = FX_DISTORTION;
    patch.common.effects[0][1] = 80;
    patch.common.effects[0][2] = 96;
    patch.common.effects[1][0] = FX_CHORUS;
    patch.common.effects[1][1] = 72;
    patch.common.effects[1][2] = 64;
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
    float left[192] = {};
    float right[192] = {};
    assert(engine.render(left, right, 192) == rdx::EngineStatus::Ok);
    bool audible = false;
    for (size_t i = 0; i < 192; ++i) {
        assert(std::isfinite(left[i]));
        assert(std::isfinite(right[i]));
        assert(left[i] == right[i]);
        if (std::fabs(left[i]) > 1.0e-7f) audible = true;
    }
    assert(audible);
    assert(engine.render(left, right, 63) == rdx::EngineStatus::InvalidArgument);

    // A live Reface DX parameter change updates the stored patch without
    // forcing note-off or rebuilding the active voice.
    const uint8_t newAlgorithm[] = {1};
    assert(engine.applyParameterChange({0x30,0x00,0x10},
                                       newAlgorithm, 1) == rdx::EngineStatus::Ok);
    const uint8_t badAlgorithm[] = {12};
    assert(engine.applyParameterChange({0x30,0x00,0x10},
                                       badAlgorithm, 1) == rdx::EngineStatus::InvalidParameter);
    reface_dx::VoiceData exported{};
    assert(engine.copyVoice(exported) == rdx::EngineStatus::Ok);
    assert(exported.common[0x10] == 1);
    const uint8_t reverbType[] = {FX_REVERB};
    assert(engine.applyParameterChange({0x30,0x00,0x1D},
                                       reverbType, 1) == rdx::EngineStatus::Ok);
    float fxLeft[192] = {};
    float fxRight[192] = {};
    assert(engine.render(fxLeft, fxRight, 192) == rdx::EngineStatus::Ok);
    for (size_t i = 0; i < 192; ++i) {
        assert(std::isfinite(fxLeft[i]));
        assert(std::isfinite(fxRight[i]));
    }

    // Yamaha MIDI Control Mode CCs map through the documented value ranges.
    engine.setReceiveChannel(2);
    assert(engine.controlChange(2, 80, 22) == rdx::EngineStatus::Ok);
    assert(engine.copyVoice(exported) == rdx::EngineStatus::Ok);
    assert(exported.common[0x10] == 2);
    assert(engine.controlChange(2, 87, 64) == rdx::EngineStatus::Ok);
    assert(engine.copyVoice(exported) == rdx::EngineStatus::Ok);
    assert(exported.operators[0][0x14] == 1);
    assert(engine.controlChange(2, 89, 32) == rdx::EngineStatus::InvalidParameter);

    // Exercise all twelve Reface DX algorithm selections through the render path.
    for (uint8_t algorithm = 0; algorithm < 12; ++algorithm) {
        assert(engine.applyParameterChange({0x30,0x00,0x10},
                                           &algorithm, 1) == rdx::EngineStatus::Ok);
        assert(engine.noteOn(60, 100) == rdx::EngineStatus::Ok);
        float algorithmLeft[192] = {};
        float algorithmRight[192] = {};
        assert(engine.render(algorithmLeft, algorithmRight, 192) == rdx::EngineStatus::Ok);
        bool algorithmAudible = false;
        for (size_t i = 0; i < 64; ++i) {
            assert(std::isfinite(algorithmLeft[i]));
            assert(std::isfinite(algorithmRight[i]));
            if (std::fabs(algorithmLeft[i]) > 1.0e-7f) algorithmAudible = true;
        }
        assert(algorithmAudible);
        assert(engine.noteOff(60) == rdx::EngineStatus::Ok);
    }

    // MIDI events on a non-selected receive channel are safely ignored.
    assert(engine.controlChange(0, 7, 0) == rdx::EngineStatus::Ok);
    assert(engine.controlChange(2, 7, 100) == rdx::EngineStatus::Ok);
    assert(engine.noteOff(60) == rdx::EngineStatus::Ok);
    assert(engine.noteOn(60, 0) == rdx::EngineStatus::Ok);
    assert(engine.controlChange(0, 7, 100) == rdx::EngineStatus::Ok);
    assert(engine.noteOn(128, 100) == rdx::EngineStatus::InvalidArgument);
    return 0;
}
