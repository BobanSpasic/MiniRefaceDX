#include "../src/platform/minidexed/reface_dx_file_store.h"

#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

using namespace minirefacedx;
using namespace minirefacedx::reface_dx;
using minirefacedx::platform::minidexed::RefaceDxFileProgramStore;

static VoiceData makeVoice() {
    VoiceData voice{};
    const uint8_t name[10] = {'S','D',' ','S','T','O','R','E',' ','1'};
    std::memcpy(voice.common, name, sizeof(name));
    voice.common[0x0C] = 0x40;
    voice.common[0x0F] = 0x40;
    for (size_t i = 0x19; i <= 0x1C; ++i) voice.common[i] = 0x40;
    for (size_t op = 0; op < 4; ++op) {
        voice.operators[op][0] = 1;
        voice.operators[op][0x0F] = 1;
        voice.operators[op][0x10] = 1;
        voice.operators[op][0x16] = 1;
    }
    return voice;
}

int main() {
    const char* root = "/tmp/minirefacedx-voice-store-test";
    mkdir(root, 0777);
    const char* path = "/tmp/minirefacedx-voice-store-test/B2P5.rdxv";
    const char* temp = "/tmp/minirefacedx-voice-store-test/B2P5.rdxv.tmp";
    const char* backup = "/tmp/minirefacedx-voice-store-test/B2P5.rdxv.bak";
    std::remove(path);
    std::remove(temp);
    std::remove(backup);

    RefaceDxFileProgramStore store(root);
    VoiceData source = makeVoice();
    assert(store.saveProgram(2, 5, source));

    VoiceData loaded{};
    assert(store.loadProgram(2, 5, loaded));
    assert(std::memcmp(&source, &loaded, sizeof(source)) == 0);

    assert(!store.loadProgram(4, 0, loaded));
    assert(!store.saveProgram(0, 8, source));

    FILE* file = std::fopen(path, "r+b");
    assert(file != 0);
    assert(std::fseek(file, 12, SEEK_SET) == 0);
    const int byte = std::fgetc(file);
    assert(byte != EOF);
    assert(std::fseek(file, 12, SEEK_SET) == 0);
    assert(std::fputc(byte ^ 0x01, file) != EOF);
    assert(std::fclose(file) == 0);
    assert(!store.loadProgram(2, 5, loaded));

    assert(store.saveProgram(2, 5, source));
    assert(store.loadProgram(2, 5, loaded));

    // Simulate power loss after the new file was installed but before the
    // previous good backup was cleaned up: recovery must prefer the backup
    // when the primary file fails CRC validation.
    FILE* good = std::fopen(path, "rb");
    FILE* saved = std::fopen(backup, "wb");
    assert(good != 0 && saved != 0);
    uint8_t copy[reface_dx::kVoiceFileSize];
    assert(std::fread(copy, 1, sizeof(copy), good) == sizeof(copy));
    assert(std::fwrite(copy, 1, sizeof(copy), saved) == sizeof(copy));
    std::fclose(good); std::fclose(saved);

    file = std::fopen(path, "r+b");
    assert(file != 0);
    assert(std::fseek(file, 12, SEEK_SET) == 0);
    const int corrupt = std::fgetc(file);
    assert(corrupt != EOF);
    assert(std::fseek(file, 12, SEEK_SET) == 0);
    assert(std::fputc(corrupt ^ 0x01, file) != EOF);
    assert(std::fclose(file) == 0);
    assert(store.loadProgram(2, 5, loaded));
    assert(std::memcmp(&source, &loaded, sizeof(source)) == 0);

    std::remove(path);
    std::remove(temp);
    std::remove(backup);
    rmdir(root);
    return 0;
}
