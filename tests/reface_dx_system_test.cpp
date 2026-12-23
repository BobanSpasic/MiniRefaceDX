#include "../src/voice/reface_dx_system.h"

#include <cassert>
#include <cstdint>
#include <cstring>

using namespace minirefacedx::reface_dx;

int main() {
    SystemData system{};
    system.bytes[0x06] = 1;
    system.bytes[0x07] = 0x40;
    system.bytes[0x0A] = 32;
    assert(validateSystemData(system));

    const uint8_t rx[] = {0x10};
    assert(applySystemParameterChange(system, {0x00,0x00,0x01},
                                      rx, 1) == SystemParameterStatus::Ok);
    const uint8_t tune[] = {0, 7, 15, 15};
    assert(applySystemParameterChange(system, {0x00,0x00,0x02},
                                      tune, 4) == SystemParameterStatus::Ok);
    const uint8_t tempo[] = {2, 127};
    assert(applySystemParameterChange(system, {0x00,0x00,0x08},
                                      tempo, 2) == SystemParameterStatus::Ok);
    assert(validateSystemData(system));

    const uint8_t* data = 0;
    size_t length = 0;
    assert(readSystemParameter(system, {0x00,0x00,0x02}, data, length));
    assert(length == 4 && data[1] == 7 && data[3] == 15);
    assert(readSystemParameter(system, {0x00,0x00,0x08}, data, length));
    assert(length == 2 && data[0] == 2 && data[1] == 127);

    SystemData before = system;
    const uint8_t badChannel[] = {0x11};
    assert(applySystemParameterChange(system, {0x00,0x00,0x01},
                                      badChannel, 1) == SystemParameterStatus::InvalidData);
    assert(std::memcmp(&before, &system, sizeof(system)) == 0);
    assert(!readSystemParameter(system, {0x00,0x00,0x0F}, data, length));
    assert(applySystemParameterChange(system, {0x30,0x00,0x00},
                                      rx, 1) == SystemParameterStatus::UnsupportedAddress);
    return 0;
}
