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
    bool writeSysEx(const uint8_t* data, size_t length) {
        messages.push_back(std::vector<uint8_t>(data, data + length));
        return true;
    }
};

int main() {
    const char* root = "/tmp/minirefacedx-runtime-test";
    const char* voicePath = "/tmp/minirefacedx-runtime-test/B0P0.rdxv";
    const char* voiceTemp = "/tmp/minirefacedx-runtime-test/B0P0.rdxv.tmp";
    const char* systemPath = "/tmp/minirefacedx-runtime-test/system.rdxs";
    const char* systemTemp = "/tmp/minirefacedx-runtime-test/system.rdxs.tmp";
    mkdir(root, 0777);
    std::remove(voicePath); std::remove(voiceTemp);
    std::remove(systemPath); std::remove(systemTemp);

    TestOutput output;
    {
        RefaceDxRuntime runtime(output, root);
        assert(!runtime.isInitialized());
        assert(runtime.renderStereo(0, 64) == rdx::EngineStatus::NotReady);
        assert(runtime.initialize());
        assert(runtime.isInitialized());
        assert(runtime.storageReady());
        assert(runtime.currentProgram() == 0);

        SystemData system{};
        assert(runtime.copySystemSettings(system));
        assert(system.bytes[0x01] == 0);
        assert(runtime.setReceiveChannel(16));
        assert(runtime.setMidiControlEnabled(true));
        assert(runtime.saveSystemSettings());
        assert(runtime.copySystemSettings(system));
        assert(system.bytes[0x01] == 16 && system.bytes[0x0E] == 1);

        float stereo[384] = {};
        assert(runtime.engine().noteOn(60, 100) == rdx::EngineStatus::Ok);
        assert(runtime.renderStereo(stereo, 192) == rdx::EngineStatus::Ok);
        bool audible = false;
        for (size_t i = 0; i < 384; ++i)
            if (stereo[i] != 0.0f) audible = true;
        assert(audible);

        assert(runtime.saveProgram(17));
        assert(runtime.currentProgram() == 17);
        assert(runtime.selectProgram(0));
        assert(runtime.currentProgram() == 0);

        const uint8_t identity[] = {0xF0,0x7E,0x00,0x06,0x01,0xF7};
        runtime.feedMidiBytes(identity, sizeof(identity));
        assert(output.messages.size() == 1);
        assert(output.messages[0][8] == 0x53);
    }

    TestOutput secondOutput;
    {
        RefaceDxRuntime secondRuntime(secondOutput, root);
        assert(secondRuntime.initialize());
        SystemData restored{};
        assert(secondRuntime.copySystemSettings(restored));
        assert(restored.bytes[0x01] == 16 && restored.bytes[0x0E] == 1);
    }

    std::remove(voicePath); std::remove(voiceTemp);
    std::remove(systemPath); std::remove(systemTemp);
    rmdir(root);
    return 0;
}
