/*
 * Reface DX 32-byte system-common parameter block.
 *
 * Addresses and ranges follow the Yamaha Reface DX MIDI Data Table.
 */
#ifndef MINIREFACEDX_REFACE_DX_SYSTEM_H
#define MINIREFACEDX_REFACE_DX_SYSTEM_H

#include "../midi/reface_dx_sysex.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace minirefacedx {
namespace reface_dx {

static const size_t kSystemDataSize = 32;

struct SystemData {
    uint8_t bytes[kSystemDataSize];
};

inline void makeDefaultSystemData(SystemData& system) {
    system = SystemData{};
    system.bytes[0x06] = 1;
    system.bytes[0x07] = 0x40;
    system.bytes[0x0A] = 32;
    system.bytes[0x0C] = 1;
    system.bytes[0x0D] = 1;
}

enum class SystemParameterStatus {
    Ok,
    InvalidArgument,
    UnsupportedAddress,
    InvalidData
};

inline size_t systemParameterSize(uint8_t offset) {
    if (offset == 0x02) return 4; // Master Tune
    if (offset == 0x08) return 2; // Tempo MSB/LSB
    if (offset <= 0x0E) return 1;
    return 0;
}

inline bool validSystemValue(size_t offset, uint8_t value) {
    if (offset == 0x00) return value <= 0x0F || value == 0x7F;
    if (offset == 0x01) return value <= 0x10;
    if (offset == 0x02) return value == 0;
    if (offset == 0x03) return value <= 0x07;
    if (offset == 0x04 || offset == 0x05) return value <= 0x0F;
    if (offset == 0x06) return value <= 1;
    if (offset == 0x07) return value >= 0x34 && value <= 0x4C;
    if (offset == 0x08) return value <= 2;
    if (offset == 0x09) return value <= 0x7F;
    if (offset == 0x0A) return value <= 0x3F;
    if (offset >= 0x0B && offset <= 0x0E) return value <= 1;
    return false;
}

inline bool validateSystemData(const SystemData& system) {
    for (size_t i = 0; i < kSystemDataSize; ++i) {
        if (!isSevenBit(system.bytes[i])) return false;
        if (i <= 0x0E && !validSystemValue(i, system.bytes[i]))
            return false;
    }
    return true;
}

inline SystemParameterStatus applySystemParameterChange(
    SystemData& system, const Address& address,
    const uint8_t* data, size_t length) {
    if (data == 0 || length == 0 || !isValidAddress(address))
        return SystemParameterStatus::InvalidArgument;
    if (address.high != 0x00 || address.mid != 0x00)
        return SystemParameterStatus::UnsupportedAddress;
    const size_t start = address.low;
    if (start >= kSystemDataSize || length > kSystemDataSize - start)
        return SystemParameterStatus::UnsupportedAddress;
    for (size_t i = 0; i < length; ++i) {
        if (!isSevenBit(data[i]) || !validSystemValue(start + i, data[i]))
            return SystemParameterStatus::InvalidData;
    }
    std::memcpy(system.bytes + start, data, length);
    return SystemParameterStatus::Ok;
}

inline bool readSystemParameter(const SystemData& system,
                                const Address& address,
                                const uint8_t*& data, size_t& length) {
    data = 0;
    length = 0;
    if (address.high != 0x00 || address.mid != 0x00 ||
        !isValidAddress(address))
        return false;
    length = systemParameterSize(address.low);
    if (length == 0 || address.low + length > kSystemDataSize)
        return false;
    for (size_t i = 0; i < length; ++i)
        if (!validSystemValue(address.low + i, system.bytes[address.low + i]))
            return false;
    data = system.bytes + address.low;
    return true;
}

} // namespace reface_dx
} // namespace minirefacedx

#endif
