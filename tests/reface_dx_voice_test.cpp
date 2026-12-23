#include "../src/voice/reface_dx_voice.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <vector>

using namespace minirefacedx::reface_dx;

class RecordingVoiceSink : public VoiceDumpSink {
public:
    std::vector< std::vector<uint8_t> > messages;
    bool accept;
    RecordingVoiceSink() : accept(true) {}
    bool writeSysEx(const uint8_t* data, size_t length) {
        if (!accept) return false;
        messages.push_back(std::vector<uint8_t>(data, data + length));
        return true;
    }
};

static void test_complete_voice_dump() {
    VoiceData voice = {};
    for (size_t i = 0; i < kVoiceCommonDataSize; ++i)
        voice.common[i] = static_cast<uint8_t>((i + 1) & 0x7F);
    for (size_t op = 0; op < 4; ++op)
        for (size_t i = 0; i < kVoiceOperatorDataSize; ++i)
            voice.operators[op][i] = static_cast<uint8_t>((op * 7 + i) & 0x7F);

    RecordingVoiceSink sink;
    assert(emitVoiceDump(0, voice, sink) == Status::Ok);
    assert(sink.messages.size() == 7);

    const Address expectedAddresses[7] = {
        kVoiceBulkHeaderAddress,
        kVoiceCommonAddress,
        {0x31, 0x00, 0x00},
        {0x31, 0x01, 0x00},
        {0x31, 0x02, 0x00},
        {0x31, 0x03, 0x00},
        kVoiceBulkFooterAddress
    };
    const size_t expectedCounts[7] = {4, 42, 32, 32, 32, 32, 4};

    for (size_t i = 0; i < sink.messages.size(); ++i) {
        const std::vector<uint8_t>& m = sink.messages[i];
        assert(validateBulkDump(&m[0], m.size()) == Status::Ok);
        assert(m[8] == expectedAddresses[i].high);
        assert(m[9] == expectedAddresses[i].mid);
        assert(m[10] == expectedAddresses[i].low);
        assert(((static_cast<size_t>(m[5]) << 7) | m[6]) == expectedCounts[i]);
    }

    assert(sink.messages[1].size() == 13 + kVoiceCommonDataSize);
    assert(sink.messages[2].size() == 13 + kVoiceOperatorDataSize);
}

static void test_voice_dump_stops_on_transport_failure() {
    VoiceData voice = {};
    RecordingVoiceSink sink;
    sink.accept = false;
    assert(emitVoiceDump(0, voice, sink) == Status::SinkFailure);
    assert(sink.messages.empty());
}

int main() {
    test_complete_voice_dump();
    test_voice_dump_stops_on_transport_failure();
    return 0;
}
