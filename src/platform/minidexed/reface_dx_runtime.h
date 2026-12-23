/*
 * Complete portable MiniRefaceDX runtime composition.
 *
 * The Circle application supplies a SysExOutput implementation and calls
 * renderStereo/renderMono from its audio task. The class owns engine, MIDI
 * adapter and SD-backed program store in a single-instance lifetime.
 */
#ifndef MINIREFACEDX_MINIDEXED_RUNTIME_H
#define MINIREFACEDX_MINIDEXED_RUNTIME_H

#include "reface_dx_audio_adapter.h"
#include "reface_dx_file_store.h"

namespace minirefacedx {
namespace platform {
namespace minidexed {

class RefaceDxRuntime {
public:
    explicit RefaceDxRuntime(reface_dx::SysExOutput& output,
                             const char* voiceDirectory = "/reface/voice")
        : engine_(), audio_(engine_), store_(voiceDirectory),
          midi_(engine_, output, &store_), currentProgram_(0),
          initialized_(false), storageReady_(false) {}

    bool initialize() {
        reface_dx::VoiceData voice;
        if (store_.loadProgram(0, 0, voice)) {
            storageReady_ = true;
        } else {
            makeDefaultVoice(voice);
            storageReady_ = store_.saveProgram(0, 0, voice);
        }
        if (engine_.loadVoice(voice) != rdx::EngineStatus::Ok)
            return false;
        currentProgram_ = 0;
        initialized_ = true;
        return true;
    }

    rdx::EngineStatus renderStereo(float* interleaved, uint32_t frames,
                                   float masterGain = 1.0f) {
        if (!initialized_) return rdx::EngineStatus::NotReady;
        return audio_.renderStereo(interleaved, frames, masterGain);
    }

    rdx::EngineStatus renderMono(float* mono, uint32_t frames,
                                float masterGain = 1.0f) {
        if (!initialized_) return rdx::EngineStatus::NotReady;
        return audio_.renderMono(mono, frames, masterGain);
    }

    reface_dx::MidiAdapterStatus onMidiMessage(uint8_t status,
                                                uint8_t data1,
                                                uint8_t data2 = 0) {
        if (!initialized_) return reface_dx::MidiAdapterStatus::EngineFailure;
        const reface_dx::MidiAdapterStatus result =
            midi_.onMidiMessage(status, data1, data2);
        if ((status & 0xF0) == 0xC0 &&
            result == reface_dx::MidiAdapterStatus::ProgramLoaded &&
            data1 <= 31)
            currentProgram_ = data1;
        return result;
    }

    void setClockMs(uint32_t nowMs) { midi_.setClockMs(nowMs); }
    bool pollActiveSensing(uint32_t nowMs) { return midi_.pollActiveSensing(nowMs); }
    void feedMidiByte(uint8_t byte) { midi_.feedMidiByte(byte); }
    void feedMidiBytes(const uint8_t* bytes, size_t length) {
        midi_.feedMidiBytes(bytes, length);
    }

    void setReceiveChannel(uint8_t channel) { midi_.setReceiveChannel(channel); }

    bool selectProgram(uint8_t program) {
        if (!initialized_ || program > 31) return false;
        reface_dx::VoiceData voice;
        if (!store_.loadProgram(program / 8, program % 8, voice))
            return false;
        if (engine_.loadVoice(voice) != rdx::EngineStatus::Ok)
            return false;
        currentProgram_ = program;
        return true;
    }

    bool saveCurrentProgram() {
        if (!initialized_) return false;
        const reface_dx::MidiAdapterStatus status =
            midi_.saveCurrentProgram(currentProgram_);
        if (status == reface_dx::MidiAdapterStatus::Ok) storageReady_ = true;
        return status == reface_dx::MidiAdapterStatus::Ok;
    }

    bool saveProgram(uint8_t program) {
        if (!initialized_ || program > 31) return false;
        reface_dx::VoiceData voice;
        if (engine_.copyVoice(voice) != rdx::EngineStatus::Ok)
            return false;
        if (!store_.saveProgram(program / 8, program % 8, voice))
            return false;
        currentProgram_ = program;
        storageReady_ = true;
        return true;
    }

    bool copyCurrentVoice(reface_dx::VoiceData& destination) const {
        return initialized_ &&
            engine_.copyVoice(destination) == rdx::EngineStatus::Ok;
    }

    uint8_t currentProgram() const { return currentProgram_; }
    bool storageReady() const { return storageReady_; }
    bool isInitialized() const { return initialized_; }
    rdx::RefaceDxEngine& engine() { return engine_; }

    static void makeDefaultVoice(reface_dx::VoiceData& voice) {
        voice = reface_dx::VoiceData{};
        const char name[10] = {'M','I','N','I','R','E','F','A','C','E'};
        for (size_t i = 0; i < 10; ++i)
            voice.common[i] = static_cast<uint8_t>(name[i]);
        voice.common[0x0C] = 0x40;
        voice.common[0x0D] = 0;
        voice.common[0x0E] = 0;
        voice.common[0x0F] = 0x40;
        voice.common[0x10] = 0;
        voice.common[0x11] = 0;
        voice.common[0x12] = 64;
        for (size_t i = 0x19; i <= 0x1C; ++i) voice.common[i] = 0x40;
        for (size_t op = 0; op < 4; ++op) {
            uint8_t* p = voice.operators[op];
            p[0x00] = 1;
            p[0x01] = 127; p[0x02] = 96; p[0x03] = 96; p[0x04] = 96;
            p[0x05] = 127; p[0x06] = 100; p[0x07] = 80; p[0x08] = 0;
            p[0x0F] = 1;
            p[0x10] = 1;
            p[0x12] = 90;
            p[0x16] = 1;
            p[0x18] = 64;
        }
    }

private:
    rdx::RefaceDxEngine engine_;
    RefaceDxAudioAdapter audio_;
    RefaceDxFileProgramStore store_;
    reface_dx::RefaceDxMidiAdapter midi_;
    uint8_t currentProgram_;
    bool initialized_;
    bool storageReady_;
};

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
