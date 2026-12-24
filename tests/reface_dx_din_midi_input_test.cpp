#include "../src/platform/minidexed/reface_dx_din_midi_input.h"

#include <cassert>
#include <cstdint>
#include <vector>

using namespace minirefacedx::platform::minidexed;

struct FakeBridge {
    struct Channel { uint8_t status, data1, data2; uint32_t time; };
    struct Stream { std::vector<uint8_t> bytes; void* destination; unsigned cable; };
    std::vector<Channel> channels;
    std::vector<uint8_t> realtime;
    std::vector<Stream> streams;

    bool onMidiMessage(uint8_t s, uint8_t a, uint8_t b, uint32_t t) {
        channels.push_back(Channel{s,a,b,t}); return true;
    }
    bool onRealtimeByte(uint8_t b, uint32_t) {
        realtime.push_back(b); return true;
    }
    bool onMidiStreamBytes(const uint8_t* p, size_t n, void* d,
                           unsigned c, uint32_t) {
        Stream s; s.bytes.assign(p,p+n); s.destination=d; s.cable=c;
        streams.push_back(s); return true;
    }
};

int main() {
    FakeBridge bridge;
    int destination = 0;
    RefaceDxDinMidiInput<FakeBridge> input(bridge, &destination);

    // Running status, including the one-data-byte Program Change message.
    const uint8_t channel[] = {
        0x90, 60, 100, 61, 0, 0xC2, 7, 8
    };
    for (size_t i=0; i<sizeof(channel); ++i)
        assert(input.feedByte(channel[i], 10+i));
    assert(bridge.channels.size() == 4);
    assert(bridge.channels[0].status == 0x90 &&
           bridge.channels[0].data1 == 60 && bridge.channels[0].data2 == 100);
    assert(bridge.channels[1].status == 0x90 &&
           bridge.channels[1].data1 == 61 && bridge.channels[1].data2 == 0);
    assert(bridge.channels[2].status == 0xC2 &&
           bridge.channels[2].data1 == 7 && bridge.channels[2].data2 == 0);
    assert(bridge.channels[3].status == 0xC2 &&
           bridge.channels[3].data1 == 8 && bridge.channels[3].data2 == 0);

    // Real-time bytes are dispatched immediately and do not cancel running
    // status or break a SysEx stream.
    assert(input.feedByte(0x90, 30));
    assert(input.feedByte(64, 30));
    assert(input.feedByte(0xF8, 30));
    assert(input.feedByte(127, 30));
    assert(bridge.realtime.size() == 1 && bridge.realtime[0] == 0xF8);
    assert(bridge.channels.back().status == 0x90 &&
           bridge.channels.back().data1 == 64 &&
           bridge.channels.back().data2 == 127);

    assert(input.feedByte(0xF0, 40));
    for (unsigned i=0; i<260; ++i)
        assert(input.feedByte(static_cast<uint8_t>(i & 0x7F), 41+i));
    assert(input.feedByte(0xF8, 400));
    assert(input.feedByte(0xF7, 401));
    assert(!input.isReceivingSysEx());
    assert(bridge.streams.size() == 3);
    assert(bridge.streams[0].bytes.size() == 128);
    assert(bridge.streams[1].bytes.size() == 128);
    assert(bridge.streams[2].bytes.size() == 6);
    assert(bridge.streams[0].bytes[0] == 0xF0);
    assert(bridge.streams[2].bytes.back() == 0xF7);
    assert(bridge.streams[0].bytes[0] == 0xF0);
    assert(bridge.streams[0].bytes.size() + bridge.streams[1].bytes.size() +
           bridge.streams[2].bytes.size() == 262);
    for (const auto& stream : bridge.streams) {
        assert(stream.destination == &destination);
        assert(stream.cable == 0);
    }
    // A malformed/oversized SysEx is bounded and rejected at EOX. It
    // must not leak a partial stream into the shared runtime parser.
    assert(input.feedByte(0xF0, 500));
    for (size_t i = 0; i < RefaceDxDinMidiInput<FakeBridge>::kSysExMaxBytes; ++i)
        assert(input.feedByte(static_cast<uint8_t>(i & 0x7F), 501 + i));
    assert(input.feedByte(0x01, 5000));
    assert(!input.feedByte(0xF7, 5001));
    assert(bridge.streams.size() == 3);
    assert(input.droppedEvents() == 1);
    assert(input.droppedEvents() == 1);
    return 0;
}
