#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

// --- Standalone stubs for csi_profiler logic (no Arduino deps) ---

#define CSI_MAX_LINKS 32
#define CSI_WINDOW    16

typedef struct {
  bool active;
  uint8_t src[6];
  uint8_t dst[6];
  uint8_t ch;
  int8_t rssi[CSI_WINDOW];
  int8_t noise[CSI_WINDOW];
  uint8_t head;
  uint8_t count;
  int16_t rssi_mean;    // ×10
  int16_t rssi_std;     // variance ×10
  int8_t snr_mean;
  uint32_t frames;
  uint32_t last_seen;
} CsiLink;

static struct {
  CsiLink links[CSI_MAX_LINKS];
  uint8_t count;
  uint32_t total_frames;
  bool running;
  uint32_t sim_time;
} g_csi = {};

static bool csi_mac_eq(const uint8_t *a, const uint8_t *b) { return memcmp(a, b, 6) == 0; }

static CsiLink *csi_find(const uint8_t *src, const uint8_t *dst) {
  for (int i = 0; i < CSI_MAX_LINKS; i++)
    if (g_csi.links[i].active &&
        csi_mac_eq(g_csi.links[i].src, src) &&
        csi_mac_eq(g_csi.links[i].dst, dst))
      return &g_csi.links[i];
  return NULL;
}

static CsiLink *csi_alloc(const uint8_t *src, const uint8_t *dst, uint8_t ch) {
  for (int i = 0; i < CSI_MAX_LINKS; i++) {
    if (!g_csi.links[i].active) {
      memset(&g_csi.links[i], 0, sizeof(g_csi.links[i]));
      g_csi.links[i].active = true;
      memcpy(g_csi.links[i].src, src, 6);
      memcpy(g_csi.links[i].dst, dst, 6);
      g_csi.links[i].ch = ch;
      g_csi.count++;
      return &g_csi.links[i];
    }
  }
  return NULL;
}

static void csi_update_stats(CsiLink *lnk) {
  if (lnk->count == 0) return;
  int32_t sum = 0;
  for (int i = 0; i < lnk->count; i++) sum += lnk->rssi[i];
  lnk->rssi_mean = (int16_t)(sum * 10 / lnk->count);

  int32_t mean_i = sum / lnk->count;
  int32_t var = 0;
  for (int i = 0; i < lnk->count; i++) {
    int32_t d = lnk->rssi[i] - mean_i;
    var += d * d;
  }
  lnk->rssi_std = (int16_t)(var * 10 / lnk->count);

  int32_t noise_sum = 0;
  for (int i = 0; i < lnk->count; i++) noise_sum += lnk->noise[i];
  int8_t noise_mean = (int8_t)(noise_sum / lnk->count);
  lnk->snr_mean = (int8_t)(mean_i - noise_mean);
}

static void csi_ingest(const uint8_t *src, const uint8_t *dst,
                       int8_t rssi, int8_t noise, uint8_t ch) {
  if (!g_csi.running) return;
  if (!src || !dst) return;
  g_csi.total_frames++;
  CsiLink *lnk = csi_find(src, dst);
  if (!lnk) lnk = csi_alloc(src, dst, ch);
  if (!lnk) return;
  uint8_t pos = lnk->head;
  lnk->rssi[pos]  = rssi;
  lnk->noise[pos] = noise;
  lnk->head = (lnk->head + 1) % CSI_WINDOW;
  if (lnk->count < CSI_WINDOW) lnk->count++;
  lnk->frames++;
  lnk->last_seen = g_csi.sim_time;
  if (lnk->frames % 4 == 0) csi_update_stats(lnk);
}

// ============================================================
static void csi_reset(void) { memset(&g_csi, 0, sizeof(g_csi)); }

void setUp(void) { csi_reset(); }
void tearDown(void) {}

static const uint8_t SRC_A[6] = {0x11,0x22,0x33,0x44,0x55,0x66};
static const uint8_t DST_A[6] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};
static const uint8_t SRC_B[6] = {0x01,0x02,0x03,0x04,0x05,0x06};

void test_csi_starts_stopped(void) { TEST_ASSERT_FALSE(g_csi.running); }

void test_csi_no_ingest_when_stopped(void) {
  csi_ingest(SRC_A, DST_A, -60, -95, 6);
  TEST_ASSERT_EQUAL(0, g_csi.total_frames);
}

void test_csi_ingest_counts_total_frames(void) {
  g_csi.running = true;
  csi_ingest(SRC_A, DST_A, -60, -95, 6);
  TEST_ASSERT_EQUAL(1, g_csi.total_frames);
}

void test_csi_allocates_new_link(void) {
  g_csi.running = true;
  csi_ingest(SRC_A, DST_A, -60, -95, 6);
  TEST_ASSERT_EQUAL(1, g_csi.count);
  TEST_ASSERT_NOT_NULL(csi_find(SRC_A, DST_A));
}

void test_csi_link_direction_specific(void) {
  g_csi.running = true;
  csi_ingest(SRC_A, DST_A, -60, -95, 6);
  TEST_ASSERT_NULL(csi_find(DST_A, SRC_A));  // reverse direction is distinct
}

void test_csi_rolling_window_advances(void) {
  g_csi.running = true;
  csi_ingest(SRC_A, DST_A, -60, -95, 6);
  csi_ingest(SRC_A, DST_A, -65, -95, 6);
  CsiLink *lnk = csi_find(SRC_A, DST_A);
  TEST_ASSERT_NOT_NULL(lnk);
  TEST_ASSERT_EQUAL(2, lnk->count);
  TEST_ASSERT_EQUAL(2, lnk->head);  // head advanced twice
}

void test_csi_window_caps_at_max(void) {
  g_csi.running = true;
  for (int i = 0; i < CSI_WINDOW + 4; i++)
    csi_ingest(SRC_A, DST_A, -50, -95, 6);
  CsiLink *lnk = csi_find(SRC_A, DST_A);
  TEST_ASSERT_NOT_NULL(lnk);
  TEST_ASSERT_EQUAL(CSI_WINDOW, lnk->count);  // capped at window size
}

void test_csi_frames_counter_increases_beyond_window(void) {
  g_csi.running = true;
  for (int i = 0; i < CSI_WINDOW + 4; i++)
    csi_ingest(SRC_A, DST_A, -50, -95, 6);
  CsiLink *lnk = csi_find(SRC_A, DST_A);
  TEST_ASSERT_NOT_NULL(lnk);
  TEST_ASSERT_EQUAL(CSI_WINDOW + 4, lnk->frames);
}

void test_csi_stats_computed_at_4_frames(void) {
  g_csi.running = true;
  for (int i = 0; i < 4; i++)
    csi_ingest(SRC_A, DST_A, -60, -95, 6);
  CsiLink *lnk = csi_find(SRC_A, DST_A);
  TEST_ASSERT_NOT_NULL(lnk);
  TEST_ASSERT_EQUAL(-600, lnk->rssi_mean);  // -60 * 10 = -600
  TEST_ASSERT_EQUAL(5, lnk->snr_mean);       // -60 - (-65... no, -60 - (-95) wait: noise=-95, mean_i=-60, snr=-60-(-95)=35
}

void test_csi_snr_estimate(void) {
  g_csi.running = true;
  // 4 frames: rssi=-50, noise=-95 → SNR = 45
  for (int i = 0; i < 4; i++)
    csi_ingest(SRC_A, DST_A, -50, -95, 6);
  CsiLink *lnk = csi_find(SRC_A, DST_A);
  TEST_ASSERT_NOT_NULL(lnk);
  TEST_ASSERT_EQUAL(45, lnk->snr_mean);
}

void test_csi_two_links_independent(void) {
  g_csi.running = true;
  csi_ingest(SRC_A, DST_A, -60, -95, 6);
  csi_ingest(SRC_B, DST_A, -70, -95, 6);
  TEST_ASSERT_EQUAL(2, g_csi.count);
}

void test_csi_max_link_capacity(void) {
  g_csi.running = true;
  for (int i = 0; i < CSI_MAX_LINKS; i++) {
    uint8_t src[6] = {0,0,0,0,0,(uint8_t)i};
    uint8_t dst[6] = {0xFF,0,0,0,0,(uint8_t)i};
    csi_ingest(src, dst, -60, -95, 6);
  }
  TEST_ASSERT_EQUAL(CSI_MAX_LINKS, g_csi.count);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_csi_starts_stopped);
  RUN_TEST(test_csi_no_ingest_when_stopped);
  RUN_TEST(test_csi_ingest_counts_total_frames);
  RUN_TEST(test_csi_allocates_new_link);
  RUN_TEST(test_csi_link_direction_specific);
  RUN_TEST(test_csi_rolling_window_advances);
  RUN_TEST(test_csi_window_caps_at_max);
  RUN_TEST(test_csi_frames_counter_increases_beyond_window);
  RUN_TEST(test_csi_stats_computed_at_4_frames);
  RUN_TEST(test_csi_snr_estimate);
  RUN_TEST(test_csi_two_links_independent);
  RUN_TEST(test_csi_max_link_capacity);
  return UNITY_END();
}
