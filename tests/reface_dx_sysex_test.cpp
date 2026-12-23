#include "../src/midi/reface_dx_sysex.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

using namespace minirefacedx::reface_dx;

static void test_parameter_change() {
    const Address a = {0x30, 0x00, 0x12}; // Voice common: LFO speed
    const uint8_t value[] = {0x40};
    uint8_t out[32] = {};
    size_t length = 0;
    assert(buildParameterChange(0, a, value, 1, out, sizeof(out), length) == Status::Ok);
    const uint8_t expected[] = {0xF0,0x43,0x10,0x7F,0x1C,0x05,0x30,0x00,0x12,0x40,0xF7};
    assert(length == sizeof(expected));
    assert(memcmp(out, expected, sizeof(expected)) == 0);
    assert(classify(out, length) == MessageKind::ParameterChange);
}

static void test_parameter_request() {
    const Address a = {0x30, 0x00, 0x12};
    uint8_t out[16] = {};
    size_t length = 0;
    assert(buildParameterRequest(2, a, out, sizeof(out), length) == Status::Ok);
    const uint8_t expected[] = {0xF0,0x43,0x32,0x7F,0x1C,0x05,0x30,0x00,0x12,0xF7};
    assert(length == sizeof(expected));
    assert(memcmp(out, expected, sizeof(expected)) == 0);
    assert(classify(out, length) == MessageKind::ParameterRequest);
}

static void test_decode_parameter_change() {
    const uint8_t message[] = {
        0xF0,0x43,0x1B,0x7F,0x1C,0x05,0x30,0x00,0x12,0x22,0x33,0xF7
    };
    ParameterChangeView view;
    assert(decodeParameterChange(message, sizeof(message), view) == Status::Ok);
    assert(view.deviceNumber == 11);
    assert(view.address.high == 0x30 && view.address.mid == 0x00 &&
           view.address.low == 0x12);
    assert(view.dataLength == 2 && view.data[0] == 0x22 && view.data[1] == 0x33);

    uint8_t bad[sizeof(message)];
    memcpy(bad, message, sizeof(message));
    bad[10] = 0xF8;
    assert(decodeParameterChange(bad, sizeof(bad), view) == Status::InvalidData);
    memcpy(bad, message, sizeof(message));
    bad[sizeof(bad) - 1] = 0x00;
    assert(decodeParameterChange(bad, sizeof(bad), view) == Status::InvalidMessage);
}

static void test_decode_address_requests() {
    const uint8_t dump[] = {0xF0,0x43,0x2D,0x7F,0x1C,0x05,0x0E,0x0F,0x00,0xF7};
    uint8_t device = 0;
    Address address = {0,0,0};
    assert(decodeAddressRequest(dump, sizeof(dump), MessageKind::DumpRequest,
                                device, address) == Status::Ok);
    assert(device == 13 && address.high == 0x0E &&
           address.mid == 0x0F && address.low == 0x00);
    assert(decodeAddressRequest(dump, sizeof(dump), MessageKind::ParameterRequest,
                                device, address) == Status::InvalidMessage);
    assert(decodeAddressRequest(dump, sizeof(dump), MessageKind::BulkDump,
                                device, address) == Status::InvalidArgument);
}

static void test_voice_common_bulk_block() {
    // Yamaha table: voice-common block byte count = 0x2A.
    // Thus 0x2A - 4 = 38 data bytes.
    const Address a = {0x30, 0x00, 0x00};
    uint8_t data[38];
    for (size_t i = 0; i < sizeof(data); ++i) data[i] = static_cast<uint8_t>(i & 0x7F);
    uint8_t out[64] = {};
    size_t length = 0;
    assert(buildBulkDump(0, a, data, sizeof(data), out, sizeof(out), length) == Status::Ok);
    assert(length == 51);
    assert(out[0] == 0xF0 && out[1] == 0x43 && out[2] == 0x00);
    assert(out[5] == 0x00 && out[6] == 0x2A);
    assert(out[7] == 0x05 && out[8] == 0x30 && out[9] == 0x00 && out[10] == 0x00);
    assert(validateBulkDump(out, length) == Status::Ok);
    assert(out[length - 2] == 0x0C); // independently calculated Yamaha checksum
    out[20] ^= 1;
    assert(validateBulkDump(out, length) == Status::InvalidMessage);
}

static void test_operator_bulk_block_length() {
    // Yamaha table: each operator block byte count = 0x20 => 28 data bytes.
    const Address a = {0x31, 0x02, 0x00};
    uint8_t data[28] = {};
    uint8_t out[48] = {};
    size_t length = 0;
    assert(buildBulkDump(15, a, data, sizeof(data), out, sizeof(out), length) == Status::Ok);
    assert(out[2] == 0x0F);
    assert(out[5] == 0 && out[6] == 0x20);
    assert(validateBulkDump(out, length) == Status::Ok);
    assert(out[length - 2] == 0x48); // 0x05 + 0x31 + 0x02 checksum complement
}


static void test_dump_request() {
    const Address a = {0x0E, 0x0F, 0x00}; // Voice bulk header request address
    uint8_t out[10] = {};
    size_t length = 0;
    assert(buildDumpRequest(1, a, out, sizeof(out), length) == Status::Ok);
    const uint8_t expected[] = {0xF0,0x43,0x21,0x7F,0x1C,0x05,0x0E,0x0F,0x00,0xF7};
    assert(length == sizeof(expected));
    assert(memcmp(out, expected, sizeof(expected)) == 0);
    assert(classify(out, length) == MessageKind::DumpRequest);
}

static void test_small_output_buffers_are_safe() {
    const Address a = {0x30, 0x00, 0x12};
    const uint8_t value[] = {0x01};
    uint8_t out[10] = {};
    size_t length = 123;
    assert(buildParameterChange(0, a, value, 1, out, 10, length) == Status::BufferTooSmall);
    assert(length == 0);
    assert(buildParameterRequest(0, a, out, 9, length) == Status::BufferTooSmall);
    assert(length == 0);
    assert(buildBulkDump(0, a, value, 1, out, 13, length) == Status::BufferTooSmall);
    assert(length == 0);
}


static void test_documented_voice_operator_addresses() {
    Address a = {0, 0, 0};
    assert(voiceOperatorAddress(0, a));
    assert(a.high == 0x31 && a.mid == 0x00 && a.low == 0x00);
    assert(voiceOperatorAddress(3, a));
    assert(a.high == 0x31 && a.mid == 0x03 && a.low == 0x00);
    assert(!voiceOperatorAddress(4, a));
}

static void test_reject_non_seven_bit_data_and_addresses() {
    const Address a = {0x30, 0x00, 0x12};
    const uint8_t bad[] = {0x80};
    uint8_t out[32] = {};
    size_t length = 0;
    assert(buildParameterChange(0, a, bad, 1, out, sizeof(out), length) == Status::InvalidData);
    const Address badAddress = {0x30, 0x80, 0x12};
    const uint8_t value[] = {0};
    assert(buildParameterChange(0, badAddress, value, 1, out, sizeof(out), length) == Status::InvalidAddress);
}

int main() {
    test_parameter_change();
    test_parameter_request();
    test_decode_parameter_change();
    test_decode_address_requests();
    test_voice_common_bulk_block();
    test_operator_bulk_block_length();
    test_dump_request();
    test_small_output_buffers_are_safe();
    test_documented_voice_operator_addresses();
    test_reject_non_seven_bit_data_and_addresses();
    return 0;
}
