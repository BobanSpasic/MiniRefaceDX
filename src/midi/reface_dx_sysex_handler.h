/*
 * Reface DX SysEx command dispatcher.
 *
 * Connects the byte-stream/parser layer, Yamaha voice assembler, parameter
 * mapper and synthesis facade. The platform supplies a bounded SysEx sink.
 */
#ifndef MINIREFACEDX_REFACE_DX_SYSEX_HANDLER_H
#define MINIREFACEDX_REFACE_DX_SYSEX_HANDLER_H

#include "reface_dx_sysex.h"
#include <cstring>
#include "sysex_stream_parser.h"
#include "../voice/reface_dx_voice.h"
#include "../voice/reface_dx_voice_assembler.h"
#include "../voice/reface_dx_parameters.h"
#include "../voice/reface_dx_system.h"
#include "../engine/rdx/rdx_engine_adapter.h"

namespace minirefacedx {
namespace reface_dx {

enum class SysExHandlerStatus {
    Ignored,
    ParameterApplied,
    VoiceBlockAccepted,
    VoiceLoaded,
    ResponseSent,
    InvalidMessage,
    UnsupportedRequest,
    EngineNotReady,
    OutputFailure,
    IdentityReplySent,
    SystemDataLoaded
};

class SysExOutput {
public:
    virtual ~SysExOutput() {}
    virtual bool writeSysEx(const uint8_t* bytes, size_t length) = 0;
};

class RefaceDxSysExHandler {
public:
    explicit RefaceDxSysExHandler(rdx::RefaceDxEngine& engine)
        : engine_(engine), system_{}, systemLoaded_(false) {
        system_.bytes[0x06] = 1;  // Local control on
        system_.bytes[0x07] = 0x40; // Master transpose center
        system_.bytes[0x0A] = 32; // Midrange LCD contrast
        system_.bytes[0x0C] = 1;  // Auto power-off on
        system_.bytes[0x0D] = 1;  // Speaker output on
    }

    SysExHandlerStatus handle(const uint8_t* message, size_t length,
                              SysExOutput& output) {
        if (isIdentityRequest(message, length)) {
            const uint8_t reply[] = {
                0xF0, 0x7E, 0x7F, 0x06, 0x02, 0x43, 0x00, 0x41,
                0x53, 0x06, 0x00, 0x00, 0x00, 0x7F, 0xF7
            };
            return output.writeSysEx(reply, sizeof(reply))
                ? SysExHandlerStatus::IdentityReplySent
                : SysExHandlerStatus::OutputFailure;
        }

        const MessageKind kind = classify(message, length);
        if (kind == MessageKind::ParameterChange) {
            ParameterChangeView change;
            if (decodeParameterChange(message, length, change) != Status::Ok)
                return SysExHandlerStatus::InvalidMessage;
            if (change.address.high == 0x00 && change.address.mid == 0x00) {
                if (applySystemParameterChange(system_, change.address,
                                               change.data, change.dataLength)
                        != SystemParameterStatus::Ok)
                    return SysExHandlerStatus::InvalidMessage;
                systemLoaded_ = true;
                if (change.address.low == 0x01)
                    engine_.setReceiveChannel(system_.bytes[0x01]);
                return SysExHandlerStatus::ParameterApplied;
            }
            const rdx::EngineStatus result = engine_.applyParameterChange(
                change.address, change.data, change.dataLength);
            if (result == rdx::EngineStatus::NotReady)
                return SysExHandlerStatus::EngineNotReady;
            if (result != rdx::EngineStatus::Ok)
                return SysExHandlerStatus::InvalidMessage;
            return SysExHandlerStatus::ParameterApplied;
        }

        if (kind == MessageKind::BulkDump) {
            if (length >= 13 && message[8] == kSystemCommonAddress.high &&
                message[9] == kSystemCommonAddress.mid &&
                message[10] == kSystemCommonAddress.low) {
                if (validateBulkDump(message, length) != Status::Ok)
                    return SysExHandlerStatus::InvalidMessage;
                const size_t count =
                    (static_cast<size_t>(message[5]) << 7) | message[6];
                if (count != 4 + kSystemDataSize)
                    return SysExHandlerStatus::InvalidMessage;
                SystemData candidate{};
                std::memcpy(candidate.bytes, message + 11, kSystemDataSize);
                if (!validateSystemData(candidate))
                    return SysExHandlerStatus::InvalidMessage;
                system_ = candidate;
                systemLoaded_ = true;
                engine_.setReceiveChannel(system_.bytes[0x01]);
                return SysExHandlerStatus::SystemDataLoaded;
            }
            const VoiceAssemblyStatus result = assembler_.accept(message, length);
            if (result == VoiceAssemblyStatus::InvalidMessage ||
                result == VoiceAssemblyStatus::UnsupportedBlock ||
                result == VoiceAssemblyStatus::ConflictingDuplicate ||
                result == VoiceAssemblyStatus::DeviceNumberMismatch)
                return SysExHandlerStatus::InvalidMessage;
            if (result != VoiceAssemblyStatus::Complete)
                return SysExHandlerStatus::VoiceBlockAccepted;

            VoiceData completed = assembler_.voice();
            assembler_.reset();
            if (engine_.loadVoice(completed) != rdx::EngineStatus::Ok)
                return SysExHandlerStatus::InvalidMessage;
            return SysExHandlerStatus::VoiceLoaded;
        }

        if (kind == MessageKind::DumpRequest) {
            uint8_t device = 0;
            Address address = {0, 0, 0};
            if (decodeAddressRequest(message, length, kind, device, address) != Status::Ok)
                return SysExHandlerStatus::InvalidMessage;
            if (sameAddress(address, kSystemCommonAddress)) {
                if (!systemLoaded_) return SysExHandlerStatus::EngineNotReady;
                if (!validateSystemData(system_)) return SysExHandlerStatus::InvalidMessage;
                uint8_t response[13 + kSystemDataSize];
                size_t responseLength = 0;
                const Status status = buildBulkDump(
                    device, kSystemCommonAddress, system_.bytes,
                    kSystemDataSize, response, sizeof(response), responseLength);
                if (status != Status::Ok) return SysExHandlerStatus::InvalidMessage;
                return output.writeSysEx(response, responseLength)
                    ? SysExHandlerStatus::ResponseSent
                    : SysExHandlerStatus::OutputFailure;
            }
            if (!sameAddress(address, kVoiceBulkHeaderAddress))
                return SysExHandlerStatus::UnsupportedRequest;
            VoiceData voice;
            if (engine_.copyVoice(voice) != rdx::EngineStatus::Ok)
                return SysExHandlerStatus::EngineNotReady;
            SinkAdapter sink(output);
            const Status status = emitVoiceDump(device, voice, sink);
            return status == Status::Ok ? SysExHandlerStatus::ResponseSent
                                        : SysExHandlerStatus::OutputFailure;
        }

        if (kind == MessageKind::ParameterRequest) {
            uint8_t device = 0;
            Address address = {0, 0, 0};
            if (decodeAddressRequest(message, length, kind, device, address) != Status::Ok)
                return SysExHandlerStatus::InvalidMessage;
            const uint8_t* responseData = 0;
            size_t responseDataLength = 0;
            uint8_t singleValue = 0;
            if (address.high == 0x00 && address.mid == 0x00) {
                if (!systemLoaded_) return SysExHandlerStatus::EngineNotReady;
                if (!readSystemParameter(system_, address, responseData,
                                         responseDataLength))
                    return SysExHandlerStatus::UnsupportedRequest;
            } else {
                VoiceData voice;
                if (engine_.copyVoice(voice) != rdx::EngineStatus::Ok)
                    return SysExHandlerStatus::EngineNotReady;
                if (!readVoiceParameter(voice, address, singleValue))
                    return SysExHandlerStatus::UnsupportedRequest;
                responseData = &singleValue;
                responseDataLength = 1;
            }
            uint8_t response[32];
            size_t responseLength = 0;
            const Status status = buildParameterChange(
                device, address, responseData, responseDataLength,
                response, sizeof(response), responseLength);
            if (status != Status::Ok)
                return SysExHandlerStatus::InvalidMessage;
            return output.writeSysEx(response, responseLength)
                ? SysExHandlerStatus::ResponseSent
                : SysExHandlerStatus::OutputFailure;
        }

        return SysExHandlerStatus::Ignored;
    }

    void resetReceive() { assembler_.reset(); }
    bool hasSystemData() const { return systemLoaded_; }
    uint8_t receiveChannel() const { return system_.bytes[0x01]; }
    bool midiControlEnabled() const { return systemLoaded_ && system_.bytes[0x0E] != 0; }

private:
    class SinkAdapter : public VoiceDumpSink {
    public:
        explicit SinkAdapter(SysExOutput& output) : output_(output) {}
        bool writeSysEx(const uint8_t* bytes, size_t length) {
            return output_.writeSysEx(bytes, length);
        }
    private:
        SysExOutput& output_;
    };

    static bool isIdentityRequest(const uint8_t* message, size_t length) {
        return message != 0 && length == 6 &&
            message[0] == 0xF0 && message[1] == 0x7E &&
            message[2] <= 0x7F && message[3] == 0x06 &&
            message[4] == 0x01 && message[5] == 0xF7;
    }

    static bool sameAddress(const Address& a, const Address& b) {
        return a.high == b.high && a.mid == b.mid && a.low == b.low;
    }

    static bool readVoiceParameter(const VoiceData& voice,
                                   const Address& address, uint8_t& value) {
        if (address.high == 0x30 && address.mid == 0x00 &&
            address.low < sizeof(voice.common)) {
            value = voice.common[address.low];
            return validVoiceCommonValue(address.low, value);
        }
        if (address.high == 0x31 && address.mid <= 3 &&
            address.low < sizeof(voice.operators[address.mid])) {
            value = voice.operators[address.mid][address.low];
            return validOperatorValue(address.low, value);
        }
        return false;
    }

    rdx::RefaceDxEngine& engine_;
    VoiceDumpAssembler assembler_;
    SystemData system_;
    bool systemLoaded_;
};

} // namespace reface_dx
} // namespace minirefacedx

#endif
