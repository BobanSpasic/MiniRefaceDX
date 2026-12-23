#include "../src/platform/minidexed/reface_dx_runtime.h"

#include <cassert>
#include <cstdio>
#include <cstdint>
#include <sys/stat.h>
#include <unistd.h>

using namespace minirefacedx;
using namespace minirefacedx::reface_dx;
using minirefacedx::platform::minidexed::RefaceDxRuntime;

class NullOutput : public SysExOutput {
public:
    bool writeSysEx(const uint8_t*, size_t) { return true; }
};

static long fileSize(const char* path) {
    FILE* file = std::fopen(path, "rb");
    assert(file != 0);
    assert(std::fseek(file, 0, SEEK_END) == 0);
    const long size = std::ftell(file);
    std::fclose(file);
    return size;
}

static bool appendFile(FILE* destination, const char* sourcePath) {
    FILE* source = std::fopen(sourcePath, "rb");
    if (source == 0) return false;
    uint8_t buffer[128];
    bool ok = true;
    size_t count = 0;
    while ((count = std::fread(buffer, 1, sizeof(buffer), source)) != 0)
        if (std::fwrite(buffer, 1, count, destination) != count) {
            ok = false;
            break;
        }
    if (std::ferror(source) != 0) ok = false;
    std::fclose(source);
    return ok;
}

int main() {
    const char* sourceRoot = "/tmp/minirefacedx-syx-source";
    const char* destinationRoot = "/tmp/minirefacedx-syx-destination";
    const char* syxPath = "/tmp/minirefacedx-roundtrip.syx";
    const char* voiceBankPath = "/tmp/minirefacedx-voice-bank.syx";
    const char* systemExport = "/tmp/minirefacedx-system-export.syx";
    const char* voiceExport = "/tmp/minirefacedx-voice-export.syx";
    mkdir(sourceRoot, 0777);
    mkdir(destinationRoot, 0777);
    std::remove(syxPath); std::remove(voiceBankPath);
    std::remove(systemExport); std::remove(voiceExport);

    NullOutput output;
    {
        RefaceDxRuntime source(output, sourceRoot);
        assert(source.initialize());
        assert(source.setReceiveChannel(16));
        assert(source.setMidiControlEnabled(true));
        assert(source.saveSystemSettings());

        const uint8_t algorithmFive[] = {5};
        assert(source.setVoiceParameter({0x30,0x00,0x10},
                                        algorithmFive, 1) == rdx::EngineStatus::Ok);
        assert(source.saveProgram(4));

        const uint8_t algorithmEight[] = {8};
        assert(source.setVoiceParameter({0x30,0x00,0x10},
                                        algorithmEight, 1) == rdx::EngineStatus::Ok);
        assert(source.saveProgram(5));

        assert(source.exportSystemSysEx(systemExport, 0));
        assert(source.exportProgramBankSysEx(voiceBankPath, 4, 2, 0));
        assert(!source.exportProgramBankSysEx(voiceBankPath, 31, 2, 0));
    }

    assert(fileSize(systemExport) == 45);
    assert(fileSize(voiceBankPath) == 482);
    FILE* combined = std::fopen(syxPath, "wb");
    assert(combined != 0);
    assert(appendFile(combined, systemExport));
    assert(appendFile(combined, voiceBankPath));
    assert(std::fclose(combined) == 0);

    {
        RefaceDxRuntime destination(output, destinationRoot);
        assert(destination.initialize());
        size_t imported = 0;
        assert(destination.importSysExFile(syxPath, 4, imported));
        assert(imported == 2);

        VoiceData voice{};
        assert(destination.selectProgram(4));
        assert(destination.copyCurrentVoice(voice));
        assert(voice.common[0x10] == 5);

        assert(destination.selectProgram(5));
        assert(destination.copyCurrentVoice(voice));
        assert(voice.common[0x10] == 8);

        SystemData system{};
        assert(destination.copySystemSettings(system));
        assert(system.bytes[0x01] == 16 && system.bytes[0x0E] == 1);
        assert(destination.exportCurrentVoiceSysEx(voiceExport, 0));
    }

    assert(fileSize(voiceExport) == 241);

    const char* roots[] = {sourceRoot, destinationRoot};
    for (size_t i = 0; i < 2; ++i) {
        char path[160];
        for (uint8_t program = 0; program < 6; ++program) {
            std::snprintf(path, sizeof(path), "%s/B0P%u.rdxv", roots[i], program);
            std::remove(path);
            std::snprintf(path, sizeof(path), "%s/B0P%u.rdxv.tmp", roots[i], program);
            std::remove(path);
        }
        std::snprintf(path, sizeof(path), "%s/system.rdxs", roots[i]); std::remove(path);
        std::snprintf(path, sizeof(path), "%s/system.rdxs.tmp", roots[i]); std::remove(path);
        rmdir(roots[i]);
    }
    std::remove(syxPath); std::remove(voiceBankPath);
    std::remove(systemExport); std::remove(voiceExport);
    return 0;
}
