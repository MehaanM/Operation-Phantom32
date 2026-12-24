// test_rfid.cpp — Unit tests for the PN532 wire protocol (pn532_proto.h).
//
// Exercises the REAL frame builder, checksums, ACK recognition, response parser
// and UID formatter shipped in the firmware by including the pure header
// directly. Frames are asserted byte-for-byte against the PN532 datasheet
// (NXP UM0701-02).
//
// Framework: Unity (PlatformIO native env). Run with: pio test -e native

#include <unity.h>
#include <stdint.h>
#include <string.h>
#include "../../src/modules/hardware/pn532_proto.h"

void setUp() {}
void tearDown() {}

static void test_build_getfirmware_frame() {
  uint8_t data[1] = {PN532_CMD_GETFIRMWAREVERSION};
  uint8_t out[16];
  uint8_t n = pn532_build_frame(out, data, 1);
  // 00 00 FF 02 FE D4 02 2A 00
  const uint8_t expect[9] = {0x00, 0x00, 0xFF, 0x02, 0xFE, 0xD4, 0x02, 0x2A, 0x00};
  TEST_ASSERT_EQUAL_UINT8(9, n);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expect, out, 9);
}

static void test_build_frame_checksums() {
  uint8_t data[4] = {PN532_CMD_SAMCONFIGURATION, 0x01, 0x14, 0x01};
  uint8_t out[16];
  uint8_t n = pn532_build_frame(out, data, 4);
  uint8_t len = out[3], lcs = out[4];
  TEST_ASSERT_EQUAL_UINT8(5, len);  // TFI + 4 data
  TEST_ASSERT_EQUAL_UINT8(0, (uint8_t)(len + lcs));
  TEST_ASSERT_EQUAL_UINT8(PN532_HOST_TO_PN532, out[5]);
  // DCS makes TFI + data + DCS == 0 (mod 256).
  uint8_t sum = out[5];
  for (int i = 0; i < 4; i++)
    sum = (uint8_t)(sum + out[6 + i]);
  uint8_t dcs = out[6 + 4];
  TEST_ASSERT_EQUAL_UINT8(0, (uint8_t)(sum + dcs));
  TEST_ASSERT_EQUAL_UINT8(0x00, out[n - 1]);  // postamble
}

static void test_ack_recognition() {
  const uint8_t ack[6] = {0x00, 0x00, 0xFF, 0x00, 0xFF, 0x00};
  const uint8_t nack[6] = {0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00};
  TEST_ASSERT_TRUE(pn532_is_ack(ack, 6));
  TEST_ASSERT_FALSE(pn532_is_ack(nack, 6));
  TEST_ASSERT_FALSE(pn532_is_ack(ack, 5));  // too short
}

// Build a valid response frame around a payload for the parser tests.
static uint8_t make_response(uint8_t *out, const uint8_t *pd, uint8_t pl) {
  uint8_t i = 0;
  out[i++] = 0x00;
  out[i++] = 0x00;
  out[i++] = 0xFF;
  uint8_t len = (uint8_t)(pl + 1);  // TFI + payload
  out[i++] = len;
  out[i++] = (uint8_t)(0x100 - len);
  out[i++] = PN532_PN532_TO_HOST;
  uint8_t sum = PN532_PN532_TO_HOST;
  for (uint8_t k = 0; k < pl; k++) {
    out[i++] = pd[k];
    sum = (uint8_t)(sum + pd[k]);
  }
  out[i++] = (uint8_t)(0x100 - sum);
  out[i++] = 0x00;
  return i;
}

static void test_parse_response_ok() {
  const uint8_t pd[5] = {0x03, 0x32, 0x01, 0x06, 0x07};  // GetFirmwareVersion reply
  uint8_t frame[32];
  uint8_t n = make_response(frame, pd, 5);
  const uint8_t *out = nullptr;
  uint8_t dlen = 0;
  TEST_ASSERT_TRUE(pn532_parse_response(frame, n, &out, &dlen));
  TEST_ASSERT_EQUAL_UINT8(5, dlen);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(pd, out, 5);
}

static void test_parse_response_bad_lcs() {
  const uint8_t pd[2] = {0x15, 0x00};
  uint8_t frame[32];
  uint8_t n = make_response(frame, pd, 2);
  frame[4] ^= 0xFF;  // corrupt LCS
  const uint8_t *out = nullptr;
  uint8_t dlen = 0;
  TEST_ASSERT_FALSE(pn532_parse_response(frame, n, &out, &dlen));
}

static void test_parse_response_bad_dcs() {
  const uint8_t pd[2] = {0x15, 0x00};
  uint8_t frame[32];
  uint8_t n = make_response(frame, pd, 2);
  frame[n - 2] ^= 0xFF;  // corrupt DCS
  const uint8_t *out = nullptr;
  uint8_t dlen = 0;
  TEST_ASSERT_FALSE(pn532_parse_response(frame, n, &out, &dlen));
}

static void test_parse_response_truncated() {
  const uint8_t pd[5] = {0x03, 0x32, 0x01, 0x06, 0x07};
  uint8_t frame[32];
  make_response(frame, pd, 5);
  const uint8_t *out = nullptr;
  uint8_t dlen = 0;
  // Claims 5 payload bytes but only 4 are present: must reject, not over-read.
  TEST_ASSERT_FALSE(pn532_parse_response(frame, 9, &out, &dlen));
}

static void test_uid_hex() {
  const uint8_t uid[4] = {0x04, 0xA1, 0xB2, 0xC3};
  char out[21];
  pn532_uid_hex(out, uid, 4);
  TEST_ASSERT_EQUAL_STRING("04A1B2C3", out);
  const uint8_t uid7[7] = {0x04, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
  pn532_uid_hex(out, uid7, 7);
  TEST_ASSERT_EQUAL_STRING("04112233445566", out);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_build_getfirmware_frame);
  RUN_TEST(test_build_frame_checksums);
  RUN_TEST(test_ack_recognition);
  RUN_TEST(test_parse_response_ok);
  RUN_TEST(test_parse_response_bad_lcs);
  RUN_TEST(test_parse_response_bad_dcs);
  RUN_TEST(test_parse_response_truncated);
  RUN_TEST(test_uid_hex);
  return UNITY_END();
}
