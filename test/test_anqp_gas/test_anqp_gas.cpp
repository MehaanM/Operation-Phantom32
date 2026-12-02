#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// --- Stubs for ANQP flood module ---

typedef struct {
  bool running;
  uint8_t bssid[6];
  uint8_t ch;
  uint32_t sent;
  uint32_t errors;
  uint8_t dialog_token;
  bool rotate_src;
} AnqpState;

static AnqpState g_af;

static void af_reset(void) {
  memset(&g_af, 0, sizeof(g_af));
  g_af.dialog_token = 1;
  g_af.rotate_src = true;
}

static bool af_parse_bssid(const char *bs, uint8_t *out) {
  if (!bs || strlen(bs) != 17) return false;
  unsigned b[6] = {0};
  if (sscanf(bs, "%x:%x:%x:%x:%x:%x", &b[0],&b[1],&b[2],&b[3],&b[4],&b[5]) != 6) return false;
  for (int i = 0; i < 6; i++) out[i] = (uint8_t)b[i];
  return true;
}

static bool af_start(const char *bssid_str, uint8_t ch) {
  uint8_t bssid[6];
  if (!af_parse_bssid(bssid_str, bssid)) return false;
  memcpy(g_af.bssid, bssid, 6);
  g_af.ch = ch;
  g_af.sent = 0;
  g_af.errors = 0;
  g_af.dialog_token = 1;
  g_af.running = true;
  return true;
}

static void af_stop(void) {
  g_af.running = false;
}

static uint8_t af_next_token(void) {
  uint8_t t = g_af.dialog_token++;
  if (g_af.dialog_token == 0) g_af.dialog_token = 1;
  return t;
}

// --- Stubs for GAS attack module ---

#define GA_MAX_SLOTS 16

typedef struct {
  uint8_t src[6];
  uint8_t token;
  bool active;
} GasSlot;

typedef struct {
  bool running;
  uint8_t bssid[6];
  uint32_t sent;
  uint32_t errors;
  uint32_t max_concurrent;
  GasSlot slots[GA_MAX_SLOTS];
} GasState;

static GasState g_ga;

static void ga_reset(void) {
  memset(&g_ga, 0, sizeof(g_ga));
  g_ga.max_concurrent = 8;
}

static bool ga_start(const char *bssid_str, uint32_t concurrent) {
  uint8_t bssid[6];
  if (!af_parse_bssid(bssid_str, bssid)) return false;
  memcpy(g_ga.bssid, bssid, 6);
  if (concurrent < 1) concurrent = 1;
  if (concurrent > GA_MAX_SLOTS) concurrent = GA_MAX_SLOTS;
  g_ga.max_concurrent = concurrent;
  for (uint32_t i = 0; i < concurrent; i++) {
    for (int j = 0; j < 6; j++) g_ga.slots[i].src[j] = (uint8_t)(0x02 + i * 0x10 + j);
    g_ga.slots[i].token = (uint8_t)(i + 1);
    g_ga.slots[i].active = true;
  }
  g_ga.running = true;
  return true;
}

static void ga_stop(void) {
  g_ga.running = false;
}

// ============================================================
void setUp(void) {
  af_reset();
  ga_reset();
}

void tearDown(void) {}

// ANQP tests
void test_anqp_requires_bssid(void) {
  TEST_ASSERT_FALSE(af_start(NULL, 6));
  TEST_ASSERT_FALSE(af_start("", 6));
  TEST_ASSERT_FALSE(af_start("11:22:33", 6));
}

void test_anqp_valid_bssid(void) {
  TEST_ASSERT_TRUE(af_start("11:22:33:44:55:66", 6));
  TEST_ASSERT_TRUE(g_af.running);
}

void test_anqp_bssid_parsed_correctly(void) {
  af_start("AA:BB:CC:DD:EE:FF", 6);
  TEST_ASSERT_EQUAL(0xAA, g_af.bssid[0]);
  TEST_ASSERT_EQUAL(0xFF, g_af.bssid[5]);
}

void test_anqp_channel_stored(void) {
  af_start("11:22:33:44:55:66", 11);
  TEST_ASSERT_EQUAL(11, g_af.ch);
}

void test_anqp_starts_running(void) {
  af_start("11:22:33:44:55:66", 6);
  TEST_ASSERT_TRUE(g_af.running);
}

void test_anqp_stop_clears_running(void) {
  af_start("11:22:33:44:55:66", 6);
  af_stop();
  TEST_ASSERT_FALSE(g_af.running);
}

void test_anqp_sent_starts_zero(void) {
  af_start("11:22:33:44:55:66", 6);
  TEST_ASSERT_EQUAL(0, g_af.sent);
}

void test_anqp_dialog_token_starts_at_1(void) {
  af_start("11:22:33:44:55:66", 6);
  TEST_ASSERT_EQUAL(1, g_af.dialog_token);
}

void test_anqp_dialog_token_increments(void) {
  af_start("11:22:33:44:55:66", 6);
  uint8_t t1 = af_next_token();
  uint8_t t2 = af_next_token();
  TEST_ASSERT_EQUAL(1, t1);
  TEST_ASSERT_EQUAL(2, t2);
}

void test_anqp_dialog_token_wraps_at_255(void) {
  af_start("11:22:33:44:55:66", 6);
  g_af.dialog_token = 255;
  uint8_t t = af_next_token();
  TEST_ASSERT_EQUAL(255, t);
  TEST_ASSERT_EQUAL(1, g_af.dialog_token);  // wrapped
}

void test_anqp_rotate_src_default_true(void) {
  af_start("11:22:33:44:55:66", 6);
  TEST_ASSERT_TRUE(g_af.rotate_src);
}

void test_anqp_errors_starts_zero(void) {
  af_start("11:22:33:44:55:66", 6);
  TEST_ASSERT_EQUAL(0, g_af.errors);
}

// GAS tests
void test_gas_requires_bssid(void) {
  TEST_ASSERT_FALSE(ga_start("bad", 4));
}

void test_gas_valid_start(void) {
  TEST_ASSERT_TRUE(ga_start("11:22:33:44:55:66", 4));
  TEST_ASSERT_TRUE(g_ga.running);
}

void test_gas_concurrent_clamp_min(void) {
  ga_start("11:22:33:44:55:66", 0);
  TEST_ASSERT_EQUAL(1, g_ga.max_concurrent);
}

void test_gas_concurrent_clamp_max(void) {
  ga_start("11:22:33:44:55:66", 100);
  TEST_ASSERT_EQUAL(GA_MAX_SLOTS, g_ga.max_concurrent);
}

void test_gas_slots_initialized(void) {
  ga_start("11:22:33:44:55:66", 4);
  for (uint32_t i = 0; i < 4; i++) {
    TEST_ASSERT_TRUE(g_ga.slots[i].active);
    TEST_ASSERT_NOT_EQUAL(0, g_ga.slots[i].token);
  }
}

void test_gas_slots_not_active_beyond_concurrent(void) {
  ga_start("11:22:33:44:55:66", 2);
  TEST_ASSERT_FALSE(g_ga.slots[2].active);
  TEST_ASSERT_FALSE(g_ga.slots[3].active);
}

void test_gas_sent_starts_zero(void) {
  ga_start("11:22:33:44:55:66", 4);
  TEST_ASSERT_EQUAL(0, g_ga.sent);
}

void test_gas_stop(void) {
  ga_start("11:22:33:44:55:66", 4);
  ga_stop();
  TEST_ASSERT_FALSE(g_ga.running);
}

void test_gas_bssid_stored(void) {
  ga_start("DE:AD:BE:EF:00:11", 4);
  TEST_ASSERT_EQUAL(0xDE, g_ga.bssid[0]);
  TEST_ASSERT_EQUAL(0x11, g_ga.bssid[5]);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_anqp_requires_bssid);
  RUN_TEST(test_anqp_valid_bssid);
  RUN_TEST(test_anqp_bssid_parsed_correctly);
  RUN_TEST(test_anqp_channel_stored);
  RUN_TEST(test_anqp_starts_running);
  RUN_TEST(test_anqp_stop_clears_running);
  RUN_TEST(test_anqp_sent_starts_zero);
  RUN_TEST(test_anqp_dialog_token_starts_at_1);
  RUN_TEST(test_anqp_dialog_token_increments);
  RUN_TEST(test_anqp_dialog_token_wraps_at_255);
  RUN_TEST(test_anqp_rotate_src_default_true);
  RUN_TEST(test_anqp_errors_starts_zero);
  RUN_TEST(test_gas_requires_bssid);
  RUN_TEST(test_gas_valid_start);
  RUN_TEST(test_gas_concurrent_clamp_min);
  RUN_TEST(test_gas_concurrent_clamp_max);
  RUN_TEST(test_gas_slots_initialized);
  RUN_TEST(test_gas_slots_not_active_beyond_concurrent);
  RUN_TEST(test_gas_sent_starts_zero);
  RUN_TEST(test_gas_stop);
  RUN_TEST(test_gas_bssid_stored);
  return UNITY_END();
}
