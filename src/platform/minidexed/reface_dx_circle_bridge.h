/*
 * Thin application-facing bridge for MiniDexed/Circle callback integration.
 * No Circle headers are required by this class.
 */
#ifndef MINIREFACEDX_CIRCLE_BRIDGE_H
#define MINIREFACEDX_CIRCLE_BRIDGE_H

#include "reface_dx_runtime.h"
#include "reface_dx_callback_output.h"

namespace minirefacedx {
namespace platform {
namespace minidexed {

class RefaceDxCircleBridge {
public:
    explicit RefaceDxCircleBridge(SysExWriteCallback writeCallback,
                                  const char* voiceDirectory = "/reface/voice")
        : output_(writeCallback), runtime_(output_, voiceDirectory) {}

    bool initialize() { return runtime_.initialize(); }

    void setMidiOutputDestination(void* device, unsigned cable) {
        output_.setDestination(device, cable);
    }

    reface_dx::MidiAdapterStatus onMidiMessage(uint8_t status,
                                                uint8_t data1,
                                                uint8_t data2,
                                                uint32_t nowMs) {
        runtime_.setClockMs(nowMs);
        return runtime_.onMidiMessage(status, data1, data2);
    }

    void onSysExBytes(const uint8_t* bytes, size_t length, void* device,
                      unsigned cable, uint32_t nowMs) {
        if (bytes == 0 && length != 0) return;
        output_.setDestination(device, cable);
        runtime_.setClockMs(nowMs);
        runtime_.feedMidiBytes(bytes, length);
    }

    void onRealtimeByte(uint8_t byte, uint32_t nowMs) {
        runtime_.setClockMs(nowMs);
        runtime_.feedMidiByte(byte);
    }

    bool processMidiTimeouts(uint32_t nowMs) {
        return runtime_.pollActiveSensing(nowMs);
    }

    rdx::EngineStatus renderStereo(float* interleaved, uint32_t frames,
                                   float masterGain = 1.0f) {
        return runtime_.renderStereo(interleaved, frames, masterGain);
    }

    rdx::EngineStatus renderMono(float* mono, uint32_t frames,
                                float masterGain = 1.0f) {
        return runtime_.renderMono(mono, frames, masterGain);
    }

    RefaceDxRuntime& runtime() { return runtime_; }

private:
    CallbackSysExOutput output_;
    RefaceDxRuntime runtime_;
};

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
