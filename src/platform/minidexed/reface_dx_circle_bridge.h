/*
 * Thread-safe-enough, bounded Circle callback bridge.
 *
 * MIDI callbacks enqueue fixed-size packets only. The MiniDexed main Process
 * loop calls processPendingMidi() before ProcessSound, so engine state and
 * SysEx transmission are never mutated from an audio callback/USB ISR.
 */
#ifndef MINIREFACEDX_CIRCLE_BRIDGE_H
#define MINIREFACEDX_CIRCLE_BRIDGE_H

#include "reface_dx_runtime.h"
#include "reface_dx_callback_output.h"

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace minirefacedx {
namespace platform {
namespace minidexed {

class RefaceDxCircleBridge {
public:
    static const uint32_t kQueueCapacity = 128;
    static const size_t kMaxPacketBytes = 130;

    explicit RefaceDxCircleBridge(SysExWriteCallback writeCallback,
                                  const char* voiceDirectory = "/reface/voice")
        : output_(writeCallback), runtime_(output_, voiceDirectory),
          head_(0), tail_(0), droppedPackets_(0),
          lastMidiStatus_(reface_dx::MidiAdapterStatus::Ok) {}

    bool initialize() { return runtime_.initialize(); }

    void setMidiOutputDestination(void* device, unsigned cable) {
        output_.setDestination(device, cable);
    }

    bool onMidiMessage(uint8_t status, uint8_t data1, uint8_t data2,
                       uint32_t nowMs) {
        if (status < 0x80 || status >= 0xF0 ||
            data1 > 0x7F || data2 > 0x7F)
            return false;
        MidiPacket packet{};
        packet.kind = PacketChannel;
        packet.length = (status >> 4) == 0xC || (status >> 4) == 0xD ? 2 : 3;
        packet.timestampMs = nowMs;
        packet.bytes[0] = status;
        packet.bytes[1] = data1;
        packet.bytes[2] = data2;
        return enqueue(packet);
    }

    bool onSysExBytes(const uint8_t* bytes, size_t length, void* device,
                      unsigned cable, uint32_t nowMs) {
        if (bytes == 0 || length < 2 || length > kMaxPacketBytes ||
            bytes[0] != 0xF0 || bytes[length - 1] != 0xF7)
            return false;
        return onMidiStreamBytes(bytes, length, device, cable, nowMs);
    }

    // For transports that deliver SysEx in fragments, pass each fragment in
    // order. The underlying stream parser performs the framing/reassembly.
    bool onMidiStreamBytes(const uint8_t* bytes, size_t length, void* device,
                           unsigned cable, uint32_t nowMs) {
        if (bytes == 0 || length == 0 || length > kMaxPacketBytes)
            return false;
        MidiPacket packet{};
        packet.kind = PacketSysEx;
        packet.length = static_cast<uint16_t>(length);
        packet.timestampMs = nowMs;
        packet.device = device;
        packet.cable = cable;
        for (size_t i = 0; i < length; ++i) packet.bytes[i] = bytes[i];
        return enqueue(packet);
    }

    bool onRealtimeByte(uint8_t byte, uint32_t nowMs) {
        if (byte < 0xF8) return false;
        MidiPacket packet{};
        packet.kind = PacketRealtime;
        packet.length = 1;
        packet.timestampMs = nowMs;
        packet.bytes[0] = byte;
        return enqueue(packet);
    }

    // Call from the MiniDexed main Process loop before ProcessSound.
    size_t processPendingMidi(uint32_t nowMs) {
        size_t processed = 0;
        for (;;) {
            const uint32_t tail = tail_.load(std::memory_order_relaxed);
            const uint32_t head = head_.load(std::memory_order_acquire);
            if (tail == head) break;

            const MidiPacket& packet = queue_[tail];
            runtime_.setClockMs(packet.timestampMs);
            if (packet.kind == PacketSysEx) {
                output_.setDestination(packet.device, packet.cable);
                runtime_.feedMidiBytes(packet.bytes, packet.length);
            } else if (packet.kind == PacketRealtime) {
                runtime_.feedMidiByte(packet.bytes[0]);
            } else if (packet.kind == PacketChannel) {
                lastMidiStatus_ = runtime_.onMidiMessage(
                    packet.bytes[0], packet.bytes[1],
                    packet.length >= 3 ? packet.bytes[2] : 0);
            }

            tail_.store((tail + 1) % kQueueCapacity, std::memory_order_release);
            ++processed;
        }
        runtime_.pollActiveSensing(nowMs);
        return processed;
    }

    uint32_t droppedPackets() const {
        return droppedPackets_.load(std::memory_order_relaxed);
    }

    reface_dx::MidiAdapterStatus lastMidiStatus() const {
        return lastMidiStatus_;
    }

    rdx::EngineStatus renderStereo(float* interleaved, uint32_t frames,
                                   float masterGain = 1.0f) {
        return runtime_.renderStereo(interleaved, frames, masterGain);
    }

    rdx::EngineStatus renderMono(float* mono, uint32_t frames,
                                float masterGain = 1.0f) {
        return runtime_.renderMono(mono, frames, masterGain);
    }

    RefaceDxRuntime& runtime() { return runtime_; }

private:
    enum PacketKind {
        PacketChannel,
        PacketRealtime,
        PacketSysEx
    };

    struct MidiPacket {
        PacketKind kind;
        uint16_t length;
        uint32_t timestampMs;
        void* device;
        unsigned cable;
        uint8_t bytes[kMaxPacketBytes];
    };

    bool enqueue(const MidiPacket& packet) {
        // Non-blocking producer lock: safe even if a MIDI source runs in an ISR.
        if (enqueueLock_.test_and_set(std::memory_order_acquire)) {
            droppedPackets_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }
        const uint32_t head = head_.load(std::memory_order_relaxed);
        const uint32_t next = (head + 1) % kQueueCapacity;
        if (next == tail_.load(std::memory_order_acquire)) {
            enqueueLock_.clear(std::memory_order_release);
            droppedPackets_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }
        queue_[head] = packet;
        head_.store(next, std::memory_order_release);
        enqueueLock_.clear(std::memory_order_release);
        return true;
    }

    CallbackSysExOutput output_;
    RefaceDxRuntime runtime_;
    MidiPacket queue_[kQueueCapacity];
    std::atomic<uint32_t> head_;
    std::atomic<uint32_t> tail_;
    std::atomic<uint32_t> droppedPackets_;
    std::atomic_flag enqueueLock_ = ATOMIC_FLAG_INIT;
    reface_dx::MidiAdapterStatus lastMidiStatus_;
};

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
