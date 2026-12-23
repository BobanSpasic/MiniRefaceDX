/*
 * MiniRefaceDX - raw Reface DX voice block model and bulk-dump serializer.
 *
 * The arrays represent Yamaha's documented 38-byte voice-common block and
 * four 28-byte operator blocks. This layer intentionally keeps fields raw:
 * semantic parameter decoding and value-range validation are separate work.
 */
#ifndef MINIREFACEDX_REFACE_DX_VOICE_H
#define MINIREFACEDX_REFACE_DX_VOICE_H

#include "../midi/reface_dx_sysex.h"

namespace minirefacedx {
namespace reface_dx {

struct VoiceData {
    uint8_t common[kVoiceCommonDataSize];
    uint8_t operators[4][kVoiceOperatorDataSize];
};

class VoiceDumpSink {
public:
    virtual ~VoiceDumpSink() {}
    virtual bool writeSysEx(const uint8_t* message, size_t length) = 0;
};

inline Status emitVoiceBlock(uint8_t deviceNumber,
                             const Address& address,
                             const uint8_t* data, size_t dataLength,
                             VoiceDumpSink& sink) {
    uint8_t message[13 + kVoiceCommonDataSize];
    size_t messageLength = 0;
    const Status status = buildBulkDump(deviceNumber, address, data, dataLength,
                                        message, sizeof(message), messageLength);
    if (status != Status::Ok) return status;
    return sink.writeSysEx(message, messageLength) ? Status::Ok : Status::UnsupportedMessage;
}

/*
 * Emit a complete voice as six consecutive Yamaha bulk blocks:
 * header, voice common, operator 1, operator 2, operator 3, operator 4, footer.
 * The header/footer are distinct blocks; the six messages are not concatenated
 * into one SysEx packet. A transport adapter decides how to schedule writes.
 */
inline Status emitVoiceDump(uint8_t deviceNumber,
                            const VoiceData& voice,
                            VoiceDumpSink& sink) {
    Status status = emitVoiceBlock(deviceNumber, kVoiceBulkHeaderAddress,
                                   0, 0, sink);
    if (status != Status::Ok) return status;

    status = emitVoiceBlock(deviceNumber, kVoiceCommonAddress,
                            voice.common, kVoiceCommonDataSize, sink);
    if (status != Status::Ok) return status;

    for (uint8_t op = 0; op < 4; ++op) {
        Address address;
        if (!voiceOperatorAddress(op, address)) return Status::InvalidAddress;
        status = emitVoiceBlock(deviceNumber, address,
                                voice.operators[op], kVoiceOperatorDataSize, sink);
        if (status != Status::Ok) return status;
    }

    return emitVoiceBlock(deviceNumber, kVoiceBulkFooterAddress, 0, 0, sink);
}

} // namespace reface_dx
} // namespace minirefacedx

#endif
