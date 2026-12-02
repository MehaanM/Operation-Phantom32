#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

// --- Standalone stubs for twt_attack logic ---

#define TWT_MAX_FLOWS 8    // 802.11ax supports flow IDs 0-7

typedef enum { TWT_MODE_TEARDOWN = 0, TWT_MODE_SETUP_FLOOD } TwtMode;

typedef struct {
  bool running;
  uint8_t bssid[6];
  uint8_t sta[6];
  uint8_t ch;
  uint32_t sent;
  uint32_t errors;
  TwtMode mode;
  // Setup flood parameters
  uint32_t wake_interval_mantissa;
  uint8_t  wake_interval_exponent;
  uint16_t wake_duration;
} TwtState;

static TwtState g_twt = {};

static bool twt_mac_parse(const char *s, uint8_t *out) {
  if (!s || strlen(s) != 17) return false;
  unsigned b[6] = {0};
  if (sscanf(s, "%x:%x:%x:%x:%x:%x", &b[0],&b[1],&b[2],&b[3],&b[4],&b[5]) != 6) return false;
  for (int i = 0; i < 6; i++) out[i] = (uint8_t)b[i];
  return true;
}

static void twt_reset_state(void) { memset(&g_twt, 0, sizeof(g_twt)); }

static bool twt_start(const char *bssid_str, TwtMode mode, const char *sta_str) {
  if (!twt_mac_parse(bssid_str, g_twt.bssid)) return false;
  if (sta_str && strlen(sta_str) == 17) twt_mac_parse(sta_str, g_twt.sta);
  g_twt.mode  = mode;
  g_twt.sent  = 0;
  g_twt.errors = 0;
  g_twt.wake_interval_mantissa = 1;
  g_twt.wake_interval_exponent = 1;
  g_twt.wake_duration = 255;
  g_twt.running = true;
  return true;
}

static void twt_stop(void) { g_twt.running = false; }

// Build a TWT Teardown action frame stub
static size_t twt_build_teardown(uint8_t *buf, const uint8_t *dst, const uint8_t *src,
                                  uint8_t flow_id) {
  uint8_t *p = buf;
  *p++ = 0xd0; *p++ = 0x00;    // frame control: mgmt action
  *p++ = 0x3a; *p++ = 0x01;    // duration
  memcpy(p, dst, 6); p += 6;
  memcpy(p, src, 6); p += 6;
  memcpy(p, dst, 6); p += 6;   // BSSID
  *p++ = 0x00; *p++ = 0x00;    // seq ctrl
  *p++ = 0x1b;                  // category: Unprotected S1G / TWT (0x1b)
  *p++ = 0x01;                  // action: TWT Teardown
  *p++ = flow_id & 0x07;        // flow ID (3 bits)
  return (size_t)(p - buf);
}

// Build a TWT Setup Request action frame stub
static size_t twt_build_setup(uint8_t *buf, const uint8_t *dst, const uint8_t *src,
                               uint8_t flow_id, uint32_t mantissa, uint8_t exponent,
                               uint16_t duration) {
  uint8_t *p = buf;
  *p++ = 0xd0; *p++ = 0x00;
  *p++ = 0x3a; *p++ = 0x01;
  memcpy(p, dst, 6); p += 6;
  memcpy(p, src, 6); p += 6;
  memcpy(p, dst, 6); p += 6;
  *p++ = 0x00; *p++ = 0x00;
  *p++ = 0x1b;                  // category: Unprotected S1G
  *p++ = 0x06;                  // action: TWT Setup
  *p++ = 0x00;                  // dialog token
  // TWT element stub: id=26 len=15
  *p++ = 26; *p++ = 15;
  *p++ = (uint8_t)(flow_id & 0x07);    // NDP paging indicator, flow ID
  *p++ = 0x00;                          // TWT Request, TWT Setup Command
  *p++ = (uint8_t)(mantissa & 0xff);
  *p++ = (uint8_t)((mantissa >> 8) & 0xff);
  *p++ = exponent;
  *p++ = (uint8_t)(duration & 0xff);
  *p++ = (uint8_t)(duration >> 8);
  // Pad remaining element bytes
  for (int i = 0; i < 7; i++) *p++ = 0;
  return (size_t)(p - buf);
}

// ============================================================
void setUp(void) { twt_reset_state(); }
void tearDown(void) {}

void test_twt_requires_bssid(void) {
  TEST_ASSERT_FALSE(twt_start("bad", TWT_MODE_TEARDOWN, NULL));
  TEST_ASSERT_FALSE(g_twt.running);
}

void test_twt_valid_start_teardown(void) {
  TEST_ASSERT_TRUE(twt_start("11:22:33:44:55:66", TWT_MODE_TEARDOWN, NULL));
  TEST_ASSERT_TRUE(g_twt.running);
  TEST_ASSERT_EQUAL(TWT_MODE_TEARDOWN, g_twt.mode);
}

void test_twt_valid_start_setup_flood(void) {
  TEST_ASSERT_TRUE(twt_start("11:22:33:44:55:66", TWT_MODE_SETUP_FLOOD, NULL));
  TEST_ASSERT_EQUAL(TWT_MODE_SETUP_FLOOD, g_twt.mode);
}

void test_twt_bssid_stored(void) {
  twt_start("AA:BB:CC:DD:EE:FF", TWT_MODE_TEARDOWN, NULL);
  TEST_ASSERT_EQUAL(0xAA, g_twt.bssid[0]);
  TEST_ASSERT_EQUAL(0xFF, g_twt.bssid[5]);
}

void test_twt_sent_starts_zero(void) {
  twt_start("11:22:33:44:55:66", TWT_MODE_TEARDOWN, NULL);
  TEST_ASSERT_EQUAL(0, g_twt.sent);
}

void test_twt_errors_starts_zero(void) {
  twt_start("11:22:33:44:55:66", TWT_MODE_TEARDOWN, NULL);
  TEST_ASSERT_EQUAL(0, g_twt.errors);
}

void test_twt_stop_clears_running(void) {
  twt_start("11:22:33:44:55:66", TWT_MODE_TEARDOWN, NULL);
  twt_stop();
  TEST_ASSERT_FALSE(g_twt.running);
}

void test_twt_teardown_frame_built_correctly(void) {
  uint8_t buf[64];
  uint8_t dst[6] = {0x11,0x22,0x33,0x44,0x55,0x66};
  uint8_t src[6] = {0x02,0xAA,0xBB,0xCC,0xDD,0xEE};
  size_t n = twt_build_teardown(buf, dst, src, 3);
  TEST_ASSERT_TRUE(n > 0);
  TEST_ASSERT_EQUAL(0xd0, buf[0]);   // management action frame
  TEST_ASSERT_EQUAL(0x1b, buf[24]);  // category = Unprotected S1G
  TEST_ASSERT_EQUAL(0x01, buf[25]);  // action = teardown
  TEST_ASSERT_EQUAL(3, buf[26]);     // flow ID
}

void test_twt_setup_frame_built_correctly(void) {
  uint8_t buf[64];
  uint8_t dst[6] = {0x11,0x22,0x33,0x44,0x55,0x66};
  uint8_t src[6] = {0x02,0xAA,0xBB,0xCC,0xDD,0xEE};
  size_t n = twt_build_setup(buf, dst, src, 2, 0xFFFF, 15, 255);
  TEST_ASSERT_TRUE(n > 0);
  TEST_ASSERT_EQUAL(0x1b, buf[24]);  // category
  TEST_ASSERT_EQUAL(0x06, buf[25]);  // action = setup
}

void test_twt_max_flow_id_7(void) {
  uint8_t buf[64];
  uint8_t dst[6] = {0};
  uint8_t src[6] = {0x02};
  for (uint8_t fid = 0; fid < TWT_MAX_FLOWS; fid++) {
    size_t n = twt_build_teardown(buf, dst, src, fid);
    TEST_ASSERT_TRUE(n > 0);
    TEST_ASSERT_EQUAL(fid, buf[26] & 0x07);
  }
}

void test_twt_setup_params_default(void) {
  twt_start("11:22:33:44:55:66", TWT_MODE_SETUP_FLOOD, NULL);
  TEST_ASSERT_EQUAL(1, g_twt.wake_interval_mantissa);
  TEST_ASSERT_EQUAL(1, g_twt.wake_interval_exponent);
  TEST_ASSERT_EQUAL(255, g_twt.wake_duration);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_twt_requires_bssid);
  RUN_TEST(test_twt_valid_start_teardown);
  RUN_TEST(test_twt_valid_start_setup_flood);
  RUN_TEST(test_twt_bssid_stored);
  RUN_TEST(test_twt_sent_starts_zero);
  RUN_TEST(test_twt_errors_starts_zero);
  RUN_TEST(test_twt_stop_clears_running);
  RUN_TEST(test_twt_teardown_frame_built_correctly);
  RUN_TEST(test_twt_setup_frame_built_correctly);
  RUN_TEST(test_twt_max_flow_id_7);
  RUN_TEST(test_twt_setup_params_default);
  return UNITY_END();
}
