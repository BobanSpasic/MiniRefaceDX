#include "../src/platform/minidexed/reface_dx_sysex_tx_queue.h"

#include <cassert>
#include <cstdint>
#include <cstring>

using namespace minirefacedx::platform::minidexed;

int main() {
    RefaceDxSysExTxQueue queue;
    int deviceA = 1;
    int deviceB = 2;
    const uint8_t first[] = {0xF0,0x43,0x01,0xF7};
    const uint8_t second[] = {0xF0,0x7E,0x7F,0xF7};
    assert(queue.enqueue(&deviceA, 1, first, sizeof(first), 42));
    assert(queue.enqueue(&deviceB, 3, second, sizeof(second)));

    uint8_t output[RefaceDxSysExTxQueue::kMaxMessageBytes];
    size_t length = 0;
    unsigned cable = 0;
    void* device = 0;
    uint32_t generation = 0;
    assert(queue.dequeue(device, cable, output, sizeof(output), length, generation));
    assert(device == &deviceA && cable == 1 && length == sizeof(first));
    assert(generation == 42);
    assert(std::memcmp(output, first, length) == 0);
    assert(queue.dequeue(device, cable, output, sizeof(output), length));
    assert(device == &deviceB && cable == 3 && length == sizeof(second));
    assert(!queue.dequeue(device, cable, output, sizeof(output), length));

    RefaceDxQueuedSysExDestination destination{&queue, &deviceA, 7};
    assert(enqueueRefaceDxSysEx(&destination, first, sizeof(first), 7));
    assert(queue.dequeue(device, cable, output, sizeof(output), length, generation));
    assert(device == &deviceA && cable == 7 && generation == 7);
    assert(!enqueueRefaceDxSysEx(0, first, sizeof(first), 0));
    assert(!queue.enqueue(&deviceA, 0, first, RefaceDxSysExTxQueue::kMaxMessageBytes + 1));

    for (uint32_t i = 0; i < RefaceDxSysExTxQueue::kCapacity - 1; ++i)
        assert(queue.enqueue(&deviceA, i, first, sizeof(first)));
    assert(!queue.enqueue(&deviceA, 0, first, sizeof(first)));
    assert(queue.droppedMessages() == 1);
    for (uint32_t i = 0; i < RefaceDxSysExTxQueue::kCapacity - 1; ++i)
        assert(queue.dequeue(device, cable, output, sizeof(output), length));
    assert(!queue.dequeue(device, cable, output, sizeof(output), length));
    return 0;
}
