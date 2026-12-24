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
#include "reface_dx_system_store.h"

#include <cstdio>

namespace minirefacedx {
namespace platform {
namespace minidexed {

class RefaceDxRuntime {
public:
    explicit RefaceDxRuntime(reface_dx::SysExOutput& output,
                             const char* voiceDirectory = "/reface/voice")
        : engine_(), audio_(engine_), store_(voiceDirectory),
          systemStore_(voiceDirectory), midi_(engine_, output, &store_),
          currentProgram_(0), initialized_(false),
          voiceStorageReady_(false), systemStorageReady_(false) {}

    bool initialize() {
        reface_dx::VoiceData voice;
        if (store_.loadProgram(0, 0, voice)) {
            voiceStorageReady_ = true;
        } else {
            makeDefaultVoice(voice);
            voiceStorageReady_ = store_.saveProgram(0, 0, voice);
        }
        if (engine_.loadVoice(voice) != rdx::EngineStatus::Ok)
            return false;

        reface_dx::SystemData system;
        if (!systemStore_.load(system)) {
            reface_dx::makeDefaultSystemData(system);
            systemStorageReady_ = systemStore_.save(system);
        } else {
            systemStorageReady_ = true;
        }
        uint8_t systemDump[13 + reface_dx::kSystemDataSize];
        size_t systemDumpLength = 0;
        if (reface_dx::buildBulkDump(0, reface_dx::kSystemCommonAddress,
                system.bytes, reface_dx::kSystemDataSize, systemDump,
                sizeof(systemDump), systemDumpLength) != reface_dx::Status::Ok)
            return false;
        midi_.feedMidiBytes(systemDump, systemDumpLength);
        if (midi_.lastSysExStatus() != reface_dx::SysExHandlerStatus::SystemDataLoaded)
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

    bool setReceiveChannel(uint8_t channel) {
        if (!initialized_ || channel > 16) return false;
        const uint8_t value = channel;
        uint8_t message[16];
        size_t length = 0;
        if (reface_dx::buildParameterChange(0, {0x00,0x00,0x01},
                &value, 1, message, sizeof(message), length) != reface_dx::Status::Ok)
            return false;
        midi_.feedMidiBytes(message, length);
        return midi_.lastSysExStatus() == reface_dx::SysExHandlerStatus::ParameterApplied;
    }

    bool setMidiControlEnabled(bool enabled) {
        if (!initialized_) return false;
        const uint8_t value = enabled ? 1 : 0;
        uint8_t message[16];
        size_t length = 0;
        if (reface_dx::buildParameterChange(0, {0x00,0x00,0x0E},
                &value, 1, message, sizeof(message), length) != reface_dx::Status::Ok)
            return false;
        midi_.feedMidiBytes(message, length);
        return midi_.lastSysExStatus() == reface_dx::SysExHandlerStatus::ParameterApplied;
    }

    bool setSystemParameter(const reface_dx::Address& address,
                            const uint8_t* data, size_t dataLength) {
        if (!initialized_ || data == 0 || dataLength == 0) return false;
        uint8_t message[32];
        size_t length = 0;
        if (reface_dx::buildParameterChange(0, address, data, dataLength,
                message, sizeof(message), length) != reface_dx::Status::Ok)
            return false;
        midi_.feedMidiBytes(message, length);
        return midi_.lastSysExStatus() == reface_dx::SysExHandlerStatus::ParameterApplied;
    }

    rdx::EngineStatus setVoiceParameter(const reface_dx::Address& address,
                                        const uint8_t* data, size_t dataLength) {
        if (!initialized_) return rdx::EngineStatus::NotReady;
        return engine_.applyParameterChange(address, data, dataLength);
    }

    bool copySystemSettings(reface_dx::SystemData& destination) const {
        return initialized_ && midi_.copySystemData(destination);
    }

    bool saveSystemSettings() {
        if (!initialized_) return false;
        reface_dx::SystemData system;
        if (!midi_.copySystemData(system)) return false;
        systemStorageReady_ = systemStore_.save(system);
        return systemStorageReady_;
    }

    bool selectProgram(uint8_t program) {
        if (!initialized_ || program > 31) return false;
        reface_dx::VoiceData voice;
        // An empty slot is still a selectable program. Start it with the
        // factory-neutral default voice so the user can edit and save it.
        if (!store_.loadProgram(program / 8, program % 8, voice))
            makeDefaultVoice(voice);
        if (engine_.loadVoice(voice) != rdx::EngineStatus::Ok)
            return false;
        currentProgram_ = program;
        return true;
    }

    bool saveCurrentProgram() {
        if (!initialized_) return false;
        const reface_dx::MidiAdapterStatus status =
            midi_.saveCurrentProgram(currentProgram_);
        if (status == reface_dx::MidiAdapterStatus::Ok) voiceStorageReady_ = true;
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
        voiceStorageReady_ = true;
        return true;
    }

    bool importSysExFile(const char* path, uint8_t firstProgram,
                         size_t& importedVoices) {
        importedVoices = 0;
        if (!initialized_ || path == 0 || firstProgram > 31) return false;
        FILE* file = std::fopen(path, "rb");
        if (file == 0) return false;
        midi_.resetReceive();
        bool ok = true;
        bool recognized = false;
        bool voiceChanged = false;
        int ch = 0;
        while ((ch = std::fgetc(file)) != EOF) {
            const uint8_t byte = static_cast<uint8_t>(ch);
            midi_.feedMidiByte(byte);
            if (byte != 0xF7) continue;
            const reface_dx::SysExHandlerStatus status = midi_.lastSysExStatus();
            if (status == reface_dx::SysExHandlerStatus::VoiceBlockAccepted) {
                recognized = true;
            } else if (status == reface_dx::SysExHandlerStatus::VoiceLoaded) {
                recognized = true;
                if (static_cast<unsigned>(firstProgram) + importedVoices > 31) {
                    ok = false;
                    break;
                }
                reface_dx::VoiceData voice;
                if (engine_.copyVoice(voice) != rdx::EngineStatus::Ok ||
                    !store_.saveProgram(
                        static_cast<uint8_t>((firstProgram + importedVoices) / 8),
                        static_cast<uint8_t>((firstProgram + importedVoices) % 8),
                        voice)) {
                    ok = false;
                    break;
                }
                currentProgram_ = static_cast<uint8_t>(firstProgram + importedVoices);
                ++importedVoices;
                voiceStorageReady_ = true;
                voiceChanged = false;
            } else if (status == reface_dx::SysExHandlerStatus::SystemDataLoaded) {
                recognized = true;
                if (!saveSystemSettings()) {
                    ok = false;
                    break;
                }
            } else if (status == reface_dx::SysExHandlerStatus::ParameterApplied) {
                recognized = true;
                voiceChanged = true;
            } else if (status == reface_dx::SysExHandlerStatus::InvalidMessage ||
                       status == reface_dx::SysExHandlerStatus::OutputFailure ||
                       status == reface_dx::SysExHandlerStatus::EngineNotReady) {
                ok = false;
                break;
            }
        }
        if (std::ferror(file) != 0 || midi_.isReceivingSysEx()) ok = false;
        if (ok && voiceChanged) ok = saveCurrentProgram();
        if (ok) {
            reface_dx::SystemData system;
            if (midi_.copySystemData(system)) ok = saveSystemSettings();
        }
        std::fclose(file);
        midi_.resetReceive();
        return ok && recognized;
    }

    bool exportCurrentVoiceSysEx(const char* path, uint8_t deviceNumber = 0) {
        if (!initialized_ || path == 0) return false;
        reface_dx::VoiceData voice;
        if (engine_.copyVoice(voice) != rdx::EngineStatus::Ok) return false;
        FILE* file = std::fopen(path, "wb");
        if (file == 0) return false;
        FileVoiceSink sink(file);
        const reface_dx::Status status =
            reface_dx::emitVoiceDump(deviceNumber, voice, sink);
        const bool closed = std::fclose(file) == 0;
        const bool success = status == reface_dx::Status::Ok && closed && sink.ok();
        if (!success) std::remove(path);
        return success;
    }

    bool exportProgramBankSysEx(const char* path, uint8_t firstProgram,
                                uint8_t programCount,
                                uint8_t deviceNumber = 0) {
        if (!initialized_ || path == 0 || programCount == 0 ||
            firstProgram > 31 ||
            static_cast<unsigned>(firstProgram) + programCount > 32)
            return false;
        FILE* file = std::fopen(path, "wb");
        if (file == 0) return false;
        FileVoiceSink sink(file);
        bool success = true;
        for (uint8_t i = 0; i < programCount; ++i) {
            const uint8_t program = static_cast<uint8_t>(firstProgram + i);
            reface_dx::VoiceData voice;
            if (!store_.loadProgram(program / 8, program % 8, voice) ||
                reface_dx::emitVoiceDump(deviceNumber, voice, sink) !=
                    reface_dx::Status::Ok) {
                success = false;
                break;
            }
        }
        const bool closed = std::fclose(file) == 0;
        success = success && closed && sink.ok();
        if (!success) std::remove(path);
        return success;
    }

    bool exportSystemSysEx(const char* path, uint8_t deviceNumber = 0) {
        if (!initialized_ || path == 0) return false;
        reface_dx::SystemData system;
        if (!midi_.copySystemData(system)) return false;
        uint8_t message[13 + reface_dx::kSystemDataSize];
        size_t length = 0;
        if (reface_dx::buildBulkDump(deviceNumber, reface_dx::kSystemCommonAddress,
                system.bytes, reface_dx::kSystemDataSize,
                message, sizeof(message), length) != reface_dx::Status::Ok)
            return false;
        FILE* file = std::fopen(path, "wb");
        if (file == 0) return false;
        const bool written = std::fwrite(message, 1, length, file) == length;
        const bool closed = std::fclose(file) == 0;
        if (!written || !closed) std::remove(path);
        return written && closed;
    }

    bool transmitVoiceDump(uint8_t deviceNumber = 0) {
        return initialized_ && midi_.sendCurrentVoiceDump(deviceNumber);
    }

    bool transmitSystemDump(uint8_t deviceNumber = 0) {
        return initialized_ && midi_.sendSystemDump(deviceNumber);
    }

    bool requestVoiceDump(uint8_t deviceNumber = 0) {
        return initialized_ && midi_.requestVoiceDump(deviceNumber);
    }

    bool requestSystemDump(uint8_t deviceNumber = 0) {
        return initialized_ && midi_.requestSystemDump(deviceNumber);
    }

    bool requestParameter(uint8_t deviceNumber,
                          const reface_dx::Address& address) {
        return initialized_ && midi_.requestParameter(deviceNumber, address);
    }

    bool transmitParameterChange(uint8_t deviceNumber,
                                 const reface_dx::Address& address,
                                 const uint8_t* data, size_t length) {
        return initialized_ &&
            midi_.sendParameterChange(deviceNumber, address, data, length);
    }

    bool copyCurrentVoice(reface_dx::VoiceData& destination) const {
        return initialized_ &&
            engine_.copyVoice(destination) == rdx::EngineStatus::Ok;
    }

    uint8_t currentProgram() const { return currentProgram_; }
    bool storageReady() const { return voiceStorageReady_ && systemStorageReady_; }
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
    class FileVoiceSink : public reface_dx::VoiceDumpSink {
    public:
        explicit FileVoiceSink(FILE* file) : file_(file), ok_(true) {}
        bool writeSysEx(const uint8_t* bytes, size_t length) override {
            if (!ok_ || file_ == 0 || bytes == 0) return false;
            ok_ = std::fwrite(bytes, 1, length, file_) == length;
            return ok_;
        }
        bool ok() const { return ok_; }
    private:
        FILE* file_;
        bool ok_;
    };

    rdx::RefaceDxEngine engine_;
    RefaceDxAudioAdapter audio_;
    RefaceDxFileProgramStore store_;
    RefaceDxSystemFileStore systemStore_;
    reface_dx::RefaceDxMidiAdapter midi_;
    uint8_t currentProgram_;
    bool initialized_;
    bool voiceStorageReady_;
    bool systemStorageReady_;
};

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
