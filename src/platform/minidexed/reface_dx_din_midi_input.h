#ifndef MINIREFACEDX_DIN_MIDI_INPUT_H
#define MINIREFACEDX_DIN_MIDI_INPUT_H

#include <cstddef>
#include <cstdint>

namespace minirefacedx {
namespace platform {
namespace minidexed {

// Converts the byte stream from a 31.25 kbit/s DIN MIDI UART into bounded
// bridge events. Safe to use from a polling loop or a UART receive callback.
template <class Bridge>
class RefaceDxDinMidiInput {
public:
    static const size_t kSysExChunkBytes = 128;

    RefaceDxDinMidiInput(Bridge& bridge, void* destination)
        : bridge_(bridge), destination_(destination), runningStatus_(0),
          currentStatus_(0), expectedData_(0), dataCount_(0),
          sysexActive_(false), sysexLength_(0), droppedEvents_(0) {}

    bool feedByte(uint8_t byte, uint32_t nowMs) {
        // MIDI real-time bytes may occur between any two bytes, including
        // inside SysEx, and do not disturb running status or SysEx framing.
        if (byte >= 0xF8)
            return record(bridge_.onRealtimeByte(byte, nowMs));

        if (sysexActive_) {
            if (byte == 0xF7) {
                if (sysexLength_ == kSysExChunkBytes)
                    flushSysEx(nowMs);
                sysex_[sysexLength_++] = byte;
                sysexActive_ = false;
                return flushSysEx(nowMs);
            }
            if (byte < 0x80) {
                if (sysexLength_ == kSysExChunkBytes)
                    flushSysEx(nowMs);
                sysex_[sysexLength_++] = byte;
                if (sysexLength_ == kSysExChunkBytes)
                    return flushSysEx(nowMs);
                return true;
            }

            // Any non-real-time status other than F7 aborts a malformed
            // SysEx stream and is then interpreted as a fresh status byte.
            sysexActive_ = false;
            sysexLength_ = 0;
        }

        if (byte == 0xF0) {
            runningStatus_ = 0;
            currentStatus_ = 0;
            dataCount_ = 0;
            sysexActive_ = true;
            sysex_[0] = byte;
            sysexLength_ = 1;
            return true;
        }

        if (byte & 0x80) {
            dataCount_ = 0;
            if (byte < 0xF0) {
                runningStatus_ = byte;
                currentStatus_ = byte;
                expectedData_ = ((byte & 0xF0) == 0xC0 ||
                                 (byte & 0xF0) == 0xD0) ? 1 : 2;
            } else {
                runningStatus_ = 0;
                currentStatus_ = 0;
                expectedData_ = 0;
            }
            return true;
        }

        if (currentStatus_ == 0) {
            if (runningStatus_ == 0)
                return true;
            currentStatus_ = runningStatus_;
            dataCount_ = 0;
        }

        data_[dataCount_++] = byte;
        if (dataCount_ < expectedData_)
            return true;

        const bool accepted = record(bridge_.onMidiMessage(
            currentStatus_, data_[0], expectedData_ == 2 ? data_[1] : 0,
            nowMs));
        currentStatus_ = runningStatus_;
        dataCount_ = 0;
        return accepted;
    }

    bool flush(uint32_t nowMs) {
        if (!sysexActive_ || sysexLength_ == 0)
            return true;
        return flushSysEx(nowMs);
    }

    uint32_t droppedEvents() const { return droppedEvents_; }
    bool isReceivingSysEx() const { return sysexActive_; }

private:
    bool record(bool accepted) {
        if (!accepted)
            ++droppedEvents_;
        return accepted;
    }

    bool flushSysEx(uint32_t nowMs) {
        if (sysexLength_ == 0)
            return true;
        const bool accepted = record(bridge_.onMidiStreamBytes(
            sysex_, sysexLength_, destination_, 0, nowMs));
        sysexLength_ = 0;
        return accepted;
    }

    Bridge& bridge_;
    void* destination_;
    uint8_t runningStatus_;
    uint8_t currentStatus_;
    uint8_t expectedData_;
    uint8_t dataCount_;
    uint8_t data_[2];
    bool sysexActive_;
    uint8_t sysex_[kSysExChunkBytes];
    size_t sysexLength_;
    uint32_t droppedEvents_;
};

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
