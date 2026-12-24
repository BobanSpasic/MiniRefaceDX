#include "../src/engine/rdx/RDX_Synth.h"

#include <cassert>
#include <cmath>

int main() {
    RDX_Synth synth;
    synth.init();

    RDX_Patch patch = synth.DigiChordPatch();
    patch.common.monoPoly = RDX_MODE_POLY;
    patch.common.algorithm = 11; // all four operators are carriers
    patch.common.lfoWave = static_cast<uint8_t>(RDX_LFO::Waveform::TRIANGLE);
    patch.common.lfoSpeed = 0;
    patch.common.lfoDelay = 0;

    // Isolate operator 0. A negative triangle LFO plus full mod wheel drives
    // its raw AMD expression below zero; Yamaha's output modulation is clamped.
    for (unsigned op = 0; op < 4; ++op) {
        patch.ops[op].enable = (op == 0) ? 1 : 0;
        patch.ops[op].lfoAMD = (op == 0) ? 127 : 0;
    }
    patch.ops[0].outLevel = 127;
    patch.ops[0].egRate[0] = 127;
    patch.ops[0].egRate[1] = 127;
    patch.ops[0].egRate[2] = 127;
    patch.ops[0].egRate[3] = 127;
    patch.ops[0].egLevel[0] = 127;
    patch.ops[0].egLevel[1] = 127;
    patch.ops[0].egLevel[2] = 127;
    patch.ops[0].egLevel[3] = 0;

    patch.ops[0].freqCoarse = 2;
    patch.ops[0].freqFine = 50;
    patch.ops[0].freqDetune = 70;
    synth.applyPatch(patch);
    const RDX_Controls& controls = RDX_State::getState().controls;
    assert(std::fabs(controls.freqCoef[0] - 2.5f) < 1.0e-6f);
    assert(std::fabs(controls.detuneCoef[0] -
                     powf(1.00033913f, 6.0f)) < 1.0e-6f);

    // Fixed-frequency mode derives its logarithmic coarse/fine coefficient.
    patch.ops[0].freqMode = RDX_FREQ_FIXED;
    patch.ops[0].freqCoarse = 24;
    patch.ops[0].freqFine = 50;
    synth.currentPatch() = patch;
    synth.derive();
    const float fixedExpected = powf(10.0f, 3.0f) *
                                powf(9.772f, 50.0f * 0.01010101f);
    assert(std::fabs(controls.freqCoef[0] - fixedExpected) <
           fixedExpected * 1.0e-6f);

    // Restore a ratio-mode note for the amplitude-modulation clamp check.
    patch.ops[0].freqMode = RDX_FREQ_RATIO;
    patch.ops[0].freqCoarse = 1;
    patch.ops[0].freqFine = 0;
    patch.ops[0].freqDetune = 64;
    synth.applyPatch(patch);
    for (int i = 0; i < MAX_VOICES; ++i)
        synth.updateCache();

    synth.noteOn(60, 127);
    synth.processCC(0, 1, 127); // full modulation wheel

    float left[64] = {};
    float right[64] = {};
    synth.renderAudioBlock(left, right, 64);

    // Correct clamping yields silence while the modulation expression is
    // negative. Ignoring fclamp's return value inverts the carrier instead.
    for (unsigned i = 0; i < 64; ++i) {
        assert(std::isfinite(left[i]));
        assert(std::isfinite(right[i]));
        assert(left[i] == 0.0f);
        assert(right[i] == 0.0f);
    }
    return 0;
}
