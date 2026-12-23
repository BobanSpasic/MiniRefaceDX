/*
 * Yamaha Reface DX voice parameter address map.
 *
 * Offsets and ranges follow Yamaha reface CS/DX/CP/YC Data List,
 * Reface DX MIDI Parameter Change Tables (voice common and operator).
 */
#ifndef MINIREFACEDX_REFACE_DX_PARAMETERS_H
#define MINIREFACEDX_REFACE_DX_PARAMETERS_H

#include "../midi/reface_dx_sysex.h"
#include "../voice/reface_dx_voice.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace minirefacedx {
namespace reface_dx {

enum class ParameterStatus {
    Ok,
    InvalidArgument,
    UnsupportedAddress,
    InvalidData
};

inline bool validVoiceCommonValue(size_t offset, uint8_t value) {
    if (offset < 10) return value >= 0x20 && value <= 0x7E;
    if (offset == 0x0C || offset == 0x0F)
        return value >= 0x28 && value <= 0x58;
    if (offset == 0x0D) return value <= 2;
    if (offset == 0x0E) return value <= 0x7F;
    if (offset == 0x10) return value <= 11;
    if (offset == 0x11) return value <= 6;
    if (offset >= 0x12 && offset <= 0x18) return value <= 0x7F;
    if (offset >= 0x19 && offset <= 0x1C)
        return value >= 0x10 && value <= 0x70;
    if (offset == 0x1D || offset == 0x20) return value <= 7;
    if ((offset >= 0x1E && offset <= 0x1F) ||
        (offset >= 0x21 && offset <= 0x22)) return value <= 0x7F;
    return false; // reserved bytes and undefined offsets
}

inline bool validOperatorValue(size_t offset, uint8_t value) {
    if (offset == 0x00 || offset == 0x0F || offset == 0x10 ||
        offset == 0x14 || offset == 0x15)
        return value <= 1;
    if (offset >= 0x01 && offset <= 0x0B) return value <= 0x7F;
    if (offset == 0x0C || offset == 0x0D) return value <= 3;
    if (offset >= 0x0E && offset <= 0x13) return value <= 0x7F;
    if (offset == 0x16) return value <= 0x1F;
    if (offset == 0x17) return value <= 0x63;
    if (offset == 0x18) return value <= 0x7F;
    return false; // three reserved bytes
}

enum class ControlChangeMapStatus {
    Mapped,
    NotMapped,
    InvalidValue
};

inline ControlChangeMapStatus mapRefaceDxControlChange(
    uint8_t controller, uint8_t value, Address& address, uint8_t& parameterValue) {
    if (controller == 80) {
        static const uint8_t upperBounds[11] =
            {11, 21, 32, 42, 53, 64, 74, 85, 95, 106, 116};
        uint8_t algorithm = 0;
        while (algorithm < 11 && value > upperBounds[algorithm]) ++algorithm;
        address = Address{0x30, 0x00, 0x10};
        parameterValue = algorithm;
        return ControlChangeMapStatus::Mapped;
    }

    uint8_t op = 0;
    uint8_t base = 0;
    if (controller >= 85 && controller <= 90) {
        op = 0; base = 85;
    } else if (controller >= 102 && controller <= 107) {
        op = 1; base = 102;
    } else if (controller >= 108 && controller <= 113) {
        op = 2; base = 108;
    } else if (controller >= 114 && controller <= 119) {
        op = 3; base = 114;
    } else {
        return ControlChangeMapStatus::NotMapped;
    }

    const uint8_t index = controller - base;
    const uint8_t offset = static_cast<uint8_t>(0x12 + index);
    if ((index == 4 && value > 0x1F) ||
        (index == 5 && value > 0x63))
        return ControlChangeMapStatus::InvalidValue;
    parameterValue = value;
    if (index == 2 || index == 3)
        parameterValue = value < 64 ? 0 : 1;
    address = Address{0x31, op, offset};
    return ControlChangeMapStatus::Mapped;
}

inline bool validateVoiceData(const VoiceData& voice) {
    for (size_t i = 0; i < sizeof(voice.common); ++i) {
        if (!isSevenBit(voice.common[i])) return false;
        if (i != 0x0A && i != 0x0B && i != 0x23 && i != 0x24 && i != 0x25 &&
            !validVoiceCommonValue(i, voice.common[i])) return false;
    }
    for (size_t op = 0; op < 4; ++op) {
        for (size_t i = 0; i < sizeof(voice.operators[op]); ++i) {
            if (!isSevenBit(voice.operators[op][i])) return false;
            if (i < 0x19 && !validOperatorValue(i, voice.operators[op][i]))
                return false;
        }
    }
    return true;
}

/*
 * Apply one or more contiguous parameter bytes to a raw voice. A request may
 * not cross a block boundary, include reserved bytes, or partially apply:
 * the input is validated in full before any destination byte is changed.
 */
inline ParameterStatus applyVoiceParameterChange(VoiceData& voice,
                                                   const Address& address,
                                                   const uint8_t* data,
                                                   size_t length) {
    if (data == 0 || length == 0) return ParameterStatus::InvalidArgument;
    if (!isValidAddress(address)) return ParameterStatus::InvalidArgument;

    uint8_t* block = 0;
    size_t blockSize = 0;
    size_t start = address.low;
    bool (*validator)(size_t, uint8_t) = 0;

    if (address.high == 0x30 && address.mid == 0x00) {
        block = voice.common;
        blockSize = sizeof(voice.common);
        validator = validVoiceCommonValue;
    } else if (address.high == 0x31 && address.mid <= 3) {
        block = voice.operators[address.mid];
        blockSize = sizeof(voice.operators[address.mid]);
        validator = validOperatorValue;
    } else {
        return ParameterStatus::UnsupportedAddress;
    }

    if (start >= blockSize || length > blockSize - start)
        return ParameterStatus::UnsupportedAddress;

    for (size_t i = 0; i < length; ++i) {
        if (!isSevenBit(data[i]) || !validator(start + i, data[i]))
            return ParameterStatus::InvalidData;
    }

    std::memcpy(block + start, data, length);
    return ParameterStatus::Ok;
}

} // namespace reface_dx
} // namespace minirefacedx

#endif
