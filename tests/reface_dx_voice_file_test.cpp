#include "../src/voice/reface_dx_voice_file.h"

#include <cassert>
#include <cstdint>
#include <cstring>

using namespace minirefacedx::reface_dx;

static VoiceData makeVoice() {
    VoiceData voice{};
    const uint8_t name[10] = {'F','I','L','E',' ','T','E','S','T',' '};
    std::memcpy(voice.common, name, sizeof(name));
    voice.common[0x0C] = 0x40;
    voice.common[0x0F] = 0x40;
    voice.common[0x19] = 0x40;
    voice.common[0x1A] = 0x40;
    voice.common[0x1B] = 0x40;
    voice.common[0x1C] = 0x40;
    for (size_t op = 0; op < 4; ++op) {
        voice.operators[op][0] = 1;
        voice.operators[op][0x0C] = 0;
        voice.operators[op][0x0D] = 0;
        voice.operators[op][0x0F] = 1;
        voice.operators[op][0x10] = 1;
        voice.operators[op][0x16] = 1;
    }
    return voice;
}

int main() {
    VoiceData source = makeVoice();
    assert(validateVoiceData(source));
    uint8_t file[kVoiceFileSize];
    size_t length = 0;
    assert(encodeVoiceFile(source, file, sizeof(file), length) == VoiceFileStatus::Ok);
    assert(length == kVoiceFileSize && length == 160);
    assert(file[0] == 'R' && file[1] == 'D' && file[2] == 'X' && file[3] == 'V');

    VoiceData decoded{};
    assert(decodeVoiceFile(file, length, decoded) == VoiceFileStatus::Ok);
    assert(std::memcmp(&source, &decoded, sizeof(source)) == 0);

    VoiceData before = decoded;
    file[22] ^= 0x01;
    assert(decodeVoiceFile(file, length, decoded) == VoiceFileStatus::ChecksumMismatch);
    assert(std::memcmp(&before, &decoded, sizeof(before)) == 0);

    file[22] ^= 0x01;
    file[4] = 2;
    assert(decodeVoiceFile(file, length, decoded) == VoiceFileStatus::InvalidFormat);
    file[4] = kVoiceFileVersion;

    assert(decodeVoiceFile(file, length - 1, decoded) == VoiceFileStatus::InvalidFormat);
    assert(encodeVoiceFile(source, file, 10, length) == VoiceFileStatus::BufferTooSmall);
    assert(length == 0);

    source.common[0x10] = 12;
    assert(encodeVoiceFile(source, file, sizeof(file), length) == VoiceFileStatus::InvalidVoice);
    return 0;
}
