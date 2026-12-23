#include "../src/voice/reface_dx_system_file.h"

#include <cassert>
#include <cstdint>
#include <cstring>

using namespace minirefacedx::reface_dx;

int main() {
    SystemData source;
    makeDefaultSystemData(source);
    source.bytes[0x01] = 16;
    source.bytes[0x0E] = 1;
    uint8_t bytes[kSystemFileSize];
    size_t length = 0;
    assert(encodeSystemFile(source, bytes, sizeof(bytes), length) == SystemFileStatus::Ok);
    assert(length == 42);
    assert(bytes[0] == 'R' && bytes[1] == 'D' && bytes[2] == 'X' && bytes[3] == 'S');

    SystemData decoded{};
    assert(decodeSystemFile(bytes, length, decoded) == SystemFileStatus::Ok);
    assert(std::memcmp(&source, &decoded, sizeof(source)) == 0);

    SystemData before = decoded;
    bytes[12] ^= 1;
    assert(decodeSystemFile(bytes, length, decoded) == SystemFileStatus::ChecksumMismatch);
    assert(std::memcmp(&before, &decoded, sizeof(before)) == 0);
    bytes[12] ^= 1;
    bytes[4] = 2;
    assert(decodeSystemFile(bytes, length, decoded) == SystemFileStatus::InvalidFormat);
    assert(encodeSystemFile(source, bytes, 10, length) == SystemFileStatus::BufferTooSmall);
    return 0;
}
