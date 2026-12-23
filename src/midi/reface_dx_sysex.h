/*
 * MiniRefaceDX - Yamaha Reface DX SysEx framing helpers.
 *
 * Protocol constants and message layouts are based on Yamaha's official
 * "reface CS/DX/CP/YC Data List", Reface DX MIDI Data Format, sections
 * 3-4-2 through 3-4-5 and MIDI Data Table.
 *
 * This module handles framing, identity, address bytes, byte counts and
 * checksums. It intentionally does not infer parameter value ranges or
 * voice-field semantics from arbitrary addresses.
 */
#ifndef MINIREFACEDX_REFACE_DX_SYSEX_H
#define MINIREFACEDX_REFACE_DX_SYSEX_H

#include <stddef.h>
#include <stdint.h>

namespace minirefacedx {
namespace reface_dx {

static const uint8_t kSysExStart = 0xF0;
static const uint8_t kSysExEnd = 0xF7;
static const uint8_t kYamahaManufacturerId = 0x43;
static const uint8_t kGroupHigh = 0x7F;
static const uint8_t kGroupLow = 0x1C;
static const uint8_t kModelId = 0x05;

struct Address {
    uint8_t high;
    uint8_t mid;
    uint8_t low;
};

/* Bulk block addresses and payload sizes from Yamaha's Reface DX data table. */
static const Address kSystemCommonAddress = {0x00, 0x00, 0x00};
static const Address kVoiceBulkHeaderAddress = {0x0E, 0x0F, 0x00};
static const Address kVoiceCommonAddress = {0x30, 0x00, 0x00};
static const Address kVoiceBulkFooterAddress = {0x0F, 0x0F, 0x00};
static const size_t kSystemCommonDataSize = 32;
static const size_t kVoiceCommonDataSize = 38;
static const size_t kVoiceOperatorDataSize = 28;

inline bool voiceOperatorAddress(uint8_t operatorIndex, Address& address) {
    if (operatorIndex > 3) return false;
    address.high = 0x31;
    address.mid = operatorIndex;
    address.low = 0x00;
    return true;
}

enum class MessageKind {
    ParameterChange,
    BulkDump,
    DumpRequest,
    ParameterRequest,
    Unknown
};

enum class Status {
    Ok,
    InvalidArgument,
    InvalidDeviceNumber,
    InvalidAddress,
    InvalidData,
    InvalidMessage,
    BufferTooSmall,
    SinkFailure,
    UnsupportedMessage
};

inline bool isSevenBit(uint8_t value) { return (value & 0x80u) == 0; }

inline bool isValidAddress(const Address& address) {
    return isSevenBit(address.high) && isSevenBit(address.mid) &&
           isSevenBit(address.low);
}

inline uint8_t checksum(const Address& address,
                        const uint8_t* data, size_t length) {
    unsigned sum = kModelId + address.high + address.mid + address.low;
    for (size_t i = 0; i < length; ++i) {
        sum += data[i];
    }
    return static_cast<uint8_t>((0u - sum) & 0x7Fu);
}

inline Status buildParameterChange(uint8_t deviceNumber,
                                   const Address& address,
                                   const uint8_t* data, size_t dataLength,
                                   uint8_t* output, size_t outputCapacity,
                                   size_t& outputLength) {
    outputLength = 0;
    if (deviceNumber > 15) return Status::InvalidDeviceNumber;
    if (!isValidAddress(address)) return Status::InvalidAddress;
    if (data == 0 || dataLength == 0 || output == 0)
        return Status::InvalidArgument;
    for (size_t i = 0; i < dataLength; ++i)
        if (!isSevenBit(data[i])) return Status::InvalidData;

    const size_t required = 10 + dataLength;
    if (outputCapacity < required) return Status::BufferTooSmall;

    size_t p = 0;
    output[p++] = kSysExStart;
    output[p++] = kYamahaManufacturerId;
    output[p++] = static_cast<uint8_t>(0x10u | deviceNumber);
    output[p++] = kGroupHigh;
    output[p++] = kGroupLow;
    output[p++] = kModelId;
    output[p++] = address.high;
    output[p++] = address.mid;
    output[p++] = address.low;
    for (size_t i = 0; i < dataLength; ++i) output[p++] = data[i];
    output[p++] = kSysExEnd;
    outputLength = p;
    return Status::Ok;
}

inline Status buildParameterRequest(uint8_t deviceNumber,
                                    const Address& address,
                                    uint8_t* output, size_t outputCapacity,
                                    size_t& outputLength) {
    outputLength = 0;
    if (deviceNumber > 15) return Status::InvalidDeviceNumber;
    if (!isValidAddress(address)) return Status::InvalidAddress;
    if (output == 0) return Status::InvalidArgument;
    if (outputCapacity < 10) return Status::BufferTooSmall;

    const uint8_t message[10] = {
        kSysExStart, kYamahaManufacturerId,
        static_cast<uint8_t>(0x30u | deviceNumber),
        kGroupHigh, kGroupLow, kModelId,
        address.high, address.mid, address.low, kSysExEnd
    };
    for (size_t i = 0; i < sizeof(message); ++i) output[i] = message[i];
    outputLength = sizeof(message);
    return Status::Ok;
}

inline Status buildDumpRequest(uint8_t deviceNumber,
                               const Address& address,
                               uint8_t* output, size_t outputCapacity,
                               size_t& outputLength) {
    outputLength = 0;
    if (deviceNumber > 15) return Status::InvalidDeviceNumber;
    if (!isValidAddress(address)) return Status::InvalidAddress;
    if (output == 0) return Status::InvalidArgument;
    if (outputCapacity < 10) return Status::BufferTooSmall;

    const uint8_t message[10] = {
        kSysExStart, kYamahaManufacturerId,
        static_cast<uint8_t>(0x20u | deviceNumber),
        kGroupHigh, kGroupLow, kModelId,
        address.high, address.mid, address.low, kSysExEnd
    };
    for (size_t i = 0; i < sizeof(message); ++i) output[i] = message[i];
    outputLength = sizeof(message);
    return Status::Ok;
}

/*
 * Build one Yamaha bulk-dump block. Yamaha defines the two-byte byte count as
 * the number of bytes from Model ID through the final data byte, excluding
 * checksum. Therefore count = 1 (model) + 3 (address) + dataLength.
 * Count is encoded as two 7-bit bytes, high then low.
 */
inline Status buildBulkDump(uint8_t deviceNumber,
                            const Address& address,
                            const uint8_t* data, size_t dataLength,
                            uint8_t* output, size_t outputCapacity,
                            size_t& outputLength) {
    outputLength = 0;
    if (deviceNumber > 15) return Status::InvalidDeviceNumber;
    if (!isValidAddress(address)) return Status::InvalidAddress;
    if ((dataLength != 0 && data == 0) || output == 0)
        return Status::InvalidArgument;
    for (size_t i = 0; i < dataLength; ++i)
        if (!isSevenBit(data[i])) return Status::InvalidData;

    const size_t byteCount = 4 + dataLength;
    if (byteCount > 0x3FFFu) return Status::InvalidArgument;
    const size_t required = 13 + dataLength;
    if (outputCapacity < required) return Status::BufferTooSmall;

    size_t p = 0;
    output[p++] = kSysExStart;
    output[p++] = kYamahaManufacturerId;
    output[p++] = static_cast<uint8_t>(deviceNumber); // 0nH for bulk dump
    output[p++] = kGroupHigh;
    output[p++] = kGroupLow;
    output[p++] = static_cast<uint8_t>((byteCount >> 7) & 0x7F);
    output[p++] = static_cast<uint8_t>(byteCount & 0x7F);
    output[p++] = kModelId;
    output[p++] = address.high;
    output[p++] = address.mid;
    output[p++] = address.low;
    for (size_t i = 0; i < dataLength; ++i) output[p++] = data[i];
    output[p++] = checksum(address, data, dataLength);
    output[p++] = kSysExEnd;
    outputLength = p;
    return Status::Ok;
}

inline MessageKind classify(const uint8_t* message, size_t length) {
    if (message == 0 || length < 5 || message[0] != kSysExStart ||
        message[1] != kYamahaManufacturerId ||
        message[3] != kGroupHigh || message[4] != kGroupLow)
        return MessageKind::Unknown;

    // Bulk dumps place a two-byte byte count before the model ID; the other
    // Reface DX message types place the model ID immediately after the group.
    switch (message[2] & 0xF0u) {
    case 0x00:
        return length >= 8 && message[7] == kModelId
            ? MessageKind::BulkDump : MessageKind::Unknown;
    case 0x10:
        return length >= 6 && message[5] == kModelId
            ? MessageKind::ParameterChange : MessageKind::Unknown;
    case 0x20:
        return length >= 6 && message[5] == kModelId
            ? MessageKind::DumpRequest : MessageKind::Unknown;
    case 0x30:
        return length >= 6 && message[5] == kModelId
            ? MessageKind::ParameterRequest : MessageKind::Unknown;
    default:
        return MessageKind::Unknown;
    }
}

/*
 * Non-owning view of a decoded parameter-change message. The data pointer
 * refers into the caller's SysEx buffer and remains valid only as long as
 * that buffer remains valid.
 */
struct ParameterChangeView {
    uint8_t deviceNumber;
    Address address;
    const uint8_t* data;
    size_t dataLength;
};

inline Status decodeParameterChange(const uint8_t* message, size_t length,
                                    ParameterChangeView& view) {
    view.deviceNumber = 0;
    view.address = Address{0, 0, 0};
    view.data = 0;
    view.dataLength = 0;
    if (message == 0 || length < 11 ||
        classify(message, length) != MessageKind::ParameterChange ||
        message[length - 1] != kSysExEnd)
        return Status::InvalidMessage;

    const Address address = {message[6], message[7], message[8]};
    if (!isValidAddress(address)) return Status::InvalidAddress;
    const size_t dataLength = length - 10;
    const uint8_t* data = message + 9;
    for (size_t i = 0; i < dataLength; ++i)
        if (!isSevenBit(data[i])) return Status::InvalidData;

    view.deviceNumber = static_cast<uint8_t>(message[2] & 0x0Fu);
    view.address = address;
    view.data = data;
    view.dataLength = dataLength;
    return Status::Ok;
}

inline Status decodeAddressRequest(const uint8_t* message, size_t length,
                                   MessageKind expectedKind,
                                   uint8_t& deviceNumber, Address& address) {
    deviceNumber = 0;
    address = Address{0, 0, 0};
    if (expectedKind != MessageKind::DumpRequest &&
        expectedKind != MessageKind::ParameterRequest)
        return Status::InvalidArgument;
    if (message == 0 || length != 10 ||
        classify(message, length) != expectedKind ||
        message[9] != kSysExEnd)
        return Status::InvalidMessage;

    const Address decoded = {message[6], message[7], message[8]};
    if (!isValidAddress(decoded)) return Status::InvalidAddress;
    deviceNumber = static_cast<uint8_t>(message[2] & 0x0Fu);
    address = decoded;
    return Status::Ok;
}

inline Status validateBulkDump(const uint8_t* message, size_t length) {
    if (message == 0 || length < 13) return Status::InvalidMessage;
    if (classify(message, length) != MessageKind::BulkDump ||
        message[length - 1] != kSysExEnd)
        return Status::InvalidMessage;

    const size_t count = (static_cast<size_t>(message[5]) << 7) | message[6];
    if (!isSevenBit(message[5]) || !isSevenBit(message[6]) ||
        count < 4 || length != 9 + count)
        return Status::InvalidMessage;

    const Address address = {message[8], message[9], message[10]};
    if (!isValidAddress(address)) return Status::InvalidAddress;
    const size_t dataLength = count - 4;
    const uint8_t* data = message + 11;
    for (size_t i = 0; i < dataLength; ++i)
        if (!isSevenBit(data[i])) return Status::InvalidData;
    const uint8_t receivedChecksum = message[11 + dataLength];
    if (!isSevenBit(receivedChecksum) ||
        receivedChecksum != checksum(address, data, dataLength))
        return Status::InvalidMessage;
    return Status::Ok;
}

} // namespace reface_dx
} // namespace minirefacedx

#endif
