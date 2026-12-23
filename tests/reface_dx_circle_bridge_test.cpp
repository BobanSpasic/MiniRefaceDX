#include "../src/platform/minidexed/reface_dx_circle_bridge.h"

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

using namespace minirefacedx;
using namespace minirefacedx::platform::minidexed;

struct MidiRecorder {
    unsigned cable;
    std::vector<uint8_t> bytes;
};

static bool sendMidi(void* context, const uint8_t* bytes,
                     size_t length, unsigned cable) {
    MidiRecorder* recorder = static_cast<MidiRecorder*>(context);
    recorder->cable = cable;
    recorder->bytes.assign(bytes, bytes + length);
    return true;
}

int main() {
    const char* root = "/tmp/minirefacedx-circle-bridge-test";
    mkdir(root, 0777);
    MidiRecorder recorder{};
    RefaceDxCircleBridge bridge(sendMidi, root);
    assert(bridge.initialize());

    const uint8_t identity[] = {0xF0,0x7E,0x00,0x06,0x01,0xF7};
    assert(bridge.onSysExBytes(identity, sizeof(identity), &recorder, 3, 1000));
    assert(recorder.bytes.empty()); // Callback only queues; dispatch is deferred.
    assert(bridge.processPendingMidi(1000) == 1);
    assert(recorder.cable == 3);
    assert(recorder.bytes.size() == 15 && recorder.bytes[8] == 0x53);

    assert(bridge.onMidiMessage(0x90, 60, 100, 1010));
    assert(bridge.onRealtimeByte(0xFE, 1020));
    assert(bridge.processPendingMidi(1020) == 2);
    assert(bridge.processPendingMidi(1369) == 0);
    assert(bridge.processPendingMidi(1370) == 0); // Active-sensing timeout.
    assert(bridge.droppedPackets() == 0);
    assert(!bridge.onSysExBytes(0, 1, &recorder, 3, 1400));

    float stereo[128] = {};
    assert(bridge.renderStereo(stereo, 64) == rdx::EngineStatus::Ok);

    std::remove("/tmp/minirefacedx-circle-bridge-test/B0P0.rdxv");
    std::remove("/tmp/minirefacedx-circle-bridge-test/B0P0.rdxv.tmp");
    std::remove("/tmp/minirefacedx-circle-bridge-test/system.rdxs");
    std::remove("/tmp/minirefacedx-circle-bridge-test/system.rdxs.tmp");
    rmdir(root);
    return 0;
}
