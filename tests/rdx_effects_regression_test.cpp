#include "../src/engine/rdx/DX_FXHost.h"

#include <cassert>
#include <cmath>
#include <cstdint>

int main() {
    static DX_FXHost host;
    RDX_Common& common = RDX_State::getState().workingPatch.common;
    const uint8_t values[] = {0, 64, 127};

    for (uint8_t slot = 0; slot < FX_SLOTS; ++slot) {
        for (uint8_t effect = 0; effect < FX_COUNT; ++effect) {
            for (unsigned p1 = 0; p1 < 3; ++p1) {
                for (unsigned p2 = 0; p2 < 3; ++p2) {
                    common.effects[0][0] = FX_THRU;
                    common.effects[1][0] = FX_THRU;
                    common.effects[slot][0] = effect;
                    common.effects[slot][1] = values[p1];
                    common.effects[slot][2] = values[p2];

                    host.init(44100.0f);
                    host.reset();

                    for (unsigned block = 0; block < 8; ++block) {
                        float left[DMA_BUFFER_LEN];
                        float right[DMA_BUFFER_LEN];
                        for (unsigned i = 0; i < DMA_BUFFER_LEN; ++i) {
                            const float t = static_cast<float>(
                                block * DMA_BUFFER_LEN + i);
                            const float signal = 0.08f *
                                std::sin(6.28318530718f * 440.0f *
                                         t / 44100.0f);
                            const float impulse =
                                (block == 0 && i == 0) ? 0.25f : 0.0f;
                            left[i] = signal + impulse;
                            right[i] = signal + impulse;
                        }

                        host.process(left, right, DMA_BUFFER_LEN);
                        for (unsigned i = 0; i < DMA_BUFFER_LEN; ++i) {
                            assert(std::isfinite(left[i]));
                            assert(std::isfinite(right[i]));
                            // Effects may exceed nominal unity internally,
                            // but runaway/non-finite output is never valid.
                            assert(std::fabs(left[i]) < 32.0f);
                            assert(std::fabs(right[i]) < 32.0f);
                        }
                    }
                }
            }
        }
    }
    return 0;
}
