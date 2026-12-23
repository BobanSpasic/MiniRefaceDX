#include "../src/voice/reface_dx_parameters.h"

#include <cassert>
#include <cstdint>
#include <cstring>

using namespace minirefacedx::reface_dx;

int main() {
    VoiceData voice{};
    const uint8_t name[] = {'M','I','N','I','D','X',' ',' ',' ','1'};
    assert(applyVoiceParameterChange(voice, {0x30,0x00,0x00},
                                     name, sizeof(name)) == ParameterStatus::Ok);
    assert(std::memcmp(voice.common, name, sizeof(name)) == 0);

    const uint8_t common[] = {0x40, 0x02, 0x7F, 0x40, 0x06};
    assert(applyVoiceParameterChange(voice, {0x30,0x00,0x0C},
                                     common, sizeof(common)) == ParameterStatus::Ok);
    assert(voice.common[0x0C] == 0x40);
    assert(voice.common[0x10] == 0x06);

    const uint8_t op[] = {1, 127, 126, 125, 124, 123, 122, 121, 120};
    assert(applyVoiceParameterChange(voice, {0x31,0x02,0x00},
                                     op, sizeof(op)) == ParameterStatus::Ok);
    assert(voice.operators[2][0] == 1);
    assert(voice.operators[2][8] == 120);

    VoiceData before = voice;
    const uint8_t badAlgorithm[] = {12};
    assert(applyVoiceParameterChange(voice, {0x30,0x00,0x10},
                                     badAlgorithm, 1) == ParameterStatus::InvalidData);
    assert(std::memcmp(&voice, &before, sizeof(voice)) == 0);

    const uint8_t reserved[] = {0};
    assert(applyVoiceParameterChange(voice, {0x30,0x00,0x0A},
                                     reserved, 1) == ParameterStatus::InvalidData);
    assert(applyVoiceParameterChange(voice, {0x31,0x00,0x19},
                                     reserved, 1) == ParameterStatus::InvalidData);

    const uint8_t cross[] = {0,0};
    assert(applyVoiceParameterChange(voice, {0x30,0x00,0x25},
                                     cross, 2) == ParameterStatus::UnsupportedAddress);
    assert(applyVoiceParameterChange(voice, {0x30,0x01,0x00},
                                     reserved, 1) == ParameterStatus::UnsupportedAddress);

    for (size_t i = 0x19; i <= 0x1C; ++i) voice.common[i] = 0x40;
    Address ccAddress = {0,0,0};
    uint8_t ccValue = 0;
    assert(mapRefaceDxControlChange(80, 11, ccAddress, ccValue) ==
           ControlChangeMapStatus::Mapped);
    assert(ccAddress.high == 0x30 && ccAddress.low == 0x10 && ccValue == 0);
    assert(mapRefaceDxControlChange(80, 12, ccAddress, ccValue) ==
           ControlChangeMapStatus::Mapped && ccValue == 1);
    assert(mapRefaceDxControlChange(87, 64, ccAddress, ccValue) ==
           ControlChangeMapStatus::Mapped && ccAddress.high == 0x31 &&
           ccAddress.mid == 0 && ccAddress.low == 0x14 && ccValue == 1);
    assert(mapRefaceDxControlChange(88, 63, ccAddress, ccValue) ==
           ControlChangeMapStatus::Mapped && ccValue == 0);
    assert(mapRefaceDxControlChange(89, 32, ccAddress, ccValue) ==
           ControlChangeMapStatus::InvalidValue);
    assert(validateVoiceData(voice));
    VoiceData invalidVoice = voice;
    invalidVoice.common[0x10] = 12;
    assert(!validateVoiceData(invalidVoice));

    const uint8_t detune[] = {0x7F};
    assert(applyVoiceParameterChange(voice, {0x31,0x03,0x18},
                                     detune, 1) == ParameterStatus::Ok);
    const uint8_t coarseBad[] = {0x20};
    assert(applyVoiceParameterChange(voice, {0x31,0x03,0x16},
                                     coarseBad, 1) == ParameterStatus::InvalidData);
    return 0;
}
