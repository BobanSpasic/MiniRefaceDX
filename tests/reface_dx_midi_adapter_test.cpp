#include "../src/midi/reface_dx_midi_adapter.h"

#include <cassert>
#include <cstdint>
#include <vector>

using namespace minirefacedx;
using namespace minirefacedx::reface_dx;

class TestOutput : public SysExOutput {
public:
    std::vector< std::vector<uint8_t> > messages;
    bool writeSysEx(const uint8_t* bytes, size_t length) {
        messages.push_back(std::vector<uint8_t>(bytes, bytes + length));
        return true;
    }
};

static VoiceData makeVoice() {
    VoiceData voice{};
    const uint8_t name[10] = {'M','I','D','I',' ','T','E','S','T',' '};
    for (size_t i = 0; i < 10; ++i) voice.common[i] = name[i];
    voice.common[0x0C] = 0x40;
    voice.common[0x0F] = 0x40;
    voice.common[0x10] = 0;
    voice.common[0x11] = 0;
    for (size_t i = 0x19; i <= 0x1C; ++i) voice.common[i] = 0x40;
    for (size_t op = 0; op < 4; ++op) {
        voice.operators[op][0] = 1;
        voice.operators[op][0x0C] = 0;
        voice.operators[op][0x0D] = 0;
        voice.operators[op][0x0F] = 1;
        voice.operators[op][0x10] = 1;
        voice.operators[op][0x16] = 1;
    }
    return voice;
}

class TestStore : public VoiceProgramStore {
public:
    VoiceData voice;
    uint8_t loadedBank;
    uint8_t loadedSlot;
    uint8_t savedBank;
    uint8_t savedSlot;
    bool loadOK;
    bool saveOK;
    TestStore() : loadedBank(0), loadedSlot(0), savedBank(0), savedSlot(0),
                  loadOK(true), saveOK(true), voice(makeVoice()) {}
    bool loadProgram(uint8_t bank, uint8_t slot, VoiceData& destination) {
        loadedBank = bank; loadedSlot = slot;
        if (!loadOK) return false;
        destination = voice;
        return true;
    }
    bool saveProgram(uint8_t bank, uint8_t slot, const VoiceData& source) {
        savedBank = bank; savedSlot = slot;
        if (!saveOK) return false;
        voice = source;
        return true;
    }
};

int main() {
    rdx::RefaceDxEngine engine;
    TestOutput output;
    TestStore store;
    RefaceDxMidiAdapter midi(engine, output, &store);

    assert(midi.onMidiMessage(0xC0, 17) == MidiAdapterStatus::ProgramLoaded);
    assert(store.loadedBank == 2 && store.loadedSlot == 1);
    assert(engine.isReady());

    assert(midi.sendCurrentVoiceDump(2));
    assert(output.messages.size() == 7);
    for (size_t i = 0; i < output.messages.size(); ++i)
        assert(validateBulkDump(&output.messages[i][0],
                                output.messages[i].size()) == Status::Ok);
    output.messages.clear();

    assert(midi.requestVoiceDump(2));
    assert(output.messages.size() == 1 &&
           classify(&output.messages[0][0], output.messages[0].size()) ==
               MessageKind::DumpRequest);
    output.messages.clear();

    assert(midi.requestParameter(2, {0x30,0x00,0x10}));
    assert(output.messages.size() == 1 &&
           classify(&output.messages[0][0], output.messages[0].size()) ==
               MessageKind::ParameterRequest);
    output.messages.clear();

    const uint8_t parameterValue[] = {3};
    assert(midi.sendParameterChange(2, {0x30,0x00,0x10},
                                    parameterValue, 1));
    assert(output.messages.size() == 1 &&
           classify(&output.messages[0][0], output.messages[0].size()) ==
               MessageKind::ParameterChange);
    output.messages.clear();
    const uint8_t badAlgorithm[] = {12};
    assert(!midi.sendParameterChange(2, {0x30,0x00,0x10},
                                     badAlgorithm, 1));
    assert(output.messages.empty());

    SystemData system;
    makeDefaultSystemData(system);
    uint8_t systemDump[64];
    size_t systemDumpLength = 0;
    assert(buildBulkDump(0, kSystemCommonAddress, system.bytes,
                         kSystemDataSize, systemDump, sizeof(systemDump),
                         systemDumpLength) == Status::Ok);
    midi.feedMidiBytes(systemDump, systemDumpLength);
    assert(midi.lastSysExStatus() == SysExHandlerStatus::SystemDataLoaded);
    assert(midi.sendSystemDump(2));
    assert(output.messages.size() == 1 &&
           validateBulkDump(&output.messages[0][0],
                            output.messages[0].size()) == Status::Ok);
    output.messages.clear();

    assert(midi.onMidiMessage(0x90, 60, 100) == MidiAdapterStatus::Ok);
    assert(midi.onMidiMessage(0xE0, 0, 64) == MidiAdapterStatus::Ok);
    assert(midi.onMidiMessage(0xB0, 1, 64) == MidiAdapterStatus::Ok);
    assert(midi.onMidiMessage(0xB0, 64, 127) == MidiAdapterStatus::Ok);
    assert(midi.onMidiMessage(0x80, 60, 0) == MidiAdapterStatus::Ok);
    assert(midi.onMidiMessage(0xB0, 64, 0) == MidiAdapterStatus::Ok);
    assert(midi.onMidiMessage(0xB0, 121, 0) == MidiAdapterStatus::Ok);
    assert(midi.saveCurrentProgram(17) == MidiAdapterStatus::Ok);
    assert(store.savedBank == 2 && store.savedSlot == 1);
    store.saveOK = false;
    assert(midi.saveCurrentProgram(17) == MidiAdapterStatus::StorageFailure);
    store.saveOK = true;

    midi.setReceiveChannel(1);
    assert(midi.onMidiMessage(0x90, 60, 100) == MidiAdapterStatus::Ok);
    assert(midi.onMidiMessage(0x90, 60, 100) == MidiAdapterStatus::Ok);
    assert(midi.onMidiMessage(0xC0, 17) == MidiAdapterStatus::Ok); // wrong channel ignored
    assert(midi.onMidiMessage(0xC1, 32) == MidiAdapterStatus::InvalidMessage);
    assert(midi.onMidiMessage(0x90, 128, 100) == MidiAdapterStatus::InvalidMessage);

    const uint8_t identity[] = {0xF0,0x7E,0x00,0x06,0x01,0xF7};
    midi.feedMidiBytes(identity, sizeof(identity));
    assert(midi.lastSysExStatus() == SysExHandlerStatus::IdentityReplySent);
    assert(output.messages.size() == 1);
    assert(output.messages[0][8] == 0x53);

    const uint8_t malformed[] = {0xF0,0x43,0x01,0x90,0xF7};
    midi.feedMidiBytes(malformed, sizeof(malformed));
    assert(midi.lastParserError() == SysExSink::UnexpectedStatus);

    midi.feedMidiBytes(0, 1);
    assert(midi.lastParserError() == SysExSink::UnexpectedStatus);

    midi.setClockMs(1000);
    midi.feedMidiByte(0xFE); // Yamaha Active Sensing
    assert(midi.activeSensingEnabled());
    assert(!midi.pollActiveSensing(1299));
    assert(midi.pollActiveSensing(1300)); // 300 ms without MIDI activity
    assert(!midi.activeSensingEnabled());
    return 0;
}
