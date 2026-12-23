#include "../src/voice/reface_dx_voice_assembler.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <vector>

using namespace minirefacedx::reface_dx;

static std::vector<uint8_t> makeBlock(uint8_t device, const Address& address,
                                      const uint8_t* data, size_t length) {
    uint8_t bytes[13 + kVoiceCommonDataSize];
    size_t written = 0;
    assert(buildBulkDump(device, address, data, length, bytes, sizeof(bytes), written) == Status::Ok);
    return std::vector<uint8_t>(bytes, bytes + written);
}

static void fillVoice(VoiceData& voice) {
    for (size_t i = 0; i < kVoiceCommonDataSize; ++i)
        voice.common[i] = static_cast<uint8_t>((i * 3 + 1) & 0x7F);
    for (size_t op = 0; op < 4; ++op)
        for (size_t i = 0; i < kVoiceOperatorDataSize; ++i)
            voice.operators[op][i] = static_cast<uint8_t>((op * 19 + i * 2) & 0x7F);
}

static void test_out_of_order_complete_dump_and_optional_markers() {
    VoiceData expected = {};
    fillVoice(expected);
    VoiceDumpAssembler assembler;

    std::vector<uint8_t> op3 = makeBlock(4, {0x31, 0x02, 0x00},
                                          expected.operators[2], kVoiceOperatorDataSize);
    std::vector<uint8_t> common = makeBlock(4, kVoiceCommonAddress,
                                             expected.common, kVoiceCommonDataSize);
    std::vector<uint8_t> op1 = makeBlock(4, {0x31, 0x00, 0x00},
                                          expected.operators[0], kVoiceOperatorDataSize);
    std::vector<uint8_t> op4 = makeBlock(4, {0x31, 0x03, 0x00},
                                          expected.operators[3], kVoiceOperatorDataSize);
    std::vector<uint8_t> op2 = makeBlock(4, {0x31, 0x01, 0x00},
                                          expected.operators[1], kVoiceOperatorDataSize);

    assert(assembler.accept(&op3[0], op3.size()) == VoiceAssemblyStatus::Accepted);
    assert(assembler.accept(&common[0], common.size()) == VoiceAssemblyStatus::Accepted);
    assert(assembler.accept(&op1[0], op1.size()) == VoiceAssemblyStatus::Accepted);
    assert(assembler.accept(&op4[0], op4.size()) == VoiceAssemblyStatus::Accepted);
    assert(!assembler.isComplete());
    assert(assembler.accept(&op2[0], op2.size()) == VoiceAssemblyStatus::Complete);
    assert(assembler.isComplete());
    assert(assembler.hasDeviceNumber() && assembler.deviceNumber() == 4);
    assert(!assembler.hasHeader() && !assembler.hasFooter());

    for (size_t i = 0; i < kVoiceCommonDataSize; ++i)
        assert(assembler.voice().common[i] == expected.common[i]);
    for (size_t op = 0; op < 4; ++op)
        for (size_t i = 0; i < kVoiceOperatorDataSize; ++i)
            assert(assembler.voice().operators[op][i] == expected.operators[op][i]);
}

static void test_header_footer_are_optional_and_order_independent() {
    VoiceData voice = {};
    fillVoice(voice);
    VoiceDumpAssembler assembler;
    std::vector<uint8_t> footer = makeBlock(2, kVoiceBulkFooterAddress, 0, 0);
    std::vector<uint8_t> header = makeBlock(2, kVoiceBulkHeaderAddress, 0, 0);
    assert(assembler.accept(&footer[0], footer.size()) == VoiceAssemblyStatus::Accepted);
    assert(assembler.hasFooter());
    assert(assembler.accept(&header[0], header.size()) == VoiceAssemblyStatus::Accepted);
    assert(assembler.hasHeader());
    std::vector<uint8_t> common = makeBlock(2, kVoiceCommonAddress, voice.common, kVoiceCommonDataSize);
    assert(assembler.accept(&common[0], common.size()) == VoiceAssemblyStatus::Accepted);
}

static void test_duplicate_policy_and_device_consistency() {
    uint8_t commonData[kVoiceCommonDataSize] = {};
    VoiceDumpAssembler assembler;
    std::vector<uint8_t> common = makeBlock(1, kVoiceCommonAddress, commonData, sizeof(commonData));
    assert(assembler.accept(&common[0], common.size()) == VoiceAssemblyStatus::Accepted);
    assert(assembler.accept(&common[0], common.size()) == VoiceAssemblyStatus::Accepted);

    uint8_t changed[kVoiceCommonDataSize] = {};
    changed[0] = 1;
    std::vector<uint8_t> conflict = makeBlock(1, kVoiceCommonAddress, changed, sizeof(changed));
    assert(assembler.accept(&conflict[0], conflict.size()) == VoiceAssemblyStatus::ConflictingDuplicate);

    std::vector<uint8_t> otherDevice = makeBlock(3, kVoiceBulkHeaderAddress, 0, 0);
    assert(assembler.accept(&otherDevice[0], otherDevice.size()) == VoiceAssemblyStatus::DeviceNumberMismatch);
}

static void test_invalid_and_irrelevant_blocks() {
    VoiceDumpAssembler assembler;
    uint8_t commonData[kVoiceCommonDataSize] = {};
    std::vector<uint8_t> badLength = makeBlock(0, kVoiceCommonAddress, commonData, 2);
    assert(assembler.accept(&badLength[0], badLength.size()) == VoiceAssemblyStatus::InvalidMessage);

    std::vector<uint8_t> system = makeBlock(0, kSystemCommonAddress, commonData, 2);
    assert(assembler.accept(&system[0], system.size()) == VoiceAssemblyStatus::UnsupportedBlock);

    std::vector<uint8_t> valid = makeBlock(0, kVoiceCommonAddress, commonData, sizeof(commonData));
    valid[valid.size() - 2] ^= 1;
    assert(assembler.accept(&valid[0], valid.size()) == VoiceAssemblyStatus::InvalidMessage);
    assert(!assembler.isComplete());
}

int main() {
    test_out_of_order_complete_dump_and_optional_markers();
    test_header_footer_are_optional_and_order_independent();
    test_duplicate_policy_and_device_consistency();
    test_invalid_and_irrelevant_blocks();
    return 0;
}
