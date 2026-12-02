#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

// --- Standalone stubs for vlan_tracker logic ---

#define VT_MAX_VLANS 32

typedef struct {
  bool active;
  uint16_t vid;    // VLAN ID (12 bits, 1-4094)
  uint8_t  pcp;    // Priority Code Point (3 bits)
  bool     dei;    // Drop Eligible Indicator
  uint32_t frames;
  uint32_t last_seen;
} VlanRecord;

static struct {
  VlanRecord vlans[VT_MAX_VLANS];
  uint8_t count;
  uint32_t total_frames;
  uint32_t tagged_frames;
  uint32_t untagged_frames;
  bool running;
} g_vt = {};

static VlanRecord *vt_find(uint16_t vid) {
  for (int i = 0; i < VT_MAX_VLANS; i++)
    if (g_vt.vlans[i].active && g_vt.vlans[i].vid == vid)
      return &g_vt.vlans[i];
  return NULL;
}

static VlanRecord *vt_alloc(uint16_t vid, uint8_t pcp, bool dei) {
  for (int i = 0; i < VT_MAX_VLANS; i++) {
    if (!g_vt.vlans[i].active) {
      g_vt.vlans[i] = (VlanRecord){};
      g_vt.vlans[i].active = true;
      g_vt.vlans[i].vid = vid;
      g_vt.vlans[i].pcp = pcp;
      g_vt.vlans[i].dei = dei;
      g_vt.count++;
      return &g_vt.vlans[i];
    }
  }
  return NULL;
}

// Simulate ingesting a frame with LLC/SNAP + 802.1q tag
// data_frame: minimal 8-byte LLC/SNAP header
// tci: 802.1q Tag Control Information (PCP[15:13], DEI[12], VID[11:0])
static void vt_ingest(const uint8_t *llc, int len, uint16_t ethertype, uint16_t tci, uint32_t ts) {
  if (!g_vt.running) return;
  if (len < 8) return;
  // Check LLC/SNAP header: AA AA 03
  if (llc[0] != 0xAA || llc[1] != 0xAA || llc[2] != 0x03) return;
  g_vt.total_frames++;

  if (ethertype != 0x8100) {
    g_vt.untagged_frames++;
    return;
  }

  g_vt.tagged_frames++;
  uint16_t vid = tci & 0x0FFF;
  uint8_t  pcp = (tci >> 13) & 0x07;
  bool     dei = (tci >> 12) & 0x01;

  if (vid < 1 || vid > 4094) return;  // reserved

  VlanRecord *r = vt_find(vid);
  if (!r) r = vt_alloc(vid, pcp, dei);
  if (!r) return;
  r->frames++;
  r->last_seen = ts;
}

// ============================================================
static void vt_reset(void) { memset(&g_vt, 0, sizeof(g_vt)); }

void setUp(void) { vt_reset(); }
void tearDown(void) {}

static const uint8_t LLC_HDR[8] = {0xAA, 0xAA, 0x03, 0x00, 0x00, 0x00, 0x08, 0x00};
static const uint8_t BAD_LLC[8] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00};

void test_vt_starts_stopped(void) { TEST_ASSERT_FALSE(g_vt.running); }

void test_vt_no_ingest_when_stopped(void) {
  vt_ingest(LLC_HDR, 8, 0x8100, 0x0064 | (5 << 13), 0);
  TEST_ASSERT_EQUAL(0, g_vt.total_frames);
}

void test_vt_counts_total_frames(void) {
  g_vt.running = true;
  vt_ingest(LLC_HDR, 8, 0x8100, 0x0064 | (5 << 13), 0);
  TEST_ASSERT_EQUAL(1, g_vt.total_frames);
}

void test_vt_bad_llc_header_ignored(void) {
  g_vt.running = true;
  vt_ingest(BAD_LLC, 8, 0x8100, 0x0064, 0);
  TEST_ASSERT_EQUAL(0, g_vt.total_frames);
}

void test_vt_untagged_ethertype_counted(void) {
  g_vt.running = true;
  vt_ingest(LLC_HDR, 8, 0x0800, 0, 0);  // IPv4, not VLAN
  TEST_ASSERT_EQUAL(1, g_vt.untagged_frames);
  TEST_ASSERT_EQUAL(0, g_vt.tagged_frames);
}

void test_vt_tagged_frame_counted(void) {
  g_vt.running = true;
  vt_ingest(LLC_HDR, 8, 0x8100, 100, 0);
  TEST_ASSERT_EQUAL(1, g_vt.tagged_frames);
}

void test_vt_vlan_record_allocated(void) {
  g_vt.running = true;
  vt_ingest(LLC_HDR, 8, 0x8100, 100, 0);  // VID=100, PCP=0, DEI=0
  TEST_ASSERT_EQUAL(1, g_vt.count);
  TEST_ASSERT_NOT_NULL(vt_find(100));
}

void test_vt_vlan_vid_extracted_correctly(void) {
  g_vt.running = true;
  uint16_t tci = (3 << 13) | (1 << 12) | 200;  // PCP=3, DEI=1, VID=200
  vt_ingest(LLC_HDR, 8, 0x8100, tci, 0);
  VlanRecord *r = vt_find(200);
  TEST_ASSERT_NOT_NULL(r);
  TEST_ASSERT_EQUAL(200, r->vid);
  TEST_ASSERT_EQUAL(3, r->pcp);
  TEST_ASSERT_TRUE(r->dei);
}

void test_vt_deduplicates_vid(void) {
  g_vt.running = true;
  vt_ingest(LLC_HDR, 8, 0x8100, 100, 0);
  vt_ingest(LLC_HDR, 8, 0x8100, 100, 1);
  TEST_ASSERT_EQUAL(1, g_vt.count);
  TEST_ASSERT_EQUAL(2, vt_find(100)->frames);
}

void test_vt_multiple_vlans(void) {
  g_vt.running = true;
  for (int i = 1; i <= 5; i++)
    vt_ingest(LLC_HDR, 8, 0x8100, (uint16_t)i, (uint32_t)i);
  TEST_ASSERT_EQUAL(5, g_vt.count);
}

void test_vt_reserved_vid_0_ignored(void) {
  g_vt.running = true;
  vt_ingest(LLC_HDR, 8, 0x8100, 0, 0);  // VID=0
  TEST_ASSERT_EQUAL(0, g_vt.count);
}

void test_vt_max_vlan_capacity(void) {
  g_vt.running = true;
  for (int i = 1; i <= VT_MAX_VLANS; i++)
    vt_ingest(LLC_HDR, 8, 0x8100, (uint16_t)i, 0);
  TEST_ASSERT_EQUAL(VT_MAX_VLANS, g_vt.count);
  // One more should be silently dropped
  vt_ingest(LLC_HDR, 8, 0x8100, VT_MAX_VLANS + 1, 0);
  TEST_ASSERT_EQUAL(VT_MAX_VLANS, g_vt.count);
}

void test_vt_last_seen_updated(void) {
  g_vt.running = true;
  vt_ingest(LLC_HDR, 8, 0x8100, 10, 500);
  VlanRecord *r = vt_find(10);
  TEST_ASSERT_NOT_NULL(r);
  TEST_ASSERT_EQUAL(500, r->last_seen);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_vt_starts_stopped);
  RUN_TEST(test_vt_no_ingest_when_stopped);
  RUN_TEST(test_vt_counts_total_frames);
  RUN_TEST(test_vt_bad_llc_header_ignored);
  RUN_TEST(test_vt_untagged_ethertype_counted);
  RUN_TEST(test_vt_tagged_frame_counted);
  RUN_TEST(test_vt_vlan_record_allocated);
  RUN_TEST(test_vt_vlan_vid_extracted_correctly);
  RUN_TEST(test_vt_deduplicates_vid);
  RUN_TEST(test_vt_multiple_vlans);
  RUN_TEST(test_vt_reserved_vid_0_ignored);
  RUN_TEST(test_vt_max_vlan_capacity);
  RUN_TEST(test_vt_last_seen_updated);
  return UNITY_END();
}
