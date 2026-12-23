#include "../src/platform/minidexed/reface_dx_audio_adapter.h"

#include <cassert>
#include <cmath>
#include <cstdint>

using namespace minirefacedx;

static reface_dx::VoiceData makeVoice() {
    reface_dx::VoiceData voice{};
    const char name[10] = {'A','U','D','I','O',' ','T','E','S','T'};
    for (size_t i = 0; i < 10; ++i) voice.common[i] = static_cast<uint8_t>(name[i]);
    voice.common[0x0C] = 0x40;
    voice.common[0x0F] = 0x40;
    for (size_t i = 0x19; i <= 0x1C; ++i) voice.common[i] = 0x40;
    for (size_t op = 0; op < 4; ++op) {
        voice.operators[op][0] = 1;
        voice.operators[op][1] = 127;
        voice.operators[op][2] = 96;
        voice.operators[op][3] = 96;
        voice.operators[op][4] = 96;
        voice.operators[op][5] = 127;
        voice.operators[op][6] = 100;
        voice.operators[op][7] = 80;
        voice.operators[op][8] = 0;
        voice.operators[op][0x0F] = 1;
        voice.operators[op][0x10] = 1;
        voice.operators[op][0x16] = 1;
        voice.operators[op][0x12] = 100;
    }
    return voice;
}

int main() {
    rdx::RefaceDxEngine engine;
    assert(engine.loadVoice(makeVoice()) == rdx::EngineStatus::Ok);
    assert(engine.noteOn(60, 100) == rdx::EngineStatus::Ok);
    platform::minidexed::RefaceDxAudioAdapter audio(engine);

    float stereo[256] = {};
    assert(audio.renderStereo(stereo, 128, 0.5f) == rdx::EngineStatus::Ok);
    bool audible = false;
    for (size_t i = 0; i < 256; ++i) {
        assert(std::isfinite(stereo[i]));
        if (std::fabs(stereo[i]) > 1.0e-7f) audible = true;
    }
    assert(audible);

    float mono[64] = {};
    assert(audio.renderMono(mono, 64, 0.75f) == rdx::EngineStatus::Ok);
    for (size_t i = 0; i < 64; ++i) assert(std::isfinite(mono[i]));

    assert(audio.renderStereo(stereo, 63) == rdx::EngineStatus::InvalidArgument);
    assert(audio.renderMono(mono, 64, 1.5f) == rdx::EngineStatus::InvalidArgument);
    return 0;
}
