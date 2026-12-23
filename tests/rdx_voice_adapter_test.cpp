#include "../src/engine/rdx/rdx_voice_adapter.h"

#include <cassert>
#include <cstdint>
#include <cstring>

using namespace minirefacedx;

int main() {
    reface_dx::VoiceData raw{};
    for (size_t i = 0; i < sizeof(raw.common); ++i)
        raw.common[i] = static_cast<uint8_t>((i * 3u) & 0x7Fu);
    for (size_t op = 0; op < 4; ++op)
        for (size_t i = 0; i < sizeof(raw.operators[op]); ++i)
            raw.operators[op][i] = static_cast<uint8_t>((op * 19u + i) & 0x7Fu);

    RDX_Patch patch{};
    assert(rdx::decodeVoiceData(raw, patch) == rdx::VoiceAdapterStatus::Ok);

    reface_dx::VoiceData encoded{};
    assert(rdx::encodeVoiceData(patch, encoded) == rdx::VoiceAdapterStatus::Ok);
    assert(std::memcmp(&raw, &encoded, sizeof(raw)) == 0);

    const RDX_Patch before = patch;
    raw.operators[2][7] = 0x80;
    assert(rdx::decodeVoiceData(raw, patch) ==
           rdx::VoiceAdapterStatus::InvalidSevenBitData);
    assert(std::memcmp(&patch, &before, sizeof(patch)) == 0);

    raw.operators[2][7] = 0x07;
    patch.ops[1].reserved[1] = 0x80;
    assert(rdx::encodeVoiceData(patch, encoded) ==
           rdx::VoiceAdapterStatus::InvalidSevenBitData);
    return 0;
}
