/*
 * MiniRefaceDX - Reface DX voice bulk-dump receiver/assembler.
 *
 * Yamaha sends a voice as individually framed bulk blocks. The five data
 * blocks (common + four operators) form the raw VoiceData payload. Header and
 * footer blocks are accepted as optional transfer markers. Blocks may arrive
 * in any order. No heap allocation is used by the assembler.
 */
#ifndef MINIREFACEDX_REFACE_DX_VOICE_ASSEMBLER_H
#define MINIREFACEDX_REFACE_DX_VOICE_ASSEMBLER_H

#include "reface_dx_voice.h"

namespace minirefacedx {
namespace reface_dx {

enum class VoiceAssemblyStatus {
    Accepted,
    Complete,
    InvalidMessage,
    UnsupportedBlock,
    ConflictingDuplicate,
    DeviceNumberMismatch
};

class VoiceDumpAssembler {
public:
    VoiceDumpAssembler() { reset(); }

    void reset() {
        voice_ = VoiceData();
        presentMask_ = 0;
        deviceNumber_ = 0;
        hasDeviceNumber_ = false;
        sawHeader_ = false;
        sawFooter_ = false;
    }

    bool isComplete() const { return (presentMask_ & kRequiredMask) == kRequiredMask; }
    bool hasHeader() const { return sawHeader_; }
    bool hasFooter() const { return sawFooter_; }
    bool hasDeviceNumber() const { return hasDeviceNumber_; }
    uint8_t deviceNumber() const { return deviceNumber_; }
    const VoiceData& voice() const { return voice_; }

    VoiceAssemblyStatus accept(const uint8_t* message, size_t length) {
        if (validateBulkDump(message, length) != Status::Ok)
            return VoiceAssemblyStatus::InvalidMessage;

        const uint8_t incomingDevice = static_cast<uint8_t>(message[2] & 0x0Fu);
        if (hasDeviceNumber_ && incomingDevice != deviceNumber_)
            return VoiceAssemblyStatus::DeviceNumberMismatch;

        const Address address = {message[8], message[9], message[10]};
        const size_t count = (static_cast<size_t>(message[5]) << 7) | message[6];
        const size_t dataLength = count - 4;
        const uint8_t* data = message + 11;

        if (sameAddress(address, kVoiceBulkHeaderAddress)) {
            if (dataLength != 0) return VoiceAssemblyStatus::InvalidMessage;
            if (!hasDeviceNumber_) setDevice(incomingDevice);
            sawHeader_ = true;
            return isComplete() ? VoiceAssemblyStatus::Complete : VoiceAssemblyStatus::Accepted;
        }
        if (sameAddress(address, kVoiceBulkFooterAddress)) {
            if (dataLength != 0) return VoiceAssemblyStatus::InvalidMessage;
            if (!hasDeviceNumber_) setDevice(incomingDevice);
            sawFooter_ = true;
            return isComplete() ? VoiceAssemblyStatus::Complete : VoiceAssemblyStatus::Accepted;
        }

        uint8_t bit = 0;
        uint8_t* destination = 0;
        size_t expectedLength = 0;

        if (sameAddress(address, kVoiceCommonAddress)) {
            bit = kCommonBit;
            destination = voice_.common;
            expectedLength = kVoiceCommonDataSize;
        } else if (address.high == 0x31 && address.low == 0x00 &&
                   address.mid <= 0x03) {
            bit = static_cast<uint8_t>(kOperator1Bit << address.mid);
            destination = voice_.operators[address.mid];
            expectedLength = kVoiceOperatorDataSize;
        } else {
            return VoiceAssemblyStatus::UnsupportedBlock;
        }

        if (dataLength != expectedLength)
            return VoiceAssemblyStatus::InvalidMessage;

        if ((presentMask_ & bit) != 0) {
            for (size_t i = 0; i < expectedLength; ++i)
                if (destination[i] != data[i])
                    return VoiceAssemblyStatus::ConflictingDuplicate;
            return isComplete() ? VoiceAssemblyStatus::Complete : VoiceAssemblyStatus::Accepted;
        }

        for (size_t i = 0; i < expectedLength; ++i)
            destination[i] = data[i];
        presentMask_ = static_cast<uint8_t>(presentMask_ | bit);
        if (!hasDeviceNumber_) setDevice(incomingDevice);
        return isComplete() ? VoiceAssemblyStatus::Complete : VoiceAssemblyStatus::Accepted;
    }

private:
    static const uint8_t kCommonBit = 0x01;
    static const uint8_t kOperator1Bit = 0x02;
    static const uint8_t kRequiredMask = 0x1F;

    static bool sameAddress(const Address& a, const Address& b) {
        return a.high == b.high && a.mid == b.mid && a.low == b.low;
    }

    void setDevice(uint8_t device) {
        deviceNumber_ = device;
        hasDeviceNumber_ = true;
    }

    VoiceData voice_;
    uint8_t presentMask_;
    uint8_t deviceNumber_;
    bool hasDeviceNumber_;
    bool sawHeader_;
    bool sawFooter_;
};

} // namespace reface_dx
} // namespace minirefacedx

#endif
