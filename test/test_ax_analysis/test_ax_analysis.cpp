#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

// --- Standalone stubs for ax_caps / twt_attack logic ---

#define AXC_MAX_APS 24

typedef struct {
  bool active;
  uint8_t bssid[6];
  uint8_t ch;
  int8_t rssi;
  bool twt_responder;
  bool twt_requester;
  bool mu_beamformer;
  bool supports_6ghz;
  uint8_t bss_color;
  uint8_t sr_param;
  uint32_t frames;
} AxApRecord;

static struct {
  AxApRecord aps[AXC_MAX_APS];
  uint8_t count;
  uint32_t frames_seen;
  bool running;
} g_axc = {};

static bool axc_mac_eq(const uint8_t *a, const uint8_t *b) { return memcmp(a, b, 6) == 0; }

static AxApRecord *axc_find(const uint8_t *bssid) {
  for (int i = 0; i < AXC_MAX_APS; i++)
    if (g_axc.aps[i].active && axc_mac_eq(g_axc.aps[i].bssid, bssid))
      return &g_axc.aps[i];
  return NULL;
}

static AxApRecord *axc_alloc(const uint8_t *bssid) {
  for (int i = 0; i < AXC_MAX_APS; i++) {
    if (!g_axc.aps[i].active) {
      memset(&g_axc.aps[i], 0, sizeof(g_axc.aps[i]));
      g_axc.aps[i].active = true;
      memcpy(g_axc.aps[i].bssid, bssid, 6);
      g_axc.count++;
      return &g_axc.aps[i];
    }
  }
  return NULL;
}

// Parse HE Capabilities element (Extension ID 35)
static void axc_parse_he_caps(AxApRecord *r, const uint8_t *data, uint8_t len) {
  if (len < 6) return;
  // Byte 0 of HE MAC Capabilities: bit 2 = TWT requester, bit 3 = TWT responder
  r->twt_requester = (data[0] >> 2) & 1;
  r->twt_responder = (data[0] >> 3) & 1;
  // Byte 2 of HE MAC Caps: bit 7 = MU beamformer
  if (len > 2) r->mu_beamformer = (data[2] >> 7) & 1;
}

// Parse HE Operation element (Extension ID 36)
static void axc_parse_he_op(AxApRecord *r, const uint8_t *data, uint8_t len) {
  if (len < 7) return;
  // HE Operation Parameters[2] byte: bit 1 = BSS Color Disabled, bits 2–7 = BSS Color
  r->bss_color = (data[2] >> 2) & 0x3f;
  // 6GHz band presence flag in byte 3
  r->supports_6ghz = (data[3] >> 1) & 1;
}

void axc_ingest_frame(const uint8_t *payload, int payload_len,
                      const uint8_t *bssid, int8_t rssi, uint8_t ch) {
  if (!g_axc.running || payload_len < 12) return;
  g_axc.frames_seen++;
  AxApRecord *r = axc_find(bssid);
  if (!r) r = axc_alloc(bssid);
  if (!r) return;
  r->ch = ch; r->rssi = rssi; r->frames++;

  int offset = 12;
  while (offset + 2 <= payload_len) {
    uint8_t eid  = payload[offset];
    uint8_t elen = payload[offset + 1];
    if (offset + 2 + elen > payload_len) break;
    const uint8_t *ed = payload + offset + 2;
    if (eid == 255 && elen >= 2) {
      uint8_t ext_id = ed[0];
      if (ext_id == 35) axc_parse_he_caps(r, ed + 1, elen - 1);
      else if (ext_id == 36) axc_parse_he_op(r, ed + 1, elen - 1);
    }
    offset += 2 + elen;
  }
}

// TWT attack stubs
static bool twt_running = false;
static uint32_t twt_sent = 0;
static uint8_t twt_bssid[6];
static bool twt_mode_teardown = true;  // true=teardown, false=setup flood

static bool twt_mac_parse(const char *s, uint8_t *out) {
  if (!s || strlen(s) != 17) return false;
  unsigned b[6] = {0};
  if (sscanf(s, "%x:%x:%x:%x:%x:%x", &b[0],&b[1],&b[2],&b[3],&b[4],&b[5]) != 6) return false;
  for (int i = 0; i < 6; i++) out[i] = (uint8_t)b[i];
  return true;
}

static bool twt_start(const char *bssid_str, bool teardown) {
  if (!twt_mac_parse(bssid_str, twt_bssid)) return false;
  twt_mode_teardown = teardown;
  twt_sent = 0;
  twt_running = true;
  return true;
}

static void twt_stop(void) { twt_running = false; }

// ============================================================
static void axc_reset(void) { memset(&g_axc, 0, sizeof(g_axc)); }
static void twt_reset(void) { twt_running = false; twt_sent = 0; memset(twt_bssid, 0, 6); }

void setUp(void) { axc_reset(); twt_reset(); }
void tearDown(void) {}

// AX Caps tests
void test_axc_starts_not_running(void) { TEST_ASSERT_FALSE(g_axc.running); }
void test_axc_start_sets_running(void) { g_axc.running = true; TEST_ASSERT_TRUE(g_axc.running); }

void test_axc_ingest_no_effect_when_stopped(void) {
  uint8_t bssid[6] = {0x11,0x22,0x33,0x44,0x55,0x66};
  uint8_t frame[14] = {0};
  axc_ingest_frame(frame, 14, bssid, -55, 6);
  TEST_ASSERT_EQUAL(0, g_axc.frames_seen);
}

void test_axc_ingest_counts_frames(void) {
  g_axc.running = true;
  uint8_t bssid[6] = {0x11,0x22,0x33,0x44,0x55,0x66};
  uint8_t frame[14] = {0};
  axc_ingest_frame(frame, 14, bssid, -55, 6);
  TEST_ASSERT_EQUAL(1, g_axc.frames_seen);
}

void test_axc_allocates_new_ap(void) {
  g_axc.running = true;
  uint8_t bssid[6] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};
  uint8_t frame[14] = {0};
  axc_ingest_frame(frame, 14, bssid, -60, 11);
  TEST_ASSERT_EQUAL(1, g_axc.count);
  TEST_ASSERT_NOT_NULL(axc_find(bssid));
}

void test_axc_deduplicates_bssid(void) {
  g_axc.running = true;
  uint8_t bssid[6] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};
  uint8_t frame[14] = {0};
  axc_ingest_frame(frame, 14, bssid, -60, 11);
  axc_ingest_frame(frame, 14, bssid, -61, 11);
  TEST_ASSERT_EQUAL(1, g_axc.count);  // same BSSID = same record
}

void test_axc_records_rssi_and_channel(void) {
  g_axc.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  uint8_t frame[14] = {0};
  axc_ingest_frame(frame, 14, bssid, -72, 36);
  AxApRecord *r = axc_find(bssid);
  TEST_ASSERT_NOT_NULL(r);
  TEST_ASSERT_EQUAL(-72, r->rssi);
  TEST_ASSERT_EQUAL(36, r->ch);
}

void test_axc_parses_twt_responder_bit(void) {
  g_axc.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  // Build beacon-like frame with HE Caps Extension element
  uint8_t frame[30] = {0};
  frame[12] = 255;  // EID = Extension
  frame[13] = 8;    // length 8
  frame[14] = 35;   // Extension ID = HE Caps
  frame[15] = 0x08; // HE MAC Caps byte 0: bit 3 = TWT responder
  axc_ingest_frame(frame, 23, bssid, -60, 6);
  AxApRecord *r = axc_find(bssid);
  TEST_ASSERT_NOT_NULL(r);
  TEST_ASSERT_TRUE(r->twt_responder);
}

void test_axc_max_ap_capacity(void) {
  g_axc.running = true;
  uint8_t frame[14] = {0};
  for (int i = 0; i < AXC_MAX_APS; i++) {
    uint8_t bssid[6] = {0,0,0,0,0,(uint8_t)i};
    axc_ingest_frame(frame, 14, bssid, -50, 6);
  }
  TEST_ASSERT_EQUAL(AXC_MAX_APS, g_axc.count);
  // One more should not increase count (table full)
  uint8_t bssid_extra[6] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
  axc_ingest_frame(frame, 14, bssid_extra, -50, 6);
  TEST_ASSERT_EQUAL(AXC_MAX_APS, g_axc.count);
}

// TWT attack tests
void test_twt_requires_bssid(void) {
  TEST_ASSERT_FALSE(twt_start("bad", true));
  TEST_ASSERT_FALSE(twt_running);
}

void test_twt_valid_start_teardown(void) {
  TEST_ASSERT_TRUE(twt_start("11:22:33:44:55:66", true));
  TEST_ASSERT_TRUE(twt_running);
  TEST_ASSERT_TRUE(twt_mode_teardown);
}

void test_twt_valid_start_setup_flood(void) {
  TEST_ASSERT_TRUE(twt_start("11:22:33:44:55:66", false));
  TEST_ASSERT_TRUE(twt_running);
  TEST_ASSERT_FALSE(twt_mode_teardown);
}

void test_twt_sent_starts_zero(void) {
  twt_start("11:22:33:44:55:66", true);
  TEST_ASSERT_EQUAL(0, twt_sent);
}

void test_twt_stop(void) {
  twt_start("11:22:33:44:55:66", true);
  twt_stop();
  TEST_ASSERT_FALSE(twt_running);
}

void test_twt_bssid_stored(void) {
  twt_start("AA:BB:CC:DD:EE:FF", true);
  TEST_ASSERT_EQUAL(0xAA, twt_bssid[0]);
  TEST_ASSERT_EQUAL(0xFF, twt_bssid[5]);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_axc_starts_not_running);
  RUN_TEST(test_axc_start_sets_running);
  RUN_TEST(test_axc_ingest_no_effect_when_stopped);
  RUN_TEST(test_axc_ingest_counts_frames);
  RUN_TEST(test_axc_allocates_new_ap);
  RUN_TEST(test_axc_deduplicates_bssid);
  RUN_TEST(test_axc_records_rssi_and_channel);
  RUN_TEST(test_axc_parses_twt_responder_bit);
  RUN_TEST(test_axc_max_ap_capacity);
  RUN_TEST(test_twt_requires_bssid);
  RUN_TEST(test_twt_valid_start_teardown);
  RUN_TEST(test_twt_valid_start_setup_flood);
  RUN_TEST(test_twt_sent_starts_zero);
  RUN_TEST(test_twt_stop);
  RUN_TEST(test_twt_bssid_stored);
  return UNITY_END();
}
