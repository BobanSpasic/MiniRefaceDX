#include "../src/platform/minidexed/reface_dx_callback_output.h"

#include <cassert>
#include <cstdint>
#include <vector>

using namespace minirefacedx::platform::minidexed;

struct Recorder {
    unsigned cable;
    std::vector<uint8_t> bytes;
};

static bool writeCallback(void* context, const uint8_t* bytes,
                          size_t length, unsigned cable) {
    Recorder* recorder = static_cast<Recorder*>(context);
    recorder->cable = cable;
    recorder->bytes.assign(bytes, bytes + length);
    return true;
}

int main() {
    Recorder recorder{};
    CallbackSysExOutput output(writeCallback, &recorder, 2);
    const uint8_t first[] = {0xF0,0x43,0xF7};
    assert(output.writeSysEx(first, sizeof(first)));
    assert(recorder.cable == 2 && recorder.bytes.size() == 3);

    output.setDestination(&recorder, 7);
    const uint8_t second[] = {0xF0,0x7E,0xF7};
    assert(output.writeSysEx(second, sizeof(second)));
    assert(recorder.cable == 7 && recorder.bytes[1] == 0x7E);

    output.setCallback(0);
    assert(!output.writeSysEx(first, sizeof(first)));
    return 0;
}
