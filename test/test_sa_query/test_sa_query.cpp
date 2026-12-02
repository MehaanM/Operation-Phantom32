#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

// --- Standalone stubs for sa_query_tester logic ---

#define SAQ_MAX_RECORDS 16

typedef struct {
  bool in_use;
  uint8_t bssid[6];
  uint16_t transaction_id;
  uint32_t sent_at;   // simulated ms timestamp
  uint32_t rtt_ms;
  bool responded;
} SaqRecord;

static struct {
  SaqRecord records[SAQ_MAX_RECORDS];
  uint8_t count;
  uint32_t sent;
  uint32_t responses;
  uint32_t timeouts;
  bool running;
  uint8_t bssid[6];
  uint16_t next_tid;
  uint32_t sim_time_ms;
} g_saq = {};

static bool saq_mac_parse(const char *s, uint8_t *out) {
  if (!s || strlen(s) != 17) return false;
  unsigned b[6] = {0};
  if (sscanf(s, "%x:%x:%x:%x:%x:%x", &b[0],&b[1],&b[2],&b[3],&b[4],&b[5]) != 6) return false;
  for (int i = 0; i < 6; i++) out[i] = (uint8_t)b[i];
  return true;
}

static bool saq_start(const char *bssid_str) {
  if (!saq_mac_parse(bssid_str, g_saq.bssid)) return false;
  g_saq.sent = 0;
  g_saq.responses = 0;
  g_saq.timeouts = 0;
  g_saq.next_tid = 1;
  memset(g_saq.records, 0, sizeof(g_saq.records));
  g_saq.count = 0;
  g_saq.running = true;
  return true;
}

static void saq_stop(void) { g_saq.running = false; }

static int saq_alloc_slot(void) {
  for (int i = 0; i < SAQ_MAX_RECORDS; i++)
    if (!g_saq.records[i].in_use) return i;
  return -1;
}

// Simulate sending a SA Query request
static bool saq_send_request(void) {
  if (!g_saq.running) return false;
  int slot = saq_alloc_slot();
  if (slot < 0) return false;
  SaqRecord *r = &g_saq.records[slot];
  r->in_use = true;
  memcpy(r->bssid, g_saq.bssid, 6);
  r->transaction_id = g_saq.next_tid++;
  r->sent_at = g_saq.sim_time_ms;
  r->responded = false;
  r->rtt_ms = 0;
  g_saq.sent++;
  g_saq.count++;
  return true;
}

// Simulate receiving a SA Query response
static bool saq_recv_response(uint16_t tid, uint32_t recv_at_ms) {
  for (int i = 0; i < SAQ_MAX_RECORDS; i++) {
    SaqRecord *r = &g_saq.records[i];
    if (r->in_use && r->transaction_id == tid && !r->responded) {
      r->responded = true;
      r->rtt_ms = recv_at_ms - r->sent_at;
      g_saq.responses++;
      return true;
    }
  }
  return false;  // no matching outstanding request
}

// ============================================================
static void saq_reset(void) { memset(&g_saq, 0, sizeof(g_saq)); g_saq.next_tid = 1; }

void setUp(void) { saq_reset(); }
void tearDown(void) {}

void test_saq_requires_bssid(void) {
  TEST_ASSERT_FALSE(saq_start(NULL));
  TEST_ASSERT_FALSE(saq_start(""));
  TEST_ASSERT_FALSE(saq_start("11:22:33"));
}

void test_saq_valid_start(void) {
  TEST_ASSERT_TRUE(saq_start("11:22:33:44:55:66"));
  TEST_ASSERT_TRUE(g_saq.running);
}

void test_saq_bssid_stored(void) {
  saq_start("DE:AD:BE:EF:00:11");
  TEST_ASSERT_EQUAL(0xDE, g_saq.bssid[0]);
  TEST_ASSERT_EQUAL(0x11, g_saq.bssid[5]);
}

void test_saq_tid_starts_at_1(void) {
  saq_start("11:22:33:44:55:66");
  TEST_ASSERT_EQUAL(1, g_saq.next_tid);
}

void test_saq_send_increments_sent(void) {
  saq_start("11:22:33:44:55:66");
  saq_send_request();
  TEST_ASSERT_EQUAL(1, g_saq.sent);
}

void test_saq_send_allocates_slot(void) {
  saq_start("11:22:33:44:55:66");
  saq_send_request();
  TEST_ASSERT_EQUAL(1, g_saq.count);
  TEST_ASSERT_TRUE(g_saq.records[0].in_use);
}

void test_saq_tid_increments_per_send(void) {
  saq_start("11:22:33:44:55:66");
  saq_send_request();
  saq_send_request();
  TEST_ASSERT_EQUAL(1, g_saq.records[0].transaction_id);
  TEST_ASSERT_EQUAL(2, g_saq.records[1].transaction_id);
}

void test_saq_send_no_effect_when_stopped(void) {
  g_saq.running = false;
  TEST_ASSERT_FALSE(saq_send_request());
  TEST_ASSERT_EQUAL(0, g_saq.sent);
}

void test_saq_response_matched_by_tid(void) {
  saq_start("11:22:33:44:55:66");
  g_saq.sim_time_ms = 1000;
  saq_send_request();
  TEST_ASSERT_TRUE(saq_recv_response(1, 1050));
  TEST_ASSERT_TRUE(g_saq.records[0].responded);
  TEST_ASSERT_EQUAL(50, g_saq.records[0].rtt_ms);
  TEST_ASSERT_EQUAL(1, g_saq.responses);
}

void test_saq_unmatched_response_ignored(void) {
  saq_start("11:22:33:44:55:66");
  g_saq.sim_time_ms = 1000;
  saq_send_request();
  TEST_ASSERT_FALSE(saq_recv_response(99, 1050));  // wrong TID
  TEST_ASSERT_EQUAL(0, g_saq.responses);
}

void test_saq_max_records_capacity(void) {
  saq_start("11:22:33:44:55:66");
  for (int i = 0; i < SAQ_MAX_RECORDS; i++)
    TEST_ASSERT_TRUE(saq_send_request());
  TEST_ASSERT_FALSE(saq_send_request());  // table full
}

void test_saq_stop_clears_running(void) {
  saq_start("11:22:33:44:55:66");
  saq_stop();
  TEST_ASSERT_FALSE(g_saq.running);
}

void test_saq_responses_zero_initially(void) {
  saq_start("11:22:33:44:55:66");
  TEST_ASSERT_EQUAL(0, g_saq.responses);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_saq_requires_bssid);
  RUN_TEST(test_saq_valid_start);
  RUN_TEST(test_saq_bssid_stored);
  RUN_TEST(test_saq_tid_starts_at_1);
  RUN_TEST(test_saq_send_increments_sent);
  RUN_TEST(test_saq_send_allocates_slot);
  RUN_TEST(test_saq_tid_increments_per_send);
  RUN_TEST(test_saq_send_no_effect_when_stopped);
  RUN_TEST(test_saq_response_matched_by_tid);
  RUN_TEST(test_saq_unmatched_response_ignored);
  RUN_TEST(test_saq_max_records_capacity);
  RUN_TEST(test_saq_stop_clears_running);
  RUN_TEST(test_saq_responses_zero_initially);
  return UNITY_END();
}
