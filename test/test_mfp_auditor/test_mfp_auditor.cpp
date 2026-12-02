#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

// --- Standalone stubs for mfp_auditor logic ---

typedef enum { MFP_NO_MFP=0, MFP_CAPABLE, MFP_REQUIRED, MFP_BYPASSED } MfpStatus;

#define MFPA_MAX_APS 24

typedef struct {
  bool active;
  uint8_t bssid[6];
  char ssid[33];
  MfpStatus status;
  bool mfpc;   // Management Frame Protection Capable
  bool mfpr;   // Management Frame Protection Required
  bool bypass_detected;
  uint32_t unprotected_count;
  uint32_t frames;
} MfpApRecord;

static struct {
  MfpApRecord aps[MFPA_MAX_APS];
  uint8_t count;
  uint32_t total_frames;
  uint32_t bypass_events;
  bool running;
} g_mfpa = {};

static bool mfpa_mac_eq(const uint8_t *a, const uint8_t *b) { return memcmp(a, b, 6) == 0; }

static MfpApRecord *mfpa_find(const uint8_t *bssid) {
  for (int i = 0; i < MFPA_MAX_APS; i++)
    if (g_mfpa.aps[i].active && mfpa_mac_eq(g_mfpa.aps[i].bssid, bssid))
      return &g_mfpa.aps[i];
  return NULL;
}

static MfpApRecord *mfpa_alloc(const uint8_t *bssid) {
  for (int i = 0; i < MFPA_MAX_APS; i++) {
    if (!g_mfpa.aps[i].active) {
      memset(&g_mfpa.aps[i], 0, sizeof(g_mfpa.aps[i]));
      g_mfpa.aps[i].active = true;
      memcpy(g_mfpa.aps[i].bssid, bssid, 6);
      g_mfpa.count++;
      return &g_mfpa.aps[i];
    }
  }
  return NULL;
}

// Parse RSN element (EID=48) for MFPC/MFPR bits
static void mfpa_parse_rsn(MfpApRecord *r, const uint8_t *data, uint8_t len) {
  // RSN layout: version(2) group_cipher(4) pairwise_count(2) pairwise_list(n*4) ...
  if (len < 10) return;
  // pairwise_count is at offset 6 (after version + group cipher)
  uint16_t pairwise_count = data[6] | ((uint16_t)data[7] << 8);
  uint16_t akm_count_offset = 8 + pairwise_count * 4;
  if (akm_count_offset + 2 > len) return;
  uint16_t akm_count = data[akm_count_offset] | ((uint16_t)data[akm_count_offset + 1] << 8);
  uint16_t caps_offset = akm_count_offset + 2 + akm_count * 4;
  if (caps_offset + 2 > len) return;
  uint16_t caps = data[caps_offset] | ((uint16_t)data[caps_offset + 1] << 8);
  r->mfpc = (caps >> 7) & 1;  // bit 7 = MFPC
  r->mfpr = (caps >> 6) & 1;  // bit 6 = MFPR
  if (r->mfpr)       r->status = MFP_REQUIRED;
  else if (r->mfpc)  r->status = MFP_CAPABLE;
  else               r->status = MFP_NO_MFP;
}

// Check if a received management frame may indicate bypass
// frame_type: 0=deauth, 1=disassoc
static void mfpa_check_frame(const uint8_t *bssid, uint8_t frame_type) {
  if (!g_mfpa.running) return;
  MfpApRecord *r = mfpa_find(bssid);
  if (!r) return;
  if (r->status == MFP_REQUIRED) {
    r->unprotected_count++;
    r->bypass_detected = true;
    r->status = MFP_BYPASSED;
    g_mfpa.bypass_events++;
  }
}

static void mfpa_ingest_beacon(const uint8_t *payload, int len, const uint8_t *bssid, int8_t rssi) {
  if (!g_mfpa.running || len < 12) return;
  g_mfpa.total_frames++;
  MfpApRecord *r = mfpa_find(bssid);
  if (!r) r = mfpa_alloc(bssid);
  if (!r) return;
  r->frames++;
  int offset = 12;
  while (offset + 2 <= len) {
    uint8_t eid  = payload[offset];
    uint8_t elen = payload[offset + 1];
    if (offset + 2 + elen > len) break;
    const uint8_t *ed = payload + offset + 2;
    if (eid == 0 && elen <= 32) { memcpy(r->ssid, ed, elen); r->ssid[elen] = 0; }
    else if (eid == 48) mfpa_parse_rsn(r, ed, elen);
    offset += 2 + elen;
  }
}

// ============================================================
static void mfpa_reset(void) { memset(&g_mfpa, 0, sizeof(g_mfpa)); }

void setUp(void) { mfpa_reset(); }
void tearDown(void) {}

void test_mfpa_starts_stopped(void) { TEST_ASSERT_FALSE(g_mfpa.running); }

void test_mfpa_no_ingest_when_stopped(void) {
  uint8_t bssid[6] = {0x11,0x22,0x33,0x44,0x55,0x66};
  uint8_t frame[14] = {0};
  mfpa_ingest_beacon(frame, 14, bssid, -60);
  TEST_ASSERT_EQUAL(0, g_mfpa.total_frames);
}

void test_mfpa_ingest_counts_when_running(void) {
  g_mfpa.running = true;
  uint8_t bssid[6] = {0x11,0x22,0x33,0x44,0x55,0x66};
  uint8_t frame[14] = {0};
  mfpa_ingest_beacon(frame, 14, bssid, -60);
  TEST_ASSERT_EQUAL(1, g_mfpa.total_frames);
}

void test_mfpa_ap_allocated(void) {
  g_mfpa.running = true;
  uint8_t bssid[6] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};
  uint8_t frame[14] = {0};
  mfpa_ingest_beacon(frame, 14, bssid, -55);
  TEST_ASSERT_EQUAL(1, g_mfpa.count);
  TEST_ASSERT_NOT_NULL(mfpa_find(bssid));
}

void test_mfpa_default_status_no_mfp(void) {
  g_mfpa.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  uint8_t frame[14] = {0};
  mfpa_ingest_beacon(frame, 14, bssid, -60);
  MfpApRecord *r = mfpa_find(bssid);
  TEST_ASSERT_NOT_NULL(r);
  TEST_ASSERT_EQUAL(MFP_NO_MFP, r->status);
  TEST_ASSERT_FALSE(r->mfpc);
  TEST_ASSERT_FALSE(r->mfpr);
}

// Build a minimal RSN element with MFPC bit set
void test_mfpa_detects_mfpc(void) {
  g_mfpa.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};

  // RSN: version=1, group=00:0F:AC:04, pairwise_count=1, pairwise=00:0F:AC:04,
  //      akm_count=1, akm=00:0F:AC:02, caps: MFPC=bit7
  uint8_t rsn[] = {
    0x01,0x00,                   // version
    0x00,0x0F,0xAC,0x04,         // group cipher
    0x01,0x00,                   // pairwise count=1
    0x00,0x0F,0xAC,0x04,         // pairwise
    0x01,0x00,                   // akm count=1
    0x00,0x0F,0xAC,0x02,         // akm PSK
    0x80,0x00,                   // RSN caps: bit 7 = MFPC
  };

  // Build beacon payload: 12 fixed bytes + RSN element
  uint8_t frame[14 + 2 + sizeof(rsn)];
  memset(frame, 0, sizeof(frame));
  frame[12] = 48;             // EID = RSN
  frame[13] = sizeof(rsn);
  memcpy(frame + 14, rsn, sizeof(rsn));

  mfpa_ingest_beacon(frame, (int)sizeof(frame), bssid, -60);
  MfpApRecord *r = mfpa_find(bssid);
  TEST_ASSERT_NOT_NULL(r);
  TEST_ASSERT_TRUE(r->mfpc);
  TEST_ASSERT_FALSE(r->mfpr);
  TEST_ASSERT_EQUAL(MFP_CAPABLE, r->status);
}

void test_mfpa_bypass_detected_on_unprotected_deauth(void) {
  g_mfpa.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  MfpApRecord *r = mfpa_alloc(bssid);
  r->status = MFP_REQUIRED;
  r->mfpc = r->mfpr = true;

  mfpa_check_frame(bssid, 0);  // 0 = deauth
  TEST_ASSERT_TRUE(r->bypass_detected);
  TEST_ASSERT_EQUAL(MFP_BYPASSED, r->status);
  TEST_ASSERT_EQUAL(1, r->unprotected_count);
  TEST_ASSERT_EQUAL(1, g_mfpa.bypass_events);
}

void test_mfpa_no_bypass_if_not_required(void) {
  g_mfpa.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  MfpApRecord *r = mfpa_alloc(bssid);
  r->status = MFP_CAPABLE;  // only capable, not required

  mfpa_check_frame(bssid, 0);
  TEST_ASSERT_FALSE(r->bypass_detected);
  TEST_ASSERT_EQUAL(0, g_mfpa.bypass_events);
}

void test_mfpa_bypass_check_stopped_does_nothing(void) {
  g_mfpa.running = false;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  MfpApRecord *r = mfpa_alloc(bssid);
  r->status = MFP_REQUIRED;
  mfpa_check_frame(bssid, 0);
  TEST_ASSERT_FALSE(r->bypass_detected);
}

void test_mfpa_multiple_aps(void) {
  g_mfpa.running = true;
  uint8_t frame[14] = {0};
  for (int i = 0; i < 4; i++) {
    uint8_t bssid[6] = {0,0,0,0,0,(uint8_t)i};
    mfpa_ingest_beacon(frame, 14, bssid, -50);
  }
  TEST_ASSERT_EQUAL(4, g_mfpa.count);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_mfpa_starts_stopped);
  RUN_TEST(test_mfpa_no_ingest_when_stopped);
  RUN_TEST(test_mfpa_ingest_counts_when_running);
  RUN_TEST(test_mfpa_ap_allocated);
  RUN_TEST(test_mfpa_default_status_no_mfp);
  RUN_TEST(test_mfpa_detects_mfpc);
  RUN_TEST(test_mfpa_bypass_detected_on_unprotected_deauth);
  RUN_TEST(test_mfpa_no_bypass_if_not_required);
  RUN_TEST(test_mfpa_bypass_check_stopped_does_nothing);
  RUN_TEST(test_mfpa_multiple_aps);
  return UNITY_END();
}
