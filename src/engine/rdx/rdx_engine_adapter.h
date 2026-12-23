/*
 * MiniRefaceDX - single-instance synthesis facade for platform adapters.
 *
 * The imported RDX core currently uses the upstream singleton RDX_State.
 * Keep this facade single-instance until state ownership is refactored.
 */
#ifndef MINIREFACEDX_RDX_ENGINE_ADAPTER_H
#define MINIREFACEDX_RDX_ENGINE_ADAPTER_H

#include "RDX_Synth.h"
#include "rdx_voice_adapter.h"

#include <cstdint>

namespace minirefacedx {
namespace rdx {

enum class EngineStatus {
    Ok,
    NotReady,
    InvalidArgument,
    InvalidVoiceData
};

class RefaceDxEngine {
public:
    RefaceDxEngine() : ready_(false) {
        synth_.init();
    }

    EngineStatus loadVoice(const reface_dx::VoiceData& voice) {
        RDX_Patch patch{};
        if (decodeVoiceData(voice, patch) != VoiceAdapterStatus::Ok)
            return EngineStatus::InvalidVoiceData;

        synth_.applyPatch(patch);
        // The upstream engine refreshes one voice's cached operator parameters
        // per call. Refresh all voices before allowing note allocation.
        for (int i = 0; i < MAX_VOICES; ++i) synth_.updateCache();
        ready_ = true;
        return EngineStatus::Ok;
    }

    EngineStatus noteOn(uint8_t note, uint8_t velocity) {
        if (!ready_) return EngineStatus::NotReady;
        if (note > 127 || velocity > 127) return EngineStatus::InvalidArgument;
        if (velocity == 0) {
            synth_.noteOff(note);
            return EngineStatus::Ok;
        }
        synth_.noteOn(note, velocity);
        return EngineStatus::Ok;
    }

    EngineStatus noteOff(uint8_t note) {
        if (!ready_) return EngineStatus::NotReady;
        if (note > 127) return EngineStatus::InvalidArgument;
        synth_.noteOff(note);
        return EngineStatus::Ok;
    }

    EngineStatus controlChange(uint8_t channel, uint8_t controller,
                               uint8_t value) {
        if (!ready_) return EngineStatus::NotReady;
        if (channel > 15 || controller > 127 || value > 127)
            return EngineStatus::InvalidArgument;
        synth_.processCC(channel, controller, value);
        return EngineStatus::Ok;
    }

    EngineStatus render(float* left, float* right, uint32_t frames) {
        if (!ready_) return EngineStatus::NotReady;
        if ((left == 0 || right == 0) && frames != 0)
            return EngineStatus::InvalidArgument;
        if (frames != 0) synth_.renderAudioBlock(left, right, frames);
        return EngineStatus::Ok;
    }

    bool isReady() const { return ready_; }

private:
    RDX_Synth synth_;
    bool ready_;
};

} // namespace rdx
} // namespace minirefacedx

#endif
