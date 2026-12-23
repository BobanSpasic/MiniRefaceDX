/*
 * Versioned CRC-protected Reface DX system-common settings file.
 * Layout: RDXS, version, flags, payload length LE, 32-byte system block, CRC16.
 */
#ifndef MINIREFACEDX_REFACE_DX_SYSTEM_FILE_H
#define MINIREFACEDX_REFACE_DX_SYSTEM_FILE_H

#include "reface_dx_system.h"
#include "reface_dx_voice_file.h"

namespace minirefacedx {
namespace reface_dx {

static const size_t kSystemFileSize = 8 + kSystemDataSize + 2;

enum class SystemFileStatus {
    Ok,
    InvalidArgument,
    BufferTooSmall,
    InvalidFormat,
    InvalidData,
    ChecksumMismatch
};

inline SystemFileStatus encodeSystemFile(const SystemData& system,
                                         uint8_t* output, size_t capacity,
                                         size_t& outputLength) {
    outputLength = 0;
    if (output == 0) return SystemFileStatus::InvalidArgument;
    if (capacity < kSystemFileSize) return SystemFileStatus::BufferTooSmall;
    if (!validateSystemData(system)) return SystemFileStatus::InvalidData;
    output[0] = 'R'; output[1] = 'D'; output[2] = 'X'; output[3] = 'S';
    output[4] = 1; output[5] = 0;
    output[6] = static_cast<uint8_t>(kSystemDataSize);
    output[7] = 0;
    std::memcpy(output + 8, system.bytes, kSystemDataSize);
    const uint16_t crc = voiceFileCrc16(output, kSystemFileSize - 2);
    output[kSystemFileSize - 2] = static_cast<uint8_t>(crc >> 8);
    output[kSystemFileSize - 1] = static_cast<uint8_t>(crc & 0xFFu);
    outputLength = kSystemFileSize;
    return SystemFileStatus::Ok;
}

inline SystemFileStatus decodeSystemFile(const uint8_t* input, size_t length,
                                         SystemData& destination) {
    if (input == 0) return SystemFileStatus::InvalidArgument;
    if (length != kSystemFileSize || input[0] != 'R' ||
        input[1] != 'D' || input[2] != 'X' || input[3] != 'S' ||
        input[4] != 1 || input[5] != 0 ||
        input[6] != kSystemDataSize || input[7] != 0)
        return SystemFileStatus::InvalidFormat;
    const uint16_t expected = voiceFileCrc16(input, kSystemFileSize - 2);
    const uint16_t received = static_cast<uint16_t>(
        (static_cast<uint16_t>(input[kSystemFileSize - 2]) << 8) |
        input[kSystemFileSize - 1]);
    if (expected != received) return SystemFileStatus::ChecksumMismatch;
    SystemData candidate{};
    std::memcpy(candidate.bytes, input + 8, kSystemDataSize);
    if (!validateSystemData(candidate)) return SystemFileStatus::InvalidData;
    destination = candidate;
    return SystemFileStatus::Ok;
}

} // namespace reface_dx
} // namespace minirefacedx

#endif
