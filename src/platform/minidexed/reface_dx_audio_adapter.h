/*
 * MiniDexed-facing audio buffer adapter.
 *
 * Produces interleaved stereo float samples from the portable engine. The
 * Circle sound-device layer remains responsible for PCM conversion and DMA.
 */
#ifndef MINIREFACEDX_MINIDEXED_AUDIO_ADAPTER_H
#define MINIREFACEDX_MINIDEXED_AUDIO_ADAPTER_H

#include "../../engine/rdx/rdx_engine_adapter.h"

#include <cstdint>

namespace minirefacedx {
namespace platform {
namespace minidexed {

class RefaceDxAudioAdapter {
public:
    explicit RefaceDxAudioAdapter(rdx::RefaceDxEngine& engine)
        : engine_(engine) {}

    rdx::EngineStatus renderStereo(float* interleaved,
                                   uint32_t frames,
                                   float masterGain = 1.0f) {
        if (interleaved == 0 && frames != 0)
            return rdx::EngineStatus::InvalidArgument;
        if (!(masterGain >= 0.0f && masterGain <= 1.0f))
            return rdx::EngineStatus::InvalidArgument;
        if (frames % DMA_BUFFER_LEN != 0)
            return rdx::EngineStatus::InvalidArgument;

        float left[DMA_BUFFER_LEN];
        float right[DMA_BUFFER_LEN];
        for (uint32_t offset = 0; offset < frames; offset += DMA_BUFFER_LEN) {
            const rdx::EngineStatus status =
                engine_.render(left, right, DMA_BUFFER_LEN);
            if (status != rdx::EngineStatus::Ok) return status;
            for (uint32_t i = 0; i < DMA_BUFFER_LEN; ++i) {
                interleaved[2 * (offset + i)] = left[i] * masterGain;
                interleaved[2 * (offset + i) + 1] = right[i] * masterGain;
            }
        }
        return rdx::EngineStatus::Ok;
    }

    rdx::EngineStatus renderMono(float* mono,
                                 uint32_t frames,
                                 float masterGain = 1.0f) {
        if (mono == 0 && frames != 0)
            return rdx::EngineStatus::InvalidArgument;
        if (!(masterGain >= 0.0f && masterGain <= 1.0f))
            return rdx::EngineStatus::InvalidArgument;
        if (frames % DMA_BUFFER_LEN != 0)
            return rdx::EngineStatus::InvalidArgument;

        float left[DMA_BUFFER_LEN];
        float right[DMA_BUFFER_LEN];
        for (uint32_t offset = 0; offset < frames; offset += DMA_BUFFER_LEN) {
            const rdx::EngineStatus status =
                engine_.render(left, right, DMA_BUFFER_LEN);
            if (status != rdx::EngineStatus::Ok) return status;
            for (uint32_t i = 0; i < DMA_BUFFER_LEN; ++i)
                mono[offset + i] = 0.5f * (left[i] + right[i]) * masterGain;
        }
        return rdx::EngineStatus::Ok;
    }

private:
    rdx::RefaceDxEngine& engine_;
};

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
