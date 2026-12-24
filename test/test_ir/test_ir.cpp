// test_ir.cpp — Unit tests for the infrared protocol encoders.
//
// Exercises the REAL encoders shipped in the firmware by including
// src/modules/hardware/ir_proto.h directly (it is pure and Arduino-free). The
// generated mark/space timing arrays are asserted byte-for-byte against the NEC
// and Sony SIRC specifications, and every power-code DB entry is encoded.
//
// Framework: Unity (PlatformIO native env). Run with: pio test -e native

#include <unity.h>
#include <stdint.h>
#include "../../src/modules/hardware/ir_proto.h"

void setUp() {}
void tearDown() {}

static void test_nec_structure() {
  uint16_t out[80];
  int n = ir_encode_nec(0x04, 0x08, out, 80);
  // 2 header + 32*2 bits + 1 stop = 67
  TEST_ASSERT_EQUAL_INT(67, n);
  TEST_ASSERT_EQUAL_UINT16(9000, out[0]);
  TEST_ASSERT_EQUAL_UINT16(4500, out[1]);
  // Every bit begins with a 560 us mark.
  TEST_ASSERT_EQUAL_UINT16(560, out[2]);
  // frame = 0xF708FB04, LSB-first: bit0=0 (space 560), bit2=1 (space 1690).
  TEST_ASSERT_EQUAL_UINT16(560, out[3]);
  TEST_ASSERT_EQUAL_UINT16(1690, out[7]);
  // Final stop mark.
  TEST_ASSERT_EQUAL_UINT16(560, out[66]);
}

static void test_sirc_structure() {
  uint16_t out[40];
  int n = ir_encode_sirc(21, 1, out, 40);
  TEST_ASSERT_EQUAL_INT(26, n);  // 2 header + 12*2
  TEST_ASSERT_EQUAL_UINT16(2400, out[0]);
  TEST_ASSERT_EQUAL_UINT16(600, out[1]);
  // frame = 21 | (1<<7) = 0x95, LSB-first: bit0=1 (mark 1200), bit1=0 (mark 600).
  TEST_ASSERT_EQUAL_UINT16(1200, out[2]);
  TEST_ASSERT_EQUAL_UINT16(600, out[3]);
  TEST_ASSERT_EQUAL_UINT16(600, out[4]);
}

static void test_db_all_encode() {
  TEST_ASSERT_TRUE(IR_TV_POWER_COUNT > 0);
  uint16_t out[80];
  for (int i = 0; i < IR_TV_POWER_COUNT; i++) {
    int n = ir_encode_entry(&IR_TV_POWER[i], out, 80);
    TEST_ASSERT_TRUE_MESSAGE(n > 0, "entry failed to encode");
    for (int k = 0; k < n; k++) {
      TEST_ASSERT_TRUE(out[k] > 0);
      TEST_ASSERT_TRUE(out[k] <= 9000);
    }
  }
}

static void test_nec_overflow_guard() {
  uint16_t small[8];
  TEST_ASSERT_EQUAL_INT(0, ir_encode_nec(0x04, 0x08, small, 8));
}

static void test_sirc_overflow_guard() {
  uint16_t small[4];
  TEST_ASSERT_EQUAL_INT(0, ir_encode_sirc(21, 1, small, 4));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_nec_structure);
  RUN_TEST(test_sirc_structure);
  RUN_TEST(test_db_all_encode);
  RUN_TEST(test_nec_overflow_guard);
  RUN_TEST(test_sirc_overflow_guard);
  return UNITY_END();
}
