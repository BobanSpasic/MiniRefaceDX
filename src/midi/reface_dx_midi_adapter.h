/*
 * Reface DX MIDI 1.0 event adapter.
 *
 * Platform MIDI callbacks feed bytes/messages here. No Circle or USB MIDI
 * headers are required. Persistent patch storage is supplied by the host.
 */
#ifndef MINIREFACEDX_REFACE_DX_MIDI_ADAPTER_H
#define MINIREFACEDX_REFACE_DX_MIDI_ADAPTER_H

#include "sysex_stream_parser.h"
#include "reface_dx_sysex_handler.h"
#include "../engine/rdx/rdx_engine_adapter.h"

namespace minirefacedx {
namespace reface_dx {

class VoiceProgramStore {
public:
    virtual ~VoiceProgramStore() {}
    virtual bool loadProgram(uint8_t bank, uint8_t program,
                             VoiceData& destination) = 0;
    virtual bool saveProgram(uint8_t bank, uint8_t program,
                             const VoiceData& source) = 0;
};

enum class MidiAdapterStatus {
    Ok,
    ProgramLoaded,
    StorageUnavailable,
    ProgramLoadFailed,
    StorageFailure,
    EngineFailure,
    InvalidMessage,
    UnsupportedMessage,
    SysExHandled
};

class RefaceDxMidiAdapter : public SysExSink {
public:
    RefaceDxMidiAdapter(rdx::RefaceDxEngine& engine, SysExOutput& output,
                        VoiceProgramStore* store = 0)
        : engine_(engine), output_(output), store_(store),
          sysexHandler_(engine), parser_(*this),
          lastSysExStatus_(SysExHandlerStatus::Ignored), receiveChannel_(0),
          midiControlEnabled_(false), activeSensing_(false),
          currentTimeMs_(0), lastActivityMs_(0),
          lastParserError_(static_cast<SysExSink::Error>(-1)) {}

    void setReceiveChannel(uint8_t channel) {
        if (channel > 16) return;
        receiveChannel_ = channel;
        engine_.setReceiveChannel(channel);
    }

    void setClockMs(uint32_t nowMs) { currentTimeMs_ = nowMs; }

    void feedMidiByte(uint8_t byte) {
        parser_.feed(byte);
        markMidiActivity();
    }

    void feedMidiBytes(const uint8_t* bytes, size_t length) {
        if (bytes == 0 && length != 0) {
            lastParserError_ = SysExSink::UnexpectedStatus;
            return;
        }
        parser_.feed(bytes, length);
        if (length != 0) markMidiActivity();
    }

    bool pollActiveSensing(uint32_t nowMs) {
        currentTimeMs_ = nowMs;
        if (!activeSensing_ ||
            static_cast<uint32_t>(nowMs - lastActivityMs_) < 350)
            return false;
        activeSensing_ = false;
        if (receiveChannel_ == 16) {
            for (uint8_t channel = 0; channel < 16; ++channel)
                engine_.allSoundOff(channel);
        } else {
            engine_.allSoundOff(receiveChannel_);
        }
        return true;
    }

    bool activeSensingEnabled() const { return activeSensing_; }
    bool isReceivingSysEx() const { return parser_.isInSysEx(); }
    void resetReceive() { parser_.reset(); sysexHandler_.resetReceive(); }
    bool copySystemData(SystemData& destination) const {
        return sysexHandler_.copySystemData(destination);
    }

    MidiAdapterStatus onMidiMessage(uint8_t status, uint8_t data1,
                                    uint8_t data2 = 0) {
        if (status < 0x80 || status >= 0xF0 ||
            data1 > 0x7F || data2 > 0x7F)
            return MidiAdapterStatus::InvalidMessage;

        markMidiActivity();
        const uint8_t channel = status & 0x0F;
        switch (status & 0xF0) {
        case 0x80:
            return mapEngine(engine_.noteOff(channel, data1));
        case 0x90:
            return mapEngine(engine_.noteOn(channel, data1, data2));
        case 0xB0:
            if (data1 >= 80 && data1 <= 119 && !midiControlEnabled_)
                return MidiAdapterStatus::Ok;
            if (data1 == 120)
                return mapEngine(engine_.allSoundOff(channel));
            if (data1 == 121)
                return mapEngine(engine_.resetAllControllers(channel));
            if (data1 == 123)
                return mapEngine(engine_.allNotesOff(channel));
            return mapEngine(engine_.controlChange(channel, data1, data2));
        case 0xC0:
            return channel == receiveChannel_ ? loadProgram(data1)
                                              : MidiAdapterStatus::Ok;
        case 0xE0: {
            const int value14 = static_cast<int>(data1) |
                                (static_cast<int>(data2) << 7);
            return mapEngine(engine_.pitchBend(
                channel, static_cast<int16_t>(value14 - 8192)));
        }
        default:
            return MidiAdapterStatus::UnsupportedMessage;
        }
    }

    MidiAdapterStatus saveCurrentProgram(uint8_t program) {
        if (program > 31) return MidiAdapterStatus::InvalidMessage;
        if (store_ == 0) return MidiAdapterStatus::StorageUnavailable;
        VoiceData voice;
        if (engine_.copyVoice(voice) != rdx::EngineStatus::Ok)
            return MidiAdapterStatus::EngineFailure;
        const uint8_t bank = program / 8;
        const uint8_t slot = program % 8;
        return store_->saveProgram(bank, slot, voice)
            ? MidiAdapterStatus::Ok : MidiAdapterStatus::StorageFailure;
    }

    bool sendCurrentVoiceDump(uint8_t deviceNumber) {
        VoiceData voice;
        if (engine_.copyVoice(voice) != rdx::EngineStatus::Ok) return false;
        VoiceSink sink(output_);
        return emitVoiceDump(deviceNumber, voice, sink) == Status::Ok;
    }

    bool sendSystemDump(uint8_t deviceNumber) {
        SystemData system;
        if (!sysexHandler_.copySystemData(system)) return false;
        uint8_t message[13 + kSystemDataSize];
        size_t length = 0;
        if (buildBulkDump(deviceNumber, kSystemCommonAddress, system.bytes,
                kSystemDataSize, message, sizeof(message), length) != Status::Ok)
            return false;
        return output_.writeSysEx(message, length);
    }

    bool sendParameterChange(uint8_t deviceNumber, const Address& address,
                             const uint8_t* data, size_t length) {
        if (data == 0 || length == 0) return false;
        if (address.high == 0x00 && address.mid == 0x00) {
            SystemData system;
            if (!sysexHandler_.copySystemData(system) ||
                applySystemParameterChange(system, address, data, length)
                    != SystemParameterStatus::Ok)
                return false;
        } else {
            VoiceData voice;
            if (engine_.copyVoice(voice) != rdx::EngineStatus::Ok ||
                applyVoiceParameterChange(voice, address, data, length)
                    != ParameterStatus::Ok)
                return false;
        }
        uint8_t message[128];
        size_t messageLength = 0;
        if (buildParameterChange(deviceNumber, address, data, length,
                message, sizeof(message), messageLength) != Status::Ok)
            return false;
        return output_.writeSysEx(message, messageLength);
    }

    bool requestVoiceDump(uint8_t deviceNumber) {
        return sendAddressRequest(deviceNumber, kVoiceBulkHeaderAddress, false);
    }

    bool requestSystemDump(uint8_t deviceNumber) {
        return sendAddressRequest(deviceNumber, kSystemCommonAddress, false);
    }

    bool requestParameter(uint8_t deviceNumber, const Address& address) {
        return sendAddressRequest(deviceNumber, address, true);
    }

    SysExHandlerStatus lastSysExStatus() const { return lastSysExStatus_; }
    SysExSink::Error lastParserError() const { return lastParserError_; }

    void onSysEx(const uint8_t* payload, size_t length) override {
        markMidiActivity();
        if (payload == 0 || length > 128) {
            lastSysExStatus_ = SysExHandlerStatus::InvalidMessage;
            return;
        }
        uint8_t frame[130];
        frame[0] = kSysExStart;
        for (size_t i = 0; i < length; ++i) frame[i + 1] = payload[i];
        frame[length + 1] = kSysExEnd;
        lastSysExStatus_ = sysexHandler_.handle(frame, length + 2, output_);
        if (sysexHandler_.hasSystemData()) {
            receiveChannel_ = sysexHandler_.receiveChannel();
            midiControlEnabled_ = sysexHandler_.midiControlEnabled();
            engine_.setReceiveChannel(receiveChannel_);
        }
    }

    void onRealtime(uint8_t status) override {
        if (status == 0xFE) {
            activeSensing_ = true;
            lastActivityMs_ = currentTimeMs_;
        } else if (activeSensing_) {
            lastActivityMs_ = currentTimeMs_;
        }
        // Timing clock is not used by the free-running RDX LFO engine.
    }

    void onSysExError(SysExSink::Error error) override {
        lastParserError_ = error;
    }

private:
    class VoiceSink : public VoiceDumpSink {
    public:
        explicit VoiceSink(SysExOutput& output) : output_(output) {}
        bool writeSysEx(const uint8_t* bytes, size_t length) override {
            return output_.writeSysEx(bytes, length);
        }
    private:
        SysExOutput& output_;
    };

    bool sendAddressRequest(uint8_t deviceNumber, const Address& address,
                            bool parameterRequest) {
        uint8_t message[10];
        size_t length = 0;
        const Status status = parameterRequest
            ? buildParameterRequest(deviceNumber, address, message,
                                    sizeof(message), length)
            : buildDumpRequest(deviceNumber, address, message,
                               sizeof(message), length);
        return status == Status::Ok && output_.writeSysEx(message, length);
    }

    void markMidiActivity() {
        if (activeSensing_) lastActivityMs_ = currentTimeMs_;
    }

    static MidiAdapterStatus mapEngine(rdx::EngineStatus status) {
        if (status == rdx::EngineStatus::Ok) return MidiAdapterStatus::Ok;
        if (status == rdx::EngineStatus::InvalidArgument ||
            status == rdx::EngineStatus::InvalidParameter ||
            status == rdx::EngineStatus::InvalidVoiceData)
            return MidiAdapterStatus::InvalidMessage;
        return MidiAdapterStatus::EngineFailure;
    }

    MidiAdapterStatus loadProgram(uint8_t program) {
        if (program > 31) return MidiAdapterStatus::InvalidMessage;
        if (store_ == 0) return MidiAdapterStatus::StorageUnavailable;
        VoiceData voice;
        const uint8_t bank = program / 8;
        const uint8_t slot = program % 8;
        if (!store_->loadProgram(bank, slot, voice))
            return MidiAdapterStatus::ProgramLoadFailed;
        return engine_.loadVoice(voice) == rdx::EngineStatus::Ok
            ? MidiAdapterStatus::ProgramLoaded
            : MidiAdapterStatus::InvalidMessage;
    }

    rdx::RefaceDxEngine& engine_;
    SysExOutput& output_;
    VoiceProgramStore* store_;
    RefaceDxSysExHandler sysexHandler_;
    SysExStreamParser<128> parser_;
    SysExHandlerStatus lastSysExStatus_;
    uint8_t receiveChannel_;
    bool midiControlEnabled_;
    bool activeSensing_;
    uint32_t currentTimeMs_;
    uint32_t lastActivityMs_;
    SysExSink::Error lastParserError_;
};

} // namespace reface_dx
} // namespace minirefacedx

#endif
