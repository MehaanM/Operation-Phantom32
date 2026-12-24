// test_drone_id.cpp — Unit tests for the Open Drone ID (ASTM F3411) decoder.
//
// These exercise the REAL parser shipped in the firmware by including
// src/modules/recon/odid_parse.h directly (it is pure and Arduino-free), rather
// than mirroring its logic. Synthetic ODID messages are built byte-for-byte to
// the encoded wire layout so the decode is proven, not merely run.
//
// Framework: Unity (PlatformIO native env). Run with: pio test -e native
//
// Coverage:
//   - Basic ID: message type, ID type / UA type nibbles, UAS ID string
//   - Location: latitude/longitude (int32, 1e-7 deg), height, horizontal speed
//   - Operator ID: operator string
//   - System: operator location latitude/longitude
//   - Message Pack: multiple messages decoded from one payload
//   - ID padding/trim and non-printable stripping
//   - Bounds safety: short buffers, over-claimed pack counts, truncation

#include <unity.h>
#include <stdint.h>
#include <string.h>
#include "../../src/modules/recon/odid_parse.h"

// Build the 1-byte common header: message type in the high nibble, protocol
// version 2 in the low nibble.
static uint8_t hdr(uint8_t type) {
  return (uint8_t)((type << 4) | 0x02);
}

static void put_i32(uint8_t *p, int32_t v) {
  uint32_t u = (uint32_t)v;
  p[0] = (uint8_t)(u & 0xFF);
  p[1] = (uint8_t)((u >> 8) & 0xFF);
  p[2] = (uint8_t)((u >> 16) & 0xFF);
  p[3] = (uint8_t)((u >> 24) & 0xFF);
}

static void put_u16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)((v >> 8) & 0xFF);
}

// degrees -> encoded int32 (1e-7 deg), and the rounded round-trip used in asserts
static int32_t enc_e7(double deg) {
  return (int32_t)(deg * 1e7 + (deg < 0 ? -0.5 : 0.5));
}
static long round_e7(double deg) {
  return (long)(deg * 1e7 + (deg < 0 ? -0.5 : 0.5));
}

static void make_basic_id(uint8_t *m, uint8_t id_type, uint8_t ua_type, const char *id) {
  memset(m, 0, ODID_MSG_SIZE);
  m[0] = hdr(ODID_T_BASIC_ID);
  m[1] = (uint8_t)((id_type << 4) | (ua_type & 0x0F));
  for (int i = 0; i < ODID_ID_LEN && id[i]; i++)
    m[2 + i] = (uint8_t)id[i];
}

static void make_location(uint8_t *m, double lat, double lon, double height_m, uint8_t speed_raw,
                          uint8_t status) {
  memset(m, 0, ODID_MSG_SIZE);
  m[0] = hdr(ODID_T_LOCATION);
  m[1] = (uint8_t)((status << 4) & 0xF0);  // status nibble, speed_mult bit 0 = 0
  m[3] = speed_raw;
  put_i32(m + 5, enc_e7(lat));
  put_i32(m + 9, enc_e7(lon));
  put_u16(m + 17, (uint16_t)((height_m + 1000.0) / 0.5));
}

static void make_operator_id(uint8_t *m, const char *op) {
  memset(m, 0, ODID_MSG_SIZE);
  m[0] = hdr(ODID_T_OPERATOR_ID);
  m[1] = 0;  // Operator ID Type
  for (int i = 0; i < ODID_ID_LEN && op[i]; i++)
    m[2 + i] = (uint8_t)op[i];
}

static void make_system(uint8_t *m, double op_lat, double op_lon) {
  memset(m, 0, ODID_MSG_SIZE);
  m[0] = hdr(ODID_T_SYSTEM);
  put_i32(m + 2, enc_e7(op_lat));
  put_i32(m + 6, enc_e7(op_lon));
}

void setUp() {}
void tearDown() {}

static void test_basic_id() {
  uint8_t m[ODID_MSG_SIZE] = {0};
  make_basic_id(m, 1 /*serial number*/, 2 /*UA type*/, "PHANTOM-SN-0042");
  OdidInfo o;
  int n = odid_decode(m, ODID_MSG_SIZE, &o);
  TEST_ASSERT_EQUAL_INT(1, n);
  TEST_ASSERT_TRUE(o.has_basic_id);
  TEST_ASSERT_EQUAL_UINT8(1, o.id_type);
  TEST_ASSERT_EQUAL_UINT8(2, o.ua_type);
  TEST_ASSERT_EQUAL_STRING("PHANTOM-SN-0042", o.uas_id);
}

static void test_location_latlon() {
  uint8_t m[ODID_MSG_SIZE] = {0};
  // speed_raw 40 at 0.25 m/s steps = 10 m/s; height 50 m
  make_location(m, 37.4219983, -122.0840000, 50.0, 40, 3);
  OdidInfo o;
  int n = odid_decode(m, ODID_MSG_SIZE, &o);
  TEST_ASSERT_EQUAL_INT(1, n);
  TEST_ASSERT_TRUE(o.has_location);
  TEST_ASSERT_EQUAL_INT32(374219983L, (int32_t)round_e7(o.lat));
  TEST_ASSERT_EQUAL_INT32(-1220840000L, (int32_t)round_e7(o.lon));
  TEST_ASSERT_EQUAL_INT(50, (int)(o.height_m + 0.5f));
  TEST_ASSERT_EQUAL_INT(10, (int)(o.speed_mps + 0.5f));
  TEST_ASSERT_EQUAL_UINT8(3, o.status);
}

static void test_location_speed_highrange() {
  uint8_t m[ODID_MSG_SIZE] = {0};
  make_location(m, 0.0, 0.0, 0.0, 0, 0);
  m[1] |= 0x01;  // SpeedMult = 1 -> 0.75 m/s steps past 63.75
  m[3] = 10;     // 10 * 0.75 + 63.75 = 71.25 m/s
  OdidInfo o;
  odid_decode(m, ODID_MSG_SIZE, &o);
  TEST_ASSERT_EQUAL_INT(71, (int)o.speed_mps);
}

static void test_operator_id() {
  uint8_t m[ODID_MSG_SIZE] = {0};
  make_operator_id(m, "FAA-OP-99887766");
  OdidInfo o;
  odid_decode(m, ODID_MSG_SIZE, &o);
  TEST_ASSERT_TRUE(o.has_operator_id);
  TEST_ASSERT_EQUAL_STRING("FAA-OP-99887766", o.operator_id);
}

static void test_system_operator_location() {
  uint8_t m[ODID_MSG_SIZE] = {0};
  make_system(m, 51.5007, -0.1246);  // near London
  OdidInfo o;
  odid_decode(m, ODID_MSG_SIZE, &o);
  TEST_ASSERT_TRUE(o.has_system);
  TEST_ASSERT_EQUAL_INT32(515007000L, (int32_t)round_e7(o.op_lat));
  TEST_ASSERT_EQUAL_INT32(-1246000L, (int32_t)round_e7(o.op_lon));
}

static void test_id_padding_trimmed() {
  uint8_t m[ODID_MSG_SIZE] = {0};
  make_basic_id(m, 0, 0, "ABC");
  // pad the remainder of the ID field with trailing spaces
  for (int i = 2 + 3; i <= 21; i++)
    m[i] = ' ';
  OdidInfo o;
  odid_decode(m, ODID_MSG_SIZE, &o);
  TEST_ASSERT_EQUAL_STRING("ABC", o.uas_id);  // trailing spaces trimmed
}

static void test_nonprintable_stripped() {
  uint8_t m[ODID_MSG_SIZE] = {0};
  make_basic_id(m, 0, 0, "A");
  m[3] = 0x07;  // bell control char after 'A'
  m[4] = 'B';
  OdidInfo o;
  odid_decode(m, ODID_MSG_SIZE, &o);
  TEST_ASSERT_EQUAL_STRING("AB", o.uas_id);  // control byte dropped
}

static void test_message_pack() {
  uint8_t buf[3 + 2 * ODID_MSG_SIZE] = {0};
  buf[0] = hdr(ODID_T_PACK);
  buf[1] = ODID_MSG_SIZE;  // SingleMessageSize
  buf[2] = 2;              // MsgPackSize
  make_basic_id(buf + 3, 1, 2, "PACK-DRONE-01");
  make_location(buf + 3 + ODID_MSG_SIZE, 10.0, 20.0, 100.0, 40, 1);
  OdidInfo o;
  int n = odid_decode(buf, sizeof(buf), &o);
  TEST_ASSERT_EQUAL_INT(2, n);
  TEST_ASSERT_TRUE(o.has_basic_id);
  TEST_ASSERT_TRUE(o.has_location);
  TEST_ASSERT_EQUAL_STRING("PACK-DRONE-01", o.uas_id);
  TEST_ASSERT_EQUAL_INT32(100000000L, (int32_t)round_e7(o.lat));
  TEST_ASSERT_EQUAL_UINT16(2, o.msgs_seen);
}

static void test_reject_short_buffer() {
  uint8_t m[10] = {0};
  m[0] = hdr(ODID_T_BASIC_ID);
  OdidInfo o;
  TEST_ASSERT_EQUAL_INT(0, odid_decode(m, 10, &o));  // < 25 bytes -> rejected
  TEST_ASSERT_FALSE(o.has_basic_id);
}

static void test_pack_overclaim_no_overread() {
  // Pack claims 5 messages but only one fits: decode must stop at the buffer
  // end (ASan/UBSan would trip on any over-read here).
  uint8_t buf[3 + ODID_MSG_SIZE] = {0};
  buf[0] = hdr(ODID_T_PACK);
  buf[1] = ODID_MSG_SIZE;
  buf[2] = 5;  // lies: only room for 1
  make_basic_id(buf + 3, 1, 1, "ONLY-ONE");
  OdidInfo o;
  int n = odid_decode(buf, sizeof(buf), &o);
  TEST_ASSERT_EQUAL_INT(1, n);
  TEST_ASSERT_EQUAL_STRING("ONLY-ONE", o.uas_id);
}

static void test_pack_bad_single_size() {
  uint8_t buf[3 + ODID_MSG_SIZE] = {0};
  buf[0] = hdr(ODID_T_PACK);
  buf[1] = 24;  // not 25 -> malformed
  buf[2] = 1;
  OdidInfo o;
  TEST_ASSERT_EQUAL_INT(0, odid_decode(buf, sizeof(buf), &o));
}

static void test_null_and_zero_len() {
  OdidInfo o;
  TEST_ASSERT_EQUAL_INT(0, odid_decode(nullptr, 25, &o));
  uint8_t b = 0;
  TEST_ASSERT_EQUAL_INT(0, odid_decode(&b, 0, &o));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_basic_id);
  RUN_TEST(test_location_latlon);
  RUN_TEST(test_location_speed_highrange);
  RUN_TEST(test_operator_id);
  RUN_TEST(test_system_operator_location);
  RUN_TEST(test_id_padding_trimmed);
  RUN_TEST(test_nonprintable_stripped);
  RUN_TEST(test_message_pack);
  RUN_TEST(test_reject_short_buffer);
  RUN_TEST(test_pack_overclaim_no_overread);
  RUN_TEST(test_pack_bad_single_size);
  RUN_TEST(test_null_and_zero_len);
  return UNITY_END();
}
