/*
 * MiniRefaceDX - synchronized single-instance synthesis facade.
 *
 * The imported RDX core uses global singleton state. This facade serializes
 * control/patch access against audio rendering. Circle MIDI callbacks should
 * enqueue through RefaceDxCircleBridge; do not call engine methods from an ISR.
 */
#ifndef MINIREFACEDX_RDX_ENGINE_ADAPTER_H
#define MINIREFACEDX_RDX_ENGINE_ADAPTER_H

#include "RDX_Synth.h"
#include "DX_FXHost.h"
#include "rdx_output_stage.h"
#include "rdx_voice_adapter.h"
#include "../../voice/reface_dx_parameters.h"

#include <atomic>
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
private:
    class StateGuard {
    public:
        explicit StateGuard(std::atomic_flag& flag) : flag_(flag) {
            while (flag_.test_and_set(std::memory_order_acquire)) {}
        }
        ~StateGuard() { flag_.clear(std::memory_order_release); }
    private:
        std::atomic_flag& flag_;
    };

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

        StateGuard guard(stateLock_);
        synth_.applyPatch(patch);
        effects_.reset();
        outputStage_.reset();
        voice_ = voice;
        for (int i = 0; i < MAX_VOICES; ++i) synth_.updateCache();
        synth_.calcOutputGain();
        ready_.store(true, std::memory_order_release);
        return EngineStatus::Ok;
    }

    EngineStatus applyParameterChange(const reface_dx::Address& address,
                                       const uint8_t* data, size_t length) {
        StateGuard guard(stateLock_);
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        return applyParameterChangeUnlocked(address, data, length);
    }

    EngineStatus copyVoice(reface_dx::VoiceData& destination) const {
        StateGuard guard(stateLock_);
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        destination = voice_;
        return EngineStatus::Ok;
    }

    void setReceiveChannel(uint8_t channel) {
        if (channel <= 16) receiveChannel_.store(channel, std::memory_order_release);
    }

    uint8_t receiveChannel() const {
        return receiveChannel_.load(std::memory_order_acquire);
    }

    EngineStatus noteOn(uint8_t channel, uint8_t note, uint8_t velocity) {
        if (channel > 15 || note > 127 || velocity > 127)
            return EngineStatus::InvalidArgument;
        StateGuard guard(stateLock_);
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        const uint8_t receive = receiveChannel_.load(std::memory_order_acquire);
        if (receive != 16 && channel != receive) return EngineStatus::Ok;
        if (velocity == 0) synth_.noteOff(note);
        else synth_.noteOn(note, velocity);
        return EngineStatus::Ok;
    }

    EngineStatus noteOn(uint8_t note, uint8_t velocity) {
        const uint8_t receive = receiveChannel();
        return noteOn(receive == 16 ? 0 : receive, note, velocity);
    }

    EngineStatus noteOff(uint8_t channel, uint8_t note) {
        if (channel > 15 || note > 127) return EngineStatus::InvalidArgument;
        StateGuard guard(stateLock_);
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        const uint8_t receive = receiveChannel_.load(std::memory_order_acquire);
        if (receive != 16 && channel != receive) return EngineStatus::Ok;
        synth_.noteOff(note);
        return EngineStatus::Ok;
    }

    EngineStatus noteOff(uint8_t note) {
        const uint8_t receive = receiveChannel();
        return noteOff(receive == 16 ? 0 : receive, note);
    }

    EngineStatus pitchBend(uint8_t channel, int16_t signedValue) {
        if (channel > 15 || signedValue < -8192 || signedValue > 8191)
            return EngineStatus::InvalidArgument;
        StateGuard guard(stateLock_);
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        const uint8_t receive = receiveChannel_.load(std::memory_order_acquire);
        if (receive != 16 && channel != receive) return EngineStatus::Ok;
        synth_.updatePB(channel, signedValue);
        return EngineStatus::Ok;
    }

    EngineStatus allSoundOff(uint8_t channel) {
        if (channel > 15) return EngineStatus::InvalidArgument;
        StateGuard guard(stateLock_);
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        const uint8_t receive = receiveChannel_.load(std::memory_order_acquire);
        if (receive != 16 && channel != receive) return EngineStatus::Ok;
        synth_.processCC(channel, 120, 0);
        effects_.reset();
        outputStage_.reset();
        return EngineStatus::Ok;
    }

    EngineStatus allNotesOff(uint8_t channel) {
        if (channel > 15) return EngineStatus::InvalidArgument;
        StateGuard guard(stateLock_);
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        const uint8_t receive = receiveChannel_.load(std::memory_order_acquire);
        if (receive != 16 && channel != receive) return EngineStatus::Ok;
        synth_.processCC(channel, 123, 0);
        return EngineStatus::Ok;
    }

    EngineStatus resetAllControllers(uint8_t channel) {
        if (channel > 15) return EngineStatus::InvalidArgument;
        StateGuard guard(stateLock_);
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        const uint8_t receive = receiveChannel_.load(std::memory_order_acquire);
        if (receive != 16 && channel != receive) return EngineStatus::Ok;
        synth_.updatePB(channel, 0);
        synth_.processCC(channel, 1, 0);
        synth_.processCC(channel, 11, 127);
        synth_.processCC(channel, 64, 0);
        return EngineStatus::Ok;
    }

    EngineStatus controlChange(uint8_t channel, uint8_t controller,
                               uint8_t value) {
        if (channel > 15 || controller > 127 || value > 127)
            return EngineStatus::InvalidArgument;
        reface_dx::Address address = {0, 0, 0};
        uint8_t parameterValue = 0;
        const reface_dx::ControlChangeMapStatus mapped =
            reface_dx::mapRefaceDxControlChange(controller, value,
                                                address, parameterValue);
        if (mapped == reface_dx::ControlChangeMapStatus::InvalidValue)
            return EngineStatus::InvalidParameter;

        StateGuard guard(stateLock_);
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        const uint8_t receive = receiveChannel_.load(std::memory_order_acquire);
        if (receive != 16 && channel != receive) return EngineStatus::Ok;
        if (mapped == reface_dx::ControlChangeMapStatus::Mapped)
            return applyParameterChangeUnlocked(address, &parameterValue, 1);
        synth_.processCC(channel, controller, value);
        return EngineStatus::Ok;
    }

    EngineStatus render(float* left, float* right, uint32_t frames) {
        if ((left == 0 || right == 0) && frames != 0)
            return EngineStatus::InvalidArgument;
        if (!ready_.load(std::memory_order_acquire))
            return EngineStatus::NotReady;
        if (frames % DMA_BUFFER_LEN != 0)
            return EngineStatus::InvalidArgument;
        for (uint32_t offset = 0; offset < frames; offset += DMA_BUFFER_LEN) {
            StateGuard guard(stateLock_);
            if (!ready_.load(std::memory_order_acquire))
                return EngineStatus::NotReady;
            synth_.renderAudioBlock(left + offset, right + offset, DMA_BUFFER_LEN);
            effects_.process(left + offset, right + offset, DMA_BUFFER_LEN);
            outputStage_.process(left + offset, right + offset, DMA_BUFFER_LEN);
        }
        return EngineStatus::Ok;
    }

    bool isReady() const { return ready_.load(std::memory_order_acquire); }

private:
    EngineStatus applyParameterChangeUnlocked(const reface_dx::Address& address,
                                               const uint8_t* data,
                                               size_t length) {
        reface_dx::VoiceData candidate = voice_;
        if (reface_dx::applyVoiceParameterChange(candidate, address, data, length)
                != reface_dx::ParameterStatus::Ok)
            return EngineStatus::InvalidParameter;

        RDX_Patch patch{};
        if (decodeVoiceData(candidate, patch) != VoiceAdapterStatus::Ok)
            return EngineStatus::InvalidVoiceData;
        voice_ = candidate;
        synth_.currentPatch() = patch;
        synth_.derive();
        for (int i = 0; i < MAX_VOICES; ++i) synth_.updateCache();
        synth_.calcOutputGain();
        return EngineStatus::Ok;
    }

    RDX_Synth synth_;
    DX_FXHost effects_;
    RdxOutputStage outputStage_;
    reface_dx::VoiceData voice_{};
    std::atomic<bool> ready_;
    std::atomic<uint8_t> receiveChannel_;
    mutable std::atomic_flag stateLock_ = ATOMIC_FLAG_INIT;
};

} // namespace rdx
} // namespace minirefacedx

#endif
