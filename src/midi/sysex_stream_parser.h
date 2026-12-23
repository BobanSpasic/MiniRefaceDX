/*
 * MiniRefaceDX - portable MIDI SysEx stream framing
 *
 * This file is project-owned code. It implements only MIDI byte-stream
 * framing; it does not interpret Yamaha/Reface DX message addresses,
 * parameter numbers, payload layouts, or checksums.
 */
#ifndef MINIREFACEDX_SYSEX_STREAM_PARSER_H
#define MINIREFACEDX_SYSEX_STREAM_PARSER_H

#include <stddef.h>
#include <stdint.h>

namespace minirefacedx {

class SysExSink {
public:
    virtual ~SysExSink() {}
    virtual void onSysEx(const uint8_t* payload, size_t length) = 0;
    virtual void onRealtime(uint8_t status) = 0;

    enum Error {
        UnexpectedStatus,
        BufferOverflow,
        RestartedBeforeEnd
    };
    virtual void onSysExError(Error error) = 0;
};

/*
 * Incremental MIDI 1.0 byte-stream parser.
 *
 * - SysEx callbacks receive bytes between F0 and F7 (framing bytes excluded).
 * - MIDI real-time bytes (F8..FF) are reported immediately, including when
 *   they occur inside a SysEx message, and do not terminate that message.
 * - A non-real-time status byte inside SysEx aborts the current message.
 * - Capacity is explicit so the platform can choose a bounded memory budget.
 *
 * The class owns its fixed buffer and performs no allocation.
 */
template <size_t Capacity>
class SysExStreamParser {
    static_assert(Capacity > 0, "SysEx buffer capacity must be non-zero");

public:
    explicit SysExStreamParser(SysExSink& sink)
        : sink_(sink), length_(0), inSysEx_(false), discarding_(false) {}

    void reset() {
        length_ = 0;
        inSysEx_ = false;
        discarding_ = false;
    }

    void feed(uint8_t byte) {
        if (byte >= 0xF8) {
            sink_.onRealtime(byte);
            return;
        }

        if (byte == 0xF0) {
            if (inSysEx_) {
                sink_.onSysExError(SysExSink::RestartedBeforeEnd);
            }
            length_ = 0;
            inSysEx_ = true;
            discarding_ = false;
            return;
        }

        if (!inSysEx_) {
            return;
        }

        if (byte == 0xF7) {
            if (!discarding_) {
                sink_.onSysEx(buffer_, length_);
            }
            length_ = 0;
            inSysEx_ = false;
            discarding_ = false;
            return;
        }

        if (byte & 0x80) {
            sink_.onSysExError(SysExSink::UnexpectedStatus);
            length_ = 0;
            inSysEx_ = false;
            discarding_ = false;
            return;
        }

        if (discarding_) {
            return;
        }

        if (length_ == Capacity) {
            sink_.onSysExError(SysExSink::BufferOverflow);
            length_ = 0;
            discarding_ = true;
            return;
        }

        buffer_[length_++] = byte;
    }

    void feed(const uint8_t* bytes, size_t length) {
        if (bytes == 0) {
            return;
        }
        for (size_t i = 0; i < length; ++i) {
            feed(bytes[i]);
        }
    }

    bool isInSysEx() const { return inSysEx_; }
    bool isDiscarding() const { return discarding_; }
    size_t bufferedLength() const { return length_; }

private:
    SysExSink& sink_;
    uint8_t buffer_[Capacity];
    size_t length_;
    bool inSysEx_;
    bool discarding_;
};

} // namespace minirefacedx

#endif
