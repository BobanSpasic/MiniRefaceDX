#include "../src/platform/minidexed/reface_dx_runtime.h"

#include <cassert>
#include <cstdio>
#include <cstdint>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

using namespace minirefacedx;
using namespace minirefacedx::reface_dx;
using minirefacedx::platform::minidexed::RefaceDxRuntime;

class TestOutput : public SysExOutput {
public:
    std::vector< std::vector<uint8_t> > messages;
    bool writeSysEx(const uint8_t* bytes, size_t length) {
        messages.push_back(std::vector<uint8_t>(bytes, bytes + length));
        return true;
    }
};

static long fileSize(const char* path) {
    FILE* file = std::fopen(path, "rb");
    assert(file != 0);
    assert(std::fseek(file, 0, SEEK_END) == 0);
    const long size = std::ftell(file);
    std::fclose(file);
    return size;
}

int main() {
    const char* sourceRoot = "/tmp/minirefacedx-syx-source";
    const char* destinationRoot = "/tmp/minirefacedx-syx-destination";
    const char* syxPath = "/tmp/minirefacedx-roundtrip.syx";
    const char* voiceExport = "/tmp/minirefacedx-voice-export.syx";
    const char* systemExport = "/tmp/minirefacedx-system-export.syx";
    mkdir(sourceRoot, 0777);
    mkdir(destinationRoot, 0777);
    std::remove(syxPath); std::remove(voiceExport); std::remove(systemExport);

    TestOutput output;
    {
        RefaceDxRuntime source(output, sourceRoot);
        assert(source.initialize());
        assert(source.setReceiveChannel(16));
        assert(source.setMidiControlEnabled(true));
        assert(source.saveSystemSettings());

        const uint8_t algorithmFive[] = {5};
        assert(source.setVoiceParameter({0x30,0x00,0x10},
                                        algorithmFive, 1) == rdx::EngineStatus::Ok);
        assert(source.transmitSystemDump(0));
        assert(source.transmitVoiceDump(0));

        const uint8_t algorithmEight[] = {8};
        assert(source.setVoiceParameter({0x30,0x00,0x10},
                                        algorithmEight, 1) == rdx::EngineStatus::Ok);
        assert(source.transmitVoiceDump(0));
    }

    assert(output.messages.size() == 15);
    FILE* syx = std::fopen(syxPath, "wb");
    assert(syx != 0);
    for (size_t i = 0; i < output.messages.size(); ++i)
        assert(std::fwrite(&output.messages[i][0], 1,
                           output.messages[i].size(), syx) ==
               output.messages[i].size());
    assert(std::fclose(syx) == 0);

    TestOutput destinationOutput;
    {
        RefaceDxRuntime destination(destinationOutput, destinationRoot);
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
        assert(destination.exportSystemSysEx(systemExport, 0));
    }

    assert(fileSize(voiceExport) == 241);
    assert(fileSize(systemExport) == 45);

    const char* roots[] = {sourceRoot, destinationRoot};
    for (size_t i = 0; i < 2; ++i) {
        char path[160];
        std::snprintf(path, sizeof(path), "%s/B0P0.rdxv", roots[i]); std::remove(path);
        std::snprintf(path, sizeof(path), "%s/B0P4.rdxv", roots[i]); std::remove(path);
        std::snprintf(path, sizeof(path), "%s/B0P5.rdxv", roots[i]); std::remove(path);
        std::snprintf(path, sizeof(path), "%s/system.rdxs", roots[i]); std::remove(path);
        std::snprintf(path, sizeof(path), "%s/B0P0.rdxv.tmp", roots[i]); std::remove(path);
        std::snprintf(path, sizeof(path), "%s/system.rdxs.tmp", roots[i]); std::remove(path);
        rmdir(roots[i]);
    }
    std::remove(syxPath); std::remove(voiceExport); std::remove(systemExport);
    return 0;
}
