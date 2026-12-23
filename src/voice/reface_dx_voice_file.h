/*
 * Versioned on-disk representation for one Reface DX voice.
 *
 * Layout: magic[4], version, flags, payload length LE[2], raw voice payload
 * (38 common + 4*28 operator bytes), CRC-16/CCITT-FALSE BE[2].
 */
#ifndef MINIREFACEDX_REFACE_DX_VOICE_FILE_H
#define MINIREFACEDX_REFACE_DX_VOICE_FILE_H

#include "reface_dx_voice.h"
#include "reface_dx_parameters.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace minirefacedx {
namespace reface_dx {

static const size_t kVoicePayloadSize =
    kVoiceCommonDataSize + 4 * kVoiceOperatorDataSize;
static const size_t kVoiceFileHeaderSize = 8;
static const size_t kVoiceFileSize = kVoiceFileHeaderSize +
                                    kVoicePayloadSize + 2;
static const uint8_t kVoiceFileVersion = 1;

enum class VoiceFileStatus {
    Ok,
    InvalidArgument,
    BufferTooSmall,
    InvalidFormat,
    InvalidVoice,
    ChecksumMismatch
};

inline uint16_t voiceFileCrc16(const uint8_t* bytes, size_t length) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < length; ++i) {
        crc ^= static_cast<uint16_t>(bytes[i]) << 8;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc & 0x8000u)
                ? static_cast<uint16_t>((crc << 1) ^ 0x1021u)
                : static_cast<uint16_t>(crc << 1);
    }
    return crc;
}

inline VoiceFileStatus encodeVoiceFile(const VoiceData& voice,
                                       uint8_t* output,
                                       size_t capacity,
                                       size_t& outputLength) {
    outputLength = 0;
    if (output == 0) return VoiceFileStatus::InvalidArgument;
    if (capacity < kVoiceFileSize) return VoiceFileStatus::BufferTooSmall;
    if (!validateVoiceData(voice)) return VoiceFileStatus::InvalidVoice;

    output[0] = 'R'; output[1] = 'D'; output[2] = 'X'; output[3] = 'V';
    output[4] = kVoiceFileVersion;
    output[5] = 0;
    output[6] = static_cast<uint8_t>(kVoicePayloadSize & 0xFFu);
    output[7] = static_cast<uint8_t>((kVoicePayloadSize >> 8) & 0xFFu);
    std::memcpy(output + kVoiceFileHeaderSize, voice.common,
                kVoiceCommonDataSize);
    std::memcpy(output + kVoiceFileHeaderSize + kVoiceCommonDataSize,
                voice.operators, 4 * kVoiceOperatorDataSize);
    const uint16_t crc = voiceFileCrc16(output, kVoiceFileSize - 2);
    output[kVoiceFileSize - 2] = static_cast<uint8_t>(crc >> 8);
    output[kVoiceFileSize - 1] = static_cast<uint8_t>(crc & 0xFFu);
    outputLength = kVoiceFileSize;
    return VoiceFileStatus::Ok;
}

inline VoiceFileStatus decodeVoiceFile(const uint8_t* input,
                                       size_t length,
                                       VoiceData& destination) {
    if (input == 0) return VoiceFileStatus::InvalidArgument;
    if (length != kVoiceFileSize) return VoiceFileStatus::InvalidFormat;
    if (input[0] != 'R' || input[1] != 'D' ||
        input[2] != 'X' || input[3] != 'V' ||
        input[4] != kVoiceFileVersion || input[5] != 0 ||
        input[6] != (kVoicePayloadSize & 0xFFu) ||
        input[7] != ((kVoicePayloadSize >> 8) & 0xFFu))
        return VoiceFileStatus::InvalidFormat;

    const uint16_t expected = voiceFileCrc16(input, kVoiceFileSize - 2);
    const uint16_t received = static_cast<uint16_t>(
        (static_cast<uint16_t>(input[kVoiceFileSize - 2]) << 8) |
        input[kVoiceFileSize - 1]);
    if (expected != received) return VoiceFileStatus::ChecksumMismatch;

    VoiceData candidate{};
    std::memcpy(candidate.common, input + kVoiceFileHeaderSize,
                kVoiceCommonDataSize);
    std::memcpy(candidate.operators,
                input + kVoiceFileHeaderSize + kVoiceCommonDataSize,
                4 * kVoiceOperatorDataSize);
    if (!validateVoiceData(candidate)) return VoiceFileStatus::InvalidVoice;
    destination = candidate;
    return VoiceFileStatus::Ok;
}

} // namespace reface_dx
} // namespace minirefacedx

#endif
