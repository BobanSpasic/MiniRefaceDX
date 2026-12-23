/*
 * MiniRefaceDX - single-instance synthesis facade for platform adapters.
 *
 * The imported RDX core currently uses the upstream singleton RDX_State.
 * Keep this facade single-instance until state ownership is refactored.
 */
#ifndef MINIREFACEDX_RDX_ENGINE_ADAPTER_H
#define MINIREFACEDX_RDX_ENGINE_ADAPTER_H

#include "RDX_Synth.h"
#include "DX_FXHost.h"
#include "rdx_voice_adapter.h"
#include "../../voice/reface_dx_parameters.h"

#include <cstdint>

namespace minirefacedx {
namespace rdx {

enum class EngineStatus {
    Ok,
    NotReady,
    InvalidArgument,
    InvalidVoiceData,
    InvalidParameter
};

class RefaceDxEngine {
public:
    RefaceDxEngine() : ready_(false), receiveChannel_(0) {
        synth_.init();
        effects_.init(static_cast<float>(SAMPLE_RATE));
    }

    EngineStatus loadVoice(const reface_dx::VoiceData& voice) {
        if (!reface_dx::validateVoiceData(voice))
            return EngineStatus::InvalidVoiceData;
        RDX_Patch patch{};
        if (decodeVoiceData(voice, patch) != VoiceAdapterStatus::Ok)
            return EngineStatus::InvalidVoiceData;

        synth_.applyPatch(patch);
        voice_ = voice;
        // The upstream engine refreshes one voice's cached operator parameters
        // per call. Refresh all voices before allowing note allocation.
        for (int i = 0; i < MAX_VOICES; ++i) synth_.updateCache();
        ready_ = true;
        return EngineStatus::Ok;
    }

    EngineStatus applyParameterChange(const reface_dx::Address& address,
                                       const uint8_t* data, size_t length) {
        if (!ready_) return EngineStatus::NotReady;
        reface_dx::VoiceData candidate = voice_;
        if (reface_dx::applyVoiceParameterChange(candidate, address, data, length)
                != reface_dx::ParameterStatus::Ok)
            return EngineStatus::InvalidParameter;

        RDX_Patch patch{};
        if (decodeVoiceData(candidate, patch) != VoiceAdapterStatus::Ok)
            return EngineStatus::InvalidVoiceData;
        voice_ = candidate;
        synth_.currentPatch() = patch;
        for (int i = 0; i < MAX_VOICES; ++i) synth_.updateCache();
        synth_.calcOutputGain();
        return EngineStatus::Ok;
    }

    EngineStatus copyVoice(reface_dx::VoiceData& destination) const {
        if (!ready_) return EngineStatus::NotReady;
        destination = voice_;
        return EngineStatus::Ok;
    }

    void setReceiveChannel(uint8_t channel) {
        if (channel <= 16) receiveChannel_ = channel;
    }

    EngineStatus noteOn(uint8_t channel, uint8_t note, uint8_t velocity) {
        if (!ready_) return EngineStatus::NotReady;
        if (channel > 15 || note > 127 || velocity > 127)
            return EngineStatus::InvalidArgument;
        if (receiveChannel_ != 16 && channel != receiveChannel_) return EngineStatus::Ok;
        if (velocity == 0) {
            synth_.noteOff(note);
            return EngineStatus::Ok;
        }
        synth_.noteOn(note, velocity);
        return EngineStatus::Ok;
    }

    EngineStatus noteOn(uint8_t note, uint8_t velocity) {
        return noteOn(receiveChannel_ == 16 ? 0 : receiveChannel_, note, velocity);
    }

    EngineStatus noteOff(uint8_t channel, uint8_t note) {
        if (!ready_) return EngineStatus::NotReady;
        if (channel > 15 || note > 127) return EngineStatus::InvalidArgument;
        if (receiveChannel_ != 16 && channel != receiveChannel_) return EngineStatus::Ok;
        synth_.noteOff(note);
        return EngineStatus::Ok;
    }

    EngineStatus noteOff(uint8_t note) {
        return noteOff(receiveChannel_ == 16 ? 0 : receiveChannel_, note);
    }

    EngineStatus pitchBend(uint8_t channel, int16_t signedValue) {
        if (!ready_) return EngineStatus::NotReady;
        if (channel > 15 || signedValue < -8192 || signedValue > 8191)
            return EngineStatus::InvalidArgument;
        if (receiveChannel_ != 16 && channel != receiveChannel_) return EngineStatus::Ok;
        synth_.updatePB(channel, signedValue);
        return EngineStatus::Ok;
    }

    EngineStatus allSoundOff(uint8_t channel) {
        if (!ready_) return EngineStatus::NotReady;
        if (channel > 15) return EngineStatus::InvalidArgument;
        if (receiveChannel_ != 16 && channel != receiveChannel_) return EngineStatus::Ok;
        synth_.processCC(channel, 120, 0);
        return EngineStatus::Ok;
    }

    EngineStatus allNotesOff(uint8_t channel) {
        if (!ready_) return EngineStatus::NotReady;
        if (channel > 15) return EngineStatus::InvalidArgument;
        if (receiveChannel_ != 16 && channel != receiveChannel_) return EngineStatus::Ok;
        synth_.processCC(channel, 123, 0);
        return EngineStatus::Ok;
    }

    EngineStatus resetAllControllers(uint8_t channel) {
        if (!ready_) return EngineStatus::NotReady;
        if (channel > 15) return EngineStatus::InvalidArgument;
        if (receiveChannel_ != 16 && channel != receiveChannel_) return EngineStatus::Ok;
        synth_.updatePB(channel, 0);
        synth_.processCC(channel, 1, 0);
        synth_.processCC(channel, 11, 127);
        synth_.processCC(channel, 64, 0);
        return EngineStatus::Ok;
    }

    EngineStatus controlChange(uint8_t channel, uint8_t controller,
                               uint8_t value) {
        if (!ready_) return EngineStatus::NotReady;
        if (channel > 15 || controller > 127 || value > 127)
            return EngineStatus::InvalidArgument;
        if (receiveChannel_ != 16 && channel != receiveChannel_) return EngineStatus::Ok;
        reface_dx::Address address = {0, 0, 0};
        uint8_t parameterValue = 0;
        const reface_dx::ControlChangeMapStatus mapped =
            reface_dx::mapRefaceDxControlChange(controller, value,
                                                address, parameterValue);
        if (mapped == reface_dx::ControlChangeMapStatus::InvalidValue)
            return EngineStatus::InvalidParameter;
        if (mapped == reface_dx::ControlChangeMapStatus::Mapped)
            return applyParameterChange(address, &parameterValue, 1);
        synth_.processCC(channel, controller, value);
        return EngineStatus::Ok;
    }

    EngineStatus render(float* left, float* right, uint32_t frames) {
        if (!ready_) return EngineStatus::NotReady;
        if ((left == 0 || right == 0) && frames != 0)
            return EngineStatus::InvalidArgument;
        if (frames % DMA_BUFFER_LEN != 0) return EngineStatus::InvalidArgument;
        for (uint32_t offset = 0; offset < frames; offset += DMA_BUFFER_LEN)
            synth_.renderAudioBlock(left + offset, right + offset, DMA_BUFFER_LEN);
        for (uint32_t offset = 0; offset < frames; offset += DMA_BUFFER_LEN)
            effects_.process(left + offset, right + offset, DMA_BUFFER_LEN);
        return EngineStatus::Ok;
    }

    bool isReady() const { return ready_; }

private:
    RDX_Synth synth_;
    DX_FXHost effects_;
    reface_dx::VoiceData voice_{};
    bool ready_;
    uint8_t receiveChannel_;
};

} // namespace rdx
} // namespace minirefacedx

#endif
