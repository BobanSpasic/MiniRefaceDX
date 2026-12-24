#include "../src/platform/minidexed/reface_dx_circle_bridge.h"
#include "../src/platform/minidexed/reface_dx_sysex_tx_queue.h"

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

static void drainOne(RefaceDxSysExTxQueue& queue, MidiRecorder& recorder,
                     unsigned expectedCable) {
    uint8_t bytes[RefaceDxSysExTxQueue::kMaxMessageBytes];
    size_t length = 0;
    unsigned cable = 0;
    void* device = 0;
    assert(queue.dequeue(device, cable, bytes, sizeof(bytes), length));
    assert(device == &recorder && cable == expectedCable);
    assert(sendMidi(device, bytes, length, cable));
}

int main() {
    const char* root = "/tmp/minirefacedx-circle-bridge-test";
    mkdir(root, 0777);
    MidiRecorder recorder{};
    RefaceDxSysExTxQueue txQueue;
    RefaceDxQueuedSysExDestination destination{&txQueue, &recorder, 0};
    RefaceDxCircleBridge bridge(enqueueRefaceDxSysEx, root);
    assert(bridge.initialize());

    const uint8_t identity[] = {0xF0,0x7E,0x00,0x06,0x01,0xF7};
    assert(bridge.onSysExBytes(identity, sizeof(identity), &destination, 3, 1000));
    assert(recorder.bytes.empty()); // No MIDI write from the input callback.
    assert(bridge.processPendingMidi(1000) == 1);
    assert(recorder.bytes.empty()); // SysEx reply is queued for MIDI task.
    drainOne(txQueue, recorder, 3);
    assert(recorder.bytes.size() == 15 && recorder.bytes[8] == 0x53);

    recorder.bytes.clear();
    assert(bridge.onMidiStreamBytes(identity, 3, &destination, 3, 1001));
    assert(bridge.onMidiStreamBytes(identity + 3, 3, &destination, 3, 1002));
    assert(bridge.processPendingMidi(1002) == 2);
    drainOne(txQueue, recorder, 3);
    assert(recorder.bytes.size() == 15 && recorder.bytes[8] == 0x53);

    assert(bridge.onMidiMessage(0x90, 60, 100, 1010));
    assert(bridge.onRealtimeByte(0xFE, 1020));
    assert(bridge.processPendingMidi(1020) == 2);
    assert(bridge.processPendingMidi(1319) == 0);
    assert(bridge.processPendingMidi(1320) == 0); // 300 ms Active-sensing timeout.
    assert(bridge.droppedPackets() == 0);

    // A 241-byte Reface DX voice bulk transfer arrives as about 81 USB-MIDI
    // event packets. The callback queue must hold the complete burst.
    for (unsigned i = 0; i < 81; ++i) {
        const uint8_t fragment[3] = {
            static_cast<uint8_t>(i == 0 ? 0xF0 : 0x01),
            0x02,
            static_cast<uint8_t>(i == 80 ? 0xF7 : 0x03)
        };
        assert(bridge.onMidiStreamBytes(fragment, sizeof(fragment),
                                        &destination, 3, 1330 + i));
    }
    assert(bridge.processPendingMidi(1420) == 81);
    assert(bridge.droppedPackets() == 0);
    for (uint32_t i = 0; i < RefaceDxCircleBridge::kQueueCapacity - 1; ++i)
        assert(bridge.onMidiMessage(0xB0, 7, static_cast<uint8_t>(i & 0x7F),
                                    1400 + i));
    assert(!bridge.onMidiMessage(0xB0, 7, 100, 1500));
    assert(bridge.droppedPackets() == 1);
    assert(bridge.processPendingMidi(1500) ==
           RefaceDxCircleBridge::kQueueCapacity - 1);
    assert(!bridge.onSysExBytes(0, 1, &destination, 3, 1600));

    float stereo[128] = {};
    assert(bridge.renderStereo(stereo, 64) == rdx::EngineStatus::Ok);

    std::remove("/tmp/minirefacedx-circle-bridge-test/B0P0.rdxv");
    std::remove("/tmp/minirefacedx-circle-bridge-test/B0P0.rdxv.tmp");
    std::remove("/tmp/minirefacedx-circle-bridge-test/system.rdxs");
    std::remove("/tmp/minirefacedx-circle-bridge-test/system.rdxs.tmp");
    rmdir(root);
    return 0;
}
