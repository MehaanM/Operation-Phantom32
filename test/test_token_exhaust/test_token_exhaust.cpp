#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

// --- Standalone stubs for token_exhaust logic ---
// SAE anti-clogging token exhaustion. Sends SAE Commit frames
// with random source MACs using EC group 19 (P-256) and 20 (P-384).

#define TE_SCALAR_LEN_19  32   // 256-bit scalar for group 19
#define TE_SCALAR_LEN_20  48   // 384-bit scalar for group 20
#define TE_MAX_RATE       500  // max sends per second

typedef struct {
  bool running;
  uint8_t bssid[6];
  uint8_t ch;
  uint32_t sent;
  uint32_t errors;
  uint32_t max_rate;
  bool rotate_src;
  uint8_t last_src[6];
} TeState;

static TeState g_te = {};

static bool te_mac_parse(const char *s, uint8_t *out) {
  if (!s || strlen(s) != 17) return false;
  unsigned b[6] = {0};
  if (sscanf(s, "%x:%x:%x:%x:%x:%x", &b[0],&b[1],&b[2],&b[3],&b[4],&b[5]) != 6) return false;
  for (int i = 0; i < 6; i++) out[i] = (uint8_t)b[i];
  return true;
}

static void te_reset(void) { memset(&g_te, 0, sizeof(g_te)); g_te.max_rate = 100; g_te.rotate_src = true; }

static bool te_start(const char *bssid_str, uint32_t max_rate) {
  if (!te_mac_parse(bssid_str, g_te.bssid)) return false;
  if (max_rate < 1) max_rate = 1;
  if (max_rate > TE_MAX_RATE) max_rate = TE_MAX_RATE;
  g_te.max_rate = max_rate;
  g_te.sent = 0;
  g_te.errors = 0;
  g_te.running = true;
  return true;
}

static void te_stop(void) { g_te.running = false; }

// Build a minimal SAE Commit (Authentication frame, seq=1, alg=3)
// group: 19 or 20
static size_t te_build_sae_commit(uint8_t *buf, const uint8_t *dst, const uint8_t *src,
                                   uint16_t group) {
  uint8_t *p = buf;
  *p++ = 0xb0; *p++ = 0x00;      // frame control: auth
  *p++ = 0x3a; *p++ = 0x01;      // duration
  memcpy(p, dst, 6); p += 6;
  memcpy(p, src, 6); p += 6;
  memcpy(p, dst, 6); p += 6;     // BSSID
  *p++ = 0x00; *p++ = 0x00;      // seq ctrl
  // Auth header: alg=3 (SAE), seq=1, status=0
  *p++ = 0x03; *p++ = 0x00;      // auth alg: SAE
  *p++ = 0x01; *p++ = 0x00;      // auth seq: 1 (Commit)
  *p++ = 0x00; *p++ = 0x00;      // status: success
  // Finite Cyclic Group (2 bytes)
  *p++ = (uint8_t)(group & 0xff);
  *p++ = (uint8_t)(group >> 8);
  // Scalar and Element: group 19 = 32 bytes, group 20 = 48 bytes
  uint8_t scalar_len = (group == 20) ? TE_SCALAR_LEN_20 : TE_SCALAR_LEN_19;
  for (int i = 0; i < scalar_len; i++) *p++ = (uint8_t)(i + 1);  // fake scalar
  for (int i = 0; i < scalar_len * 2; i++) *p++ = (uint8_t)(i + 1);  // fake element (2 coords)
  return (size_t)(p - buf);
}

// Generate a random-ish source MAC (locally administered)
static void te_gen_src_mac(uint8_t *out, uint32_t seed) {
  out[0] = 0x02;
  out[1] = (uint8_t)(seed >> 24);
  out[2] = (uint8_t)(seed >> 16);
  out[3] = (uint8_t)(seed >> 8);
  out[4] = (uint8_t)(seed);
  out[5] = (uint8_t)(seed * 31 + 7);
}

// ============================================================
void setUp(void) { te_reset(); }
void tearDown(void) {}

void test_te_requires_bssid(void) {
  TEST_ASSERT_FALSE(te_start("bad", 100));
  TEST_ASSERT_FALSE(te_start(NULL, 100));
}

void test_te_valid_start(void) {
  TEST_ASSERT_TRUE(te_start("11:22:33:44:55:66", 100));
  TEST_ASSERT_TRUE(g_te.running);
}

void test_te_bssid_stored(void) {
  te_start("AA:BB:CC:DD:EE:FF", 50);
  TEST_ASSERT_EQUAL(0xAA, g_te.bssid[0]);
  TEST_ASSERT_EQUAL(0xFF, g_te.bssid[5]);
}

void test_te_rate_stored(void) {
  te_start("11:22:33:44:55:66", 200);
  TEST_ASSERT_EQUAL(200, g_te.max_rate);
}

void test_te_rate_clamp_min(void) {
  te_start("11:22:33:44:55:66", 0);
  TEST_ASSERT_EQUAL(1, g_te.max_rate);
}

void test_te_rate_clamp_max(void) {
  te_start("11:22:33:44:55:66", 9999);
  TEST_ASSERT_EQUAL(TE_MAX_RATE, g_te.max_rate);
}

void test_te_sent_starts_zero(void) {
  te_start("11:22:33:44:55:66", 100);
  TEST_ASSERT_EQUAL(0, g_te.sent);
}

void test_te_errors_starts_zero(void) {
  te_start("11:22:33:44:55:66", 100);
  TEST_ASSERT_EQUAL(0, g_te.errors);
}

void test_te_stop_clears_running(void) {
  te_start("11:22:33:44:55:66", 100);
  te_stop();
  TEST_ASSERT_FALSE(g_te.running);
}

void test_te_sae_commit_group19_built(void) {
  uint8_t buf[200];
  uint8_t dst[6] = {0x11,0x22,0x33,0x44,0x55,0x66};
  uint8_t src[6] = {0x02,0x00,0x00,0x00,0x00,0x01};
  size_t n = te_build_sae_commit(buf, dst, src, 19);
  TEST_ASSERT_TRUE(n > 0);
  TEST_ASSERT_EQUAL(0xb0, buf[0]);   // auth frame control
  TEST_ASSERT_EQUAL(0x03, buf[24]);  // auth alg SAE
  TEST_ASSERT_EQUAL(0x01, buf[26]);  // seq = 1 (Commit)
  // group field at offset 30
  uint16_t group = buf[30] | ((uint16_t)buf[31] << 8);
  TEST_ASSERT_EQUAL(19, group);
}

void test_te_sae_commit_group20_built(void) {
  uint8_t buf[200];
  uint8_t dst[6] = {0x11,0x22,0x33,0x44,0x55,0x66};
  uint8_t src[6] = {0x02,0x00,0x00,0x00,0x00,0x01};
  size_t n = te_build_sae_commit(buf, dst, src, 20);
  TEST_ASSERT_TRUE(n > 0);
  uint16_t group = buf[30] | ((uint16_t)buf[31] << 8);
  TEST_ASSERT_EQUAL(20, group);
  // group 20 scalar is 48 bytes, so total frame is larger than group 19
  uint8_t buf19[200];
  size_t n19 = te_build_sae_commit(buf19, dst, src, 19);
  TEST_ASSERT_TRUE(n > n19);
}

void test_te_src_mac_locally_administered(void) {
  uint8_t mac[6];
  te_gen_src_mac(mac, 0xDEADBEEF);
  TEST_ASSERT_EQUAL(0x02, mac[0]);  // LA bit set, multicast bit clear
}

void test_te_src_mac_varies_per_seed(void) {
  uint8_t mac1[6], mac2[6];
  te_gen_src_mac(mac1, 0x11111111);
  te_gen_src_mac(mac2, 0x22222222);
  TEST_ASSERT_FALSE(memcmp(mac1, mac2, 6) == 0);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_te_requires_bssid);
  RUN_TEST(test_te_valid_start);
  RUN_TEST(test_te_bssid_stored);
  RUN_TEST(test_te_rate_stored);
  RUN_TEST(test_te_rate_clamp_min);
  RUN_TEST(test_te_rate_clamp_max);
  RUN_TEST(test_te_sent_starts_zero);
  RUN_TEST(test_te_errors_starts_zero);
  RUN_TEST(test_te_stop_clears_running);
  RUN_TEST(test_te_sae_commit_group19_built);
  RUN_TEST(test_te_sae_commit_group20_built);
  RUN_TEST(test_te_src_mac_locally_administered);
  RUN_TEST(test_te_src_mac_varies_per_seed);
  return UNITY_END();
}
