#include "../src/midi/sysex_stream_parser.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <vector>

using minirefacedx::SysExSink;
using minirefacedx::SysExStreamParser;

class RecordingSink : public SysExSink {
public:
    std::vector< std::vector<uint8_t> > messages;
    std::vector<uint8_t> realtime;
    std::vector<Error> errors;

    void onSysEx(const uint8_t* data, size_t length) {
        messages.push_back(std::vector<uint8_t>(data, data + length));
    }
    void onRealtime(uint8_t status) { realtime.push_back(status); }
    void onSysExError(Error error) { errors.push_back(error); }
};

static void test_complete_message_and_realtime_interleave() {
    RecordingSink sink;
    SysExStreamParser<8> parser(sink);
    const uint8_t input[] = {0xF0, 0x43, 0x10, 0xF8, 0x01, 0xFA, 0xF7};
    parser.feed(input, sizeof(input));
    assert(sink.messages.size() == 1);
    assert(sink.messages[0].size() == 3);
    assert(sink.messages[0][0] == 0x43);
    assert(sink.messages[0][1] == 0x10);
    assert(sink.messages[0][2] == 0x01);
    assert(sink.realtime.size() == 2);
    assert(sink.realtime[0] == 0xF8 && sink.realtime[1] == 0xFA);
    assert(sink.errors.empty());
    assert(!parser.isInSysEx());
}

static void test_empty_message() {
    RecordingSink sink;
    SysExStreamParser<4> parser(sink);
    parser.feed(0xF0);
    parser.feed(0xF7);
    assert(sink.messages.size() == 1);
    assert(sink.messages[0].empty());
}

static void test_overflow_discards_until_end() {
    RecordingSink sink;
    SysExStreamParser<2> parser(sink);
    const uint8_t input[] = {0xF0, 1, 2, 3, 4, 0xF7, 0xF0, 9, 0xF7};
    parser.feed(input, sizeof(input));
    assert(sink.errors.size() == 1);
    assert(sink.errors[0] == SysExSink::BufferOverflow);
    assert(sink.messages.size() == 1);
    assert(sink.messages[0].size() == 1 && sink.messages[0][0] == 9);
}

static void test_unexpected_status_aborts() {
    RecordingSink sink;
    SysExStreamParser<8> parser(sink);
    const uint8_t input[] = {0xF0, 0x01, 0x90, 0x40, 0x7F, 0xF0, 0x02, 0xF7};
    parser.feed(input, sizeof(input));
    assert(sink.errors.size() == 1);
    assert(sink.errors[0] == SysExSink::UnexpectedStatus);
    assert(sink.messages.size() == 1);
    assert(sink.messages[0].size() == 1 && sink.messages[0][0] == 2);
}

static void test_nested_start_restarts() {
    RecordingSink sink;
    SysExStreamParser<8> parser(sink);
    const uint8_t input[] = {0xF0, 1, 0xF0, 2, 0xF7};
    parser.feed(input, sizeof(input));
    assert(sink.errors.size() == 1);
    assert(sink.errors[0] == SysExSink::RestartedBeforeEnd);
    assert(sink.messages.size() == 1);
    assert(sink.messages[0].size() == 1 && sink.messages[0][0] == 2);
}

int main() {
    test_complete_message_and_realtime_interleave();
    test_empty_message();
    test_overflow_discards_until_end();
    test_unexpected_status_aborts();
    test_nested_start_restarts();
    return 0;
}
