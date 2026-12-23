/*
 * MiniRefaceDX - bridge between Yamaha's raw voice blocks and the imported
 * RDX engine's packed patch structures.
 *
 * This layer deliberately validates MIDI's 7-bit transport constraint only.
 * Yamaha parameter-specific ranges and reserved-field semantics are handled
 * by a separate semantic validation layer.
 */
#ifndef MINIREFACEDX_RDX_VOICE_ADAPTER_H
#define MINIREFACEDX_RDX_VOICE_ADAPTER_H

#include "RDX_Types.h"
#include "../../voice/reface_dx_voice.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace minirefacedx {
namespace rdx {

enum class VoiceAdapterStatus {
    Ok,
    InvalidSevenBitData
};

static_assert(sizeof(RDX_Common) == reface_dx::kVoiceCommonDataSize,
              "RDX common patch layout must match Yamaha voice-common block");
static_assert(sizeof(RDX_OpParams) == reface_dx::kVoiceOperatorDataSize,
              "RDX operator layout must match Yamaha operator block");
static_assert(sizeof(RDX_Patch) ==
                  reface_dx::kVoiceCommonDataSize +
                  4 * reface_dx::kVoiceOperatorDataSize,
              "RDX patch must be exactly the five Yamaha voice data blocks");

inline bool isSevenBitBlock(const uint8_t* data, size_t length) {
    if (data == 0 && length != 0) return false;
    for (size_t i = 0; i < length; ++i)
        if ((data[i] & 0x80u) != 0) return false;
    return true;
}

inline VoiceAdapterStatus decodeVoiceData(const reface_dx::VoiceData& source,
                                          RDX_Patch& destination) {
    if (!isSevenBitBlock(source.common, sizeof(source.common)))
        return VoiceAdapterStatus::InvalidSevenBitData;
    for (size_t op = 0; op < 4; ++op)
        if (!isSevenBitBlock(source.operators[op], sizeof(source.operators[op])))
            return VoiceAdapterStatus::InvalidSevenBitData;

    RDX_Patch candidate{};
    std::memcpy(&candidate.common, source.common, sizeof(source.common));
    for (size_t op = 0; op < 4; ++op)
        std::memcpy(&candidate.ops[op], source.operators[op],
                    sizeof(source.operators[op]));
    destination = candidate;
    return VoiceAdapterStatus::Ok;
}

inline VoiceAdapterStatus encodeVoiceData(const RDX_Patch& source,
                                          reface_dx::VoiceData& destination) {
    const uint8_t* common = reinterpret_cast<const uint8_t*>(&source.common);
    if (!isSevenBitBlock(common, sizeof(source.common)))
        return VoiceAdapterStatus::InvalidSevenBitData;
    for (size_t op = 0; op < 4; ++op) {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&source.ops[op]);
        if (!isSevenBitBlock(bytes, sizeof(source.ops[op])))
            return VoiceAdapterStatus::InvalidSevenBitData;
    }

    reface_dx::VoiceData candidate{};
    std::memcpy(candidate.common, &source.common, sizeof(candidate.common));
    for (size_t op = 0; op < 4; ++op)
        std::memcpy(candidate.operators[op], &source.ops[op],
                    sizeof(candidate.operators[op]));
    destination = candidate;
    return VoiceAdapterStatus::Ok;
}

} // namespace rdx
} // namespace minirefacedx

#endif
