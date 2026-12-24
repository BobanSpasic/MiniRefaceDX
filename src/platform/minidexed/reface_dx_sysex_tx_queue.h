/*
 * Bounded SysEx transmit queue for Circle/MiniDexed.
 * Enqueue from MIDI/control processing; dequeue on the MIDI transmit task.
 */
#ifndef MINIREFACEDX_REFACE_DX_SYSEX_TX_QUEUE_H
#define MINIREFACEDX_REFACE_DX_SYSEX_TX_QUEUE_H

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace minirefacedx {
namespace platform {
namespace minidexed {

class RefaceDxSysExTxQueue {
public:
    static const uint32_t kCapacity = 16;
    static const size_t kMaxMessageBytes = 130;

    RefaceDxSysExTxQueue() : head_(0), tail_(0), dropped_(0) {}

    bool enqueue(void* device, unsigned cable,
                 const uint8_t* bytes, size_t length, uint32_t generation = 0) {
        if (device == 0 || bytes == 0 || length == 0 ||
            length > kMaxMessageBytes)
            return false;
        if (producerLock_.test_and_set(std::memory_order_acquire)) {
            dropped_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }
        const uint32_t head = head_.load(std::memory_order_relaxed);
        const uint32_t next = (head + 1) % kCapacity;
        if (next == tail_.load(std::memory_order_acquire)) {
            producerLock_.clear(std::memory_order_release);
            dropped_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }
        Packet& packet = packets_[head];
        packet.device = device;
        packet.generation = generation;
        packet.cable = cable;
        packet.length = static_cast<uint16_t>(length);
        for (size_t i = 0; i < length; ++i) packet.bytes[i] = bytes[i];
        head_.store(next, std::memory_order_release);
        producerLock_.clear(std::memory_order_release);
        return true;
    }

    bool dequeue(void*& device, unsigned& cable,
                 uint8_t* output, size_t capacity, size_t& length) {
        uint32_t ignoredGeneration = 0;
        return dequeue(device, cable, output, capacity, length, ignoredGeneration);
    }

    bool dequeue(void*& device, unsigned& cable,
                 uint8_t* output, size_t capacity, size_t& length,
                 uint32_t& generation) {
        length = 0;
        const uint32_t tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_.load(std::memory_order_acquire) ||
            output == 0)
            return false;
        const Packet& packet = packets_[tail];
        if (capacity < packet.length) return false;
        device = packet.device;
        generation = packet.generation;
        cable = packet.cable;
        length = packet.length;
        for (size_t i = 0; i < length; ++i) output[i] = packet.bytes[i];
        tail_.store((tail + 1) % kCapacity, std::memory_order_release);
        return true;
    }

    uint32_t droppedMessages() const {
        return dropped_.load(std::memory_order_relaxed);
    }

private:
    struct Packet {
        void* device;
        uint32_t generation;
        unsigned cable;
        uint16_t length;
        uint8_t bytes[kMaxMessageBytes];
    };

    Packet packets_[kCapacity];
    std::atomic<uint32_t> head_;
    std::atomic<uint32_t> tail_;
    std::atomic<uint32_t> dropped_;
    std::atomic_flag producerLock_ = ATOMIC_FLAG_INIT;
};

struct RefaceDxQueuedSysExDestination {
    RefaceDxSysExTxQueue* queue;
    void* device;
    uint32_t generation;
};

inline bool enqueueRefaceDxSysEx(void* context, const uint8_t* bytes,
                                 size_t length, unsigned cable) {
    RefaceDxQueuedSysExDestination* destination =
        static_cast<RefaceDxQueuedSysExDestination*>(context);
    return destination != 0 && destination->queue != 0 &&
           destination->queue->enqueue(destination->device, cable, bytes, length,
                                    destination->generation);
}

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
