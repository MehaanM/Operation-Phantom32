#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

// --- Standalone stubs for qos_profiler logic ---

#define QP_MAX_APS  24
#define QP_AC_COUNT  4   // BE, BK, VI, VO

typedef struct {
  uint8_t aifsn;
  uint8_t ecw_min;
  uint8_t ecw_max;
  uint16_t txop;
  bool acm;
} AcEntry;

typedef struct {
  bool active;
  uint8_t bssid[6];
  char ssid[33];
  AcEntry acs[QP_AC_COUNT];
  bool edca_valid;
  bool wmm_valid;
  uint32_t frames;
} QosApRecord;

static struct {
  QosApRecord aps[QP_MAX_APS];
  uint8_t count;
  uint32_t total_frames;
  bool running;
} g_qp = {};

static bool qp_mac_eq(const uint8_t *a, const uint8_t *b) { return memcmp(a, b, 6) == 0; }

static QosApRecord *qp_find(const uint8_t *bssid) {
  for (int i = 0; i < QP_MAX_APS; i++)
    if (g_qp.aps[i].active && qp_mac_eq(g_qp.aps[i].bssid, bssid))
      return &g_qp.aps[i];
  return NULL;
}

static QosApRecord *qp_alloc(const uint8_t *bssid) {
  for (int i = 0; i < QP_MAX_APS; i++) {
    if (!g_qp.aps[i].active) {
      memset(&g_qp.aps[i], 0, sizeof(g_qp.aps[i]));
      g_qp.aps[i].active = true;
      memcpy(g_qp.aps[i].bssid, bssid, 6);
      g_qp.count++;
      return &g_qp.aps[i];
    }
  }
  return NULL;
}

// Parse EDCA Parameter Set (EID=12)
// Format: QoS Info(1) + Reserved(1) + 4 × AC_BE_ACI_AIFSN(1) + ECW(1) + TXOP(2)
static void qp_parse_edca(QosApRecord *r, const uint8_t *data, uint8_t len) {
  if (len < 18) return;
  int pos = 2;  // skip QoS Info + Reserved
  for (int ac = 0; ac < QP_AC_COUNT && pos + 4 <= len; ac++) {
    uint8_t aci_aifsn = data[pos];
    uint8_t ecw       = data[pos + 1];
    uint16_t txop     = (uint16_t)(data[pos + 2] | ((uint16_t)data[pos + 3] << 8));
    r->acs[ac].aifsn   = aci_aifsn & 0x0F;
    r->acs[ac].acm     = (aci_aifsn >> 4) & 1;
    r->acs[ac].ecw_min = ecw & 0x0F;
    r->acs[ac].ecw_max = (ecw >> 4) & 0x0F;
    r->acs[ac].txop    = txop;
    pos += 4;
  }
  r->edca_valid = true;
}

static void qp_ingest_beacon(const uint8_t *payload, int len, const uint8_t *bssid) {
  if (!g_qp.running || len < 12) return;
  g_qp.total_frames++;
  QosApRecord *r = qp_find(bssid);
  if (!r) r = qp_alloc(bssid);
  if (!r) return;
  r->frames++;
  int offset = 12;
  while (offset + 2 <= len) {
    uint8_t eid  = payload[offset];
    uint8_t elen = payload[offset + 1];
    if (offset + 2 + elen > len) break;
    const uint8_t *ed = payload + offset + 2;
    if (eid == 0 && elen <= 32) { memcpy(r->ssid, ed, elen); r->ssid[elen] = 0; }
    else if (eid == 12) qp_parse_edca(r, ed, elen);
    offset += 2 + elen;
  }
}

// ============================================================
static void qp_reset(void) { memset(&g_qp, 0, sizeof(g_qp)); }

void setUp(void) { qp_reset(); }
void tearDown(void) {}

void test_qp_starts_stopped(void) { TEST_ASSERT_FALSE(g_qp.running); }

void test_qp_no_ingest_when_stopped(void) {
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  uint8_t frame[14] = {0};
  qp_ingest_beacon(frame, 14, bssid);
  TEST_ASSERT_EQUAL(0, g_qp.total_frames);
}

void test_qp_allocates_new_ap(void) {
  g_qp.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  uint8_t frame[14] = {0};
  qp_ingest_beacon(frame, 14, bssid);
  TEST_ASSERT_EQUAL(1, g_qp.count);
  TEST_ASSERT_NOT_NULL(qp_find(bssid));
}

void test_qp_deduplicates(void) {
  g_qp.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  uint8_t frame[14] = {0};
  qp_ingest_beacon(frame, 14, bssid);
  qp_ingest_beacon(frame, 14, bssid);
  TEST_ASSERT_EQUAL(1, g_qp.count);
}

void test_qp_no_edca_when_element_absent(void) {
  g_qp.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};
  uint8_t frame[14] = {0};
  qp_ingest_beacon(frame, 14, bssid);
  QosApRecord *r = qp_find(bssid);
  TEST_ASSERT_NOT_NULL(r);
  TEST_ASSERT_FALSE(r->edca_valid);
}

void test_qp_parses_edca_element(void) {
  g_qp.running = true;
  uint8_t bssid[6] = {0x01,0x02,0x03,0x04,0x05,0x06};

  // Build beacon with EDCA Parameter Set (EID=12)
  // 2 bytes overhead + 4 ACs × 4 bytes = 18 bytes total
  uint8_t edca[18] = {
    0x01, 0x00,          // QoS Info, Reserved
    // AC_BE: AIFSN=3, ACM=0, ECW_min=4, ECW_max=10, TXOP=0
    0x03, 0x4A, 0x00, 0x00,
    // AC_BK: AIFSN=7, ACM=0, ECW_min=4, ECW_max=10, TXOP=0
    0x07, 0x4A, 0x00, 0x00,
    // AC_VI: AIFSN=2, ACM=0, ECW_min=3, ECW_max=4, TXOP=0x5E
    0x02, 0x43, 0x5E, 0x00,
    // AC_VO: AIFSN=2, ACM=0, ECW_min=2, ECW_max=3, TXOP=0x2F
    0x02, 0x32, 0x2F, 0x00,
  };

  uint8_t frame[12 + 2 + sizeof(edca)];
  memset(frame, 0, sizeof(frame));
  frame[12] = 12;             // EID = EDCA
  frame[13] = sizeof(edca);
  memcpy(frame + 14, edca, sizeof(edca));

  qp_ingest_beacon(frame, (int)sizeof(frame), bssid);
  QosApRecord *r = qp_find(bssid);
  TEST_ASSERT_NOT_NULL(r);
  TEST_ASSERT_TRUE(r->edca_valid);
  TEST_ASSERT_EQUAL(3, r->acs[0].aifsn);    // BE
  TEST_ASSERT_EQUAL(10, r->acs[0].ecw_min); // lower nibble of 0x4A
  TEST_ASSERT_EQUAL(4, r->acs[0].ecw_max);  // upper nibble of 0x4A
  TEST_ASSERT_EQUAL(7, r->acs[1].aifsn);   // BK
  TEST_ASSERT_EQUAL(2, r->acs[2].aifsn);   // VI
  TEST_ASSERT_EQUAL(0x5E, r->acs[2].txop);
  TEST_ASSERT_EQUAL(2, r->acs[3].aifsn);   // VO
  TEST_ASSERT_EQUAL(0x2F, r->acs[3].txop);
}

void test_qp_multiple_aps(void) {
  g_qp.running = true;
  uint8_t frame[14] = {0};
  for (int i = 0; i < 5; i++) {
    uint8_t bssid[6] = {0,0,0,0,0,(uint8_t)i};
    qp_ingest_beacon(frame, 14, bssid);
  }
  TEST_ASSERT_EQUAL(5, g_qp.count);
}

void test_qp_max_ap_capacity(void) {
  g_qp.running = true;
  uint8_t frame[14] = {0};
  for (int i = 0; i < QP_MAX_APS; i++) {
    uint8_t bssid[6] = {0,0,0,0,0,(uint8_t)i};
    qp_ingest_beacon(frame, 14, bssid);
  }
  TEST_ASSERT_EQUAL(QP_MAX_APS, g_qp.count);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_qp_starts_stopped);
  RUN_TEST(test_qp_no_ingest_when_stopped);
  RUN_TEST(test_qp_allocates_new_ap);
  RUN_TEST(test_qp_deduplicates);
  RUN_TEST(test_qp_no_edca_when_element_absent);
  RUN_TEST(test_qp_parses_edca_element);
  RUN_TEST(test_qp_multiple_aps);
  RUN_TEST(test_qp_max_ap_capacity);
  return UNITY_END();
}
