#include "../src/engine/rdx/RDX_LFO.h"
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main() {
    float worstGap = 0.0f;
    int failures = 0;
    for (auto wave : {RDX_LFO::Waveform::SINE, RDX_LFO::Waveform::TRIANGLE}) {
        for (int delay : {1, 43, 100}) {
            for (int rate : {0, 73, 127}) {
                RDX_LFO lfo;
                lfo.init((uint8_t)rate, (uint8_t)delay, wave);
                float previousEnd = 0.0f;
                for (int block = 0; block < 10000; ++block) {
                    lfo.updateState();
                    const float start = lfo.getValue();
                    const float increment = lfo.getIncrement();
                    const float gap = std::fabs(start - previousEnd);
                    if (gap > worstGap) worstGap = gap;
                    if (gap > 1.0e-5f) ++failures;
                    previousEnd = start + increment * (float)DMA_BUFFER_LEN;
                    if (!std::isfinite(previousEnd) || std::fabs(previousEnd) > 1.00001f) ++failures;
                }
            }
        }
    }
    std::printf("LFO block-boundary continuity: max gap %.9f; violations %d\n", worstGap, failures);
    return failures != 0;
}
