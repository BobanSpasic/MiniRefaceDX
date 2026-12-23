#include "../src/midi/reface_dx_sysex_handler.h"

#include <cassert>
#include <cstdint>
#include <vector>

using namespace minirefacedx;
using namespace minirefacedx::reface_dx;

class TestOutput : public SysExOutput {
public:
    std::vector< std::vector<uint8_t> > messages;
    bool accept;
    TestOutput() : accept(true) {}
    bool writeSysEx(const uint8_t* bytes, size_t length) {
        if (!accept) return false;
        messages.push_back(std::vector<uint8_t>(bytes, bytes + length));
        return true;
    }
};

static VoiceData makeVoice() {
    VoiceData voice{};
    const uint8_t name[10] = {'H','A','N','D','L','E','R',' ',' ','1'};
    for (size_t i = 0; i < sizeof(name); ++i) voice.common[i] = name[i];
    voice.common[0x0C] = 0x40;
    voice.common[0x0D] = 0;
    voice.common[0x0F] = 0x40;
    voice.common[0x10] = 0;
    voice.common[0x11] = 0;
    voice.common[0x12] = 64;
    for (size_t i = 0x19; i <= 0x1C; ++i) voice.common[i] = 0x40;
    for (size_t op = 0; op < 4; ++op) {
        voice.operators[op][0] = 1;
        voice.operators[op][0x0C] = 0;
        voice.operators[op][0x0D] = 0;
        voice.operators[op][0x0F] = 1;
        voice.operators[op][0x10] = 1;
        voice.operators[op][0x14] = 0;
        voice.operators[op][0x15] = 0;
        voice.operators[op][0x16] = 1;
        voice.operators[op][0x17] = 0;
    }
    return voice;
}

class VoiceRecorder : public VoiceDumpSink {
public:
    TestOutput& output;
    explicit VoiceRecorder(TestOutput& out) : output(out) {}
    bool writeSysEx(const uint8_t* p, size_t n) {
        return output.writeSysEx(p, n);
    }
};

int main() {
    rdx::RefaceDxEngine engine;
    RefaceDxSysExHandler handler(engine);
    TestOutput output;

    const uint8_t identityRequest[] = {0xF0,0x7E,0x00,0x06,0x01,0xF7};
    assert(handler.handle(identityRequest, sizeof(identityRequest), output) ==
           SysExHandlerStatus::IdentityReplySent);
    const uint8_t expectedIdentity[] = {
        0xF0,0x7E,0x7F,0x06,0x02,0x43,0x00,0x41,
        0x53,0x06,0x00,0x00,0x00,0x7F,0xF7
    };
    assert(output.messages.size() == 1);
    assert(output.messages[0].size() == sizeof(expectedIdentity));
    for (size_t i = 0; i < sizeof(expectedIdentity); ++i)
        assert(output.messages[0][i] == expectedIdentity[i]);
    output.messages.clear();

    SystemData system{};
    system.bytes[0x01] = 0x10; // Receive on all channels
    system.bytes[0x06] = 1;
    system.bytes[0x07] = 0x40;
    system.bytes[0x0A] = 32;
    system.bytes[0x0C] = 1;
    system.bytes[0x0D] = 1;
    uint8_t systemDump[64];
    size_t systemDumpLength = 0;
    assert(buildBulkDump(0, kSystemCommonAddress, system.bytes,
                         kSystemDataSize, systemDump, sizeof(systemDump),
                         systemDumpLength) == Status::Ok);
    assert(handler.handle(systemDump, systemDumpLength, output) ==
           SysExHandlerStatus::SystemDataLoaded);

    uint8_t systemRequest[16];
    size_t systemRequestLength = 0;
    assert(buildParameterRequest(0, {0x00,0x00,0x02}, systemRequest,
                                 sizeof(systemRequest), systemRequestLength) == Status::Ok);
    assert(handler.handle(systemRequest, systemRequestLength, output) ==
           SysExHandlerStatus::ResponseSent);
    ParameterChangeView systemReply;
    assert(decodeParameterChange(&output.messages.back()[0],
                                 output.messages.back().size(), systemReply) == Status::Ok);
    assert(systemReply.dataLength == 4);

    const uint8_t receiveChannel[] = {3};
    uint8_t systemChange[16];
    size_t systemChangeLength = 0;
    assert(buildParameterChange(0, {0x00,0x00,0x01}, receiveChannel, 1,
                                systemChange, sizeof(systemChange),
                                systemChangeLength) == Status::Ok);
    assert(handler.handle(systemChange, systemChangeLength, output) ==
           SysExHandlerStatus::ParameterApplied);

    uint8_t systemDumpRequest[16];
    size_t systemDumpRequestLength = 0;
    assert(buildDumpRequest(0, kSystemCommonAddress, systemDumpRequest,
                            sizeof(systemDumpRequest), systemDumpRequestLength) == Status::Ok);
    assert(handler.handle(systemDumpRequest, systemDumpRequestLength, output) ==
           SysExHandlerStatus::ResponseSent);
    assert(validateBulkDump(&output.messages.back()[0],
                            output.messages.back().size()) == Status::Ok);
    output.messages.clear();

    uint8_t request[16];
    size_t requestLength = 0;
    assert(buildParameterRequest(0, {0x30,0x00,0x10}, request,
                                 sizeof(request), requestLength) == Status::Ok);
    assert(handler.handle(request, requestLength, output) ==
           SysExHandlerStatus::EngineNotReady);

    VoiceData voice = makeVoice();
    assert(validateVoiceData(voice));
    VoiceRecorder recorder(output);
    assert(emitVoiceDump(3, voice, recorder) == Status::Ok);
    std::vector< std::vector<uint8_t> > dump = output.messages;
    output.messages.clear();

    for (size_t i = 0; i < dump.size(); ++i) {
        const SysExHandlerStatus status = handler.handle(
            &dump[i][0], dump[i].size(), output);
        if (i == 5) assert(status == SysExHandlerStatus::VoiceLoaded);
        else assert(status == SysExHandlerStatus::VoiceBlockAccepted);
    }
    assert(engine.isReady());

    assert(handler.handle(request, requestLength, output) ==
           SysExHandlerStatus::ResponseSent);
    assert(output.messages.size() == 1);
    ParameterChangeView view;
    assert(decodeParameterChange(&output.messages[0][0],
                                 output.messages[0].size(), view) == Status::Ok);
    assert(view.deviceNumber == 0 && view.address.low == 0x10);
    assert(view.dataLength == 1 && view.data[0] == 0);

    const uint8_t newAlgorithm[] = {5};
    uint8_t change[16];
    size_t changeLength = 0;
    assert(buildParameterChange(0, {0x30,0x00,0x10}, newAlgorithm, 1,
                                change, sizeof(change), changeLength) == Status::Ok);
    assert(handler.handle(change, changeLength, output) ==
           SysExHandlerStatus::ParameterApplied);

    uint8_t dumpRequest[16];
    size_t dumpRequestLength = 0;
    assert(buildDumpRequest(3, kVoiceBulkHeaderAddress, dumpRequest,
                            sizeof(dumpRequest), dumpRequestLength) == Status::Ok);
    assert(handler.handle(dumpRequest, dumpRequestLength, output) ==
           SysExHandlerStatus::ResponseSent);
    assert(output.messages.size() == 8); // parameter reply + seven voice blocks
    for (size_t i = 1; i < output.messages.size(); ++i)
        assert(validateBulkDump(&output.messages[i][0],
                                output.messages[i].size()) == Status::Ok);

    output.accept = false;
    assert(handler.handle(dumpRequest, dumpRequestLength, output) ==
           SysExHandlerStatus::OutputFailure);
    return 0;
}
