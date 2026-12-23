/*
 * Callback-backed SysEx transmitter bridge for Circle MIDI devices.
 *
 * The MiniDexed integration supplies a function that enqueues bytes on the
 * active CMIDIDevice::Send implementation. The current source device/cable
 * can be changed for each incoming SysEx message.
 */
#ifndef MINIREFACEDX_CALLBACK_SYSEX_OUTPUT_H
#define MINIREFACEDX_CALLBACK_SYSEX_OUTPUT_H

#include "../../midi/reface_dx_sysex_handler.h"

namespace minirefacedx {
namespace platform {
namespace minidexed {

typedef bool (*SysExWriteCallback)(void* context, const uint8_t* bytes,
                                   size_t length, unsigned cable);

class CallbackSysExOutput : public reface_dx::SysExOutput {
public:
    CallbackSysExOutput(SysExWriteCallback callback = 0,
                        void* context = 0, unsigned cable = 0)
        : callback_(callback), context_(context), cable_(cable) {}

    void setDestination(void* context, unsigned cable) {
        context_ = context;
        cable_ = cable;
    }

    void setCallback(SysExWriteCallback callback) { callback_ = callback; }

    bool writeSysEx(const uint8_t* bytes, size_t length) override {
        return callback_ != 0 && bytes != 0 && length != 0 &&
               callback_(context_, bytes, length, cable_);
    }

private:
    SysExWriteCallback callback_;
    void* context_;
    unsigned cable_;
};

} // namespace minidexed
} // namespace platform
} // namespace minirefacedx

#endif
