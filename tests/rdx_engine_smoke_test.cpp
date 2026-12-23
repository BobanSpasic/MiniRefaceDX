#include "../src/engine/rdx/RDX_Synth.h"

#include <assert.h>
#include <cmath>

int main() {
    RDX_Synth synth;
    synth.init();

    RDX_Patch patch = synth.DigiChordPatch();
    synth.applyPatch(patch);
    synth.noteOn(60, 100);

    for (int i = 0; i < 512; ++i) {
        const float sample = synth.process();
        assert(std::isfinite(sample));
    }

    synth.noteOff(60);
    for (int i = 0; i < 512; ++i) {
        const float sample = synth.process();
        assert(std::isfinite(sample));
    }
    return 0;
}
