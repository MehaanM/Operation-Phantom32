#include <unity.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

// --- Standalone implementation of pcap_filter logic ---

#define PF_MAX_RULES 16
#define PF_MAX_SSID  32

typedef enum { PF_FIELD_ANY=0, PF_FIELD_TYPE, PF_FIELD_SUBTYPE,
               PF_FIELD_SRC_MAC, PF_FIELD_DST_MAC, PF_FIELD_BSSID,
               PF_FIELD_SSID, PF_FIELD_CHANNEL,
               PF_FIELD_RSSI_MIN, PF_FIELD_RSSI_MAX } PfField;

typedef enum { PF_OP_EQ=0, PF_OP_NEQ, PF_OP_GTE, PF_OP_LTE, PF_OP_CONTAINS } PfOp;

typedef struct {
  bool active;
  bool negate;
  PfField field;
  PfOp op;
  int32_t int_val;
  uint8_t mac_val[6];
  uint8_t mac_mask[6];
  char str_val[PF_MAX_SSID + 1];
} PfRule;

typedef struct {
  PfRule rules[PF_MAX_RULES];
  uint8_t count;
  uint32_t frames_in;
  uint32_t frames_pass;
  uint32_t frames_drop;
  bool default_accept;
} PfState;

static PfState g_pf;

static void pf_reset(void) {
  memset(&g_pf, 0, sizeof(g_pf));
  g_pf.default_accept = true;
}

static bool pf_mac_match(const uint8_t *a, const uint8_t *rule, const uint8_t *mask) {
  for (int i = 0; i < 6; i++)
    if ((a[i] & mask[i]) != (rule[i] & mask[i])) return false;
  return true;
}

static bool pf_rule_match(const PfRule *rule, const uint8_t *frame, int len, int8_t rssi, uint8_t ch) {
  if (!rule->active || len < 4) return false;
  uint8_t type    = (frame[0] >> 2) & 0x03;
  uint8_t subtype = (frame[0] >> 4) & 0x0f;
  switch (rule->field) {
    case PF_FIELD_ANY:     return true;
    case PF_FIELD_TYPE:    return rule->op == PF_OP_EQ ? (int32_t)type == rule->int_val :
                                  rule->op == PF_OP_NEQ ? (int32_t)type != rule->int_val : false;
    case PF_FIELD_SUBTYPE: return rule->op == PF_OP_EQ ? (int32_t)subtype == rule->int_val :
                                  rule->op == PF_OP_NEQ ? (int32_t)subtype != rule->int_val : false;
    case PF_FIELD_DST_MAC: return len >= 10 && pf_mac_match(frame + 4, rule->mac_val, rule->mac_mask);
    case PF_FIELD_CHANNEL: return rule->op == PF_OP_EQ  ? (int32_t)ch == rule->int_val :
                                  rule->op == PF_OP_GTE ? (int32_t)ch >= rule->int_val :
                                  rule->op == PF_OP_LTE ? (int32_t)ch <= rule->int_val : false;
    case PF_FIELD_RSSI_MIN: return (int32_t)rssi >= rule->int_val;
    case PF_FIELD_RSSI_MAX: return (int32_t)rssi <= rule->int_val;
    case PF_FIELD_SSID: {
      if (type != 0 || len < 24) return false;
      int offset = 24;
      while (offset + 2 <= len) {
        uint8_t eid = frame[offset], elen = frame[offset + 1];
        if (offset + 2 + elen > len) break;
        if (eid == 0 && elen <= PF_MAX_SSID) {
          char ssid[PF_MAX_SSID + 1];
          memcpy(ssid, frame + offset + 2, elen); ssid[elen] = 0;
          if (rule->op == PF_OP_EQ)       return strcmp(ssid, rule->str_val) == 0;
          if (rule->op == PF_OP_NEQ)      return strcmp(ssid, rule->str_val) != 0;
          if (rule->op == PF_OP_CONTAINS) return strstr(ssid, rule->str_val) != NULL;
          return false;
        }
        offset += 2 + elen;
      }
      return false;
    }
    default: return false;
  }
}

static bool pf_evaluate(const uint8_t *frame, int len, int8_t rssi, uint8_t ch) {
  g_pf.frames_in++;
  if (g_pf.count == 0) {
    if (g_pf.default_accept) { g_pf.frames_pass++; return true; }
    g_pf.frames_drop++; return false;
  }
  for (int i = 0; i < PF_MAX_RULES; i++) {
    if (!g_pf.rules[i].active) continue;
    bool matched = pf_rule_match(&g_pf.rules[i], frame, len, rssi, ch);
    if (matched) {
      if (g_pf.rules[i].negate) { g_pf.frames_drop++; return false; }
      g_pf.frames_pass++; return true;
    }
  }
  if (g_pf.default_accept) { g_pf.frames_pass++; return true; }
  g_pf.frames_drop++; return false;
}

static bool pf_add_type_rule(uint8_t type, bool negate) {
  for (int i = 0; i < PF_MAX_RULES; i++) {
    if (g_pf.rules[i].active) continue;
    g_pf.rules[i] = (PfRule){};
    g_pf.rules[i].active = true;
    g_pf.rules[i].field = PF_FIELD_TYPE;
    g_pf.rules[i].op = PF_OP_EQ;
    g_pf.rules[i].int_val = type;
    g_pf.rules[i].negate = negate;
    g_pf.count++;
    return true;
  }
  return false;
}

static bool pf_add_rssi_rule(int8_t min_rssi) {
  for (int i = 0; i < PF_MAX_RULES; i++) {
    if (g_pf.rules[i].active) continue;
    g_pf.rules[i] = (PfRule){};
    g_pf.rules[i].active = true;
    g_pf.rules[i].field = PF_FIELD_RSSI_MIN;
    g_pf.rules[i].op = PF_OP_GTE;
    g_pf.rules[i].int_val = min_rssi;
    g_pf.count++;
    return true;
  }
  return false;
}

// ============================================================
void setUp(void) { pf_reset(); }
void tearDown(void) {}

// Management frame stub: type=00, subtype=0 (assoc req)
static uint8_t MGMT_FRAME[26] = {
  0x00, 0x00,  // frame control: type=00 (mgmt), subtype=0000
  0x3a, 0x01,  // duration
  0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,  // RA
  0x11,0x22,0x33,0x44,0x55,0x66,  // TA
  0x11,0x22,0x33,0x44,0x55,0x66,  // BSSID
  0x00, 0x00,  // seq ctrl
  0x00, 0x00   // cap info (fixed)
};

// Data frame stub: type=10, subtype=0
static uint8_t DATA_FRAME[26] = {
  0x08, 0x00,  // frame control: type=10 (data), subtype=0000
  0x3a, 0x01,
  0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,
  0x11,0x22,0x33,0x44,0x55,0x66,
  0x11,0x22,0x33,0x44,0x55,0x66,
  0x00, 0x00,
  0x00, 0x00
};

void test_pf_default_accept_all(void) {
  TEST_ASSERT_TRUE(pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -50, 6));
  TEST_ASSERT_EQUAL(1, g_pf.frames_in);
  TEST_ASSERT_EQUAL(1, g_pf.frames_pass);
}

void test_pf_default_reject_all(void) {
  g_pf.default_accept = false;
  TEST_ASSERT_FALSE(pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -50, 6));
  TEST_ASSERT_EQUAL(1, g_pf.frames_drop);
}

void test_pf_type_rule_accepts_mgmt(void) {
  g_pf.default_accept = false;
  pf_add_type_rule(0, false);  // accept type=0 (mgmt)
  TEST_ASSERT_TRUE(pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -50, 6));
}

void test_pf_type_rule_rejects_data(void) {
  g_pf.default_accept = false;
  pf_add_type_rule(0, false);  // only accept mgmt
  TEST_ASSERT_FALSE(pf_evaluate(DATA_FRAME, sizeof(DATA_FRAME), -50, 6));
}

void test_pf_negate_type_rule(void) {
  pf_add_type_rule(0, true);  // reject mgmt frames
  TEST_ASSERT_FALSE(pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -50, 6));
}

void test_pf_rssi_rule_passes_strong_signal(void) {
  g_pf.default_accept = false;
  pf_add_rssi_rule(-70);
  TEST_ASSERT_TRUE(pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -50, 6));  // -50 >= -70
}

void test_pf_rssi_rule_drops_weak_signal(void) {
  g_pf.default_accept = false;
  pf_add_rssi_rule(-70);
  TEST_ASSERT_FALSE(pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -80, 6));  // -80 < -70
}

void test_pf_channel_rule_eq(void) {
  g_pf.default_accept = false;
  PfRule *r = &g_pf.rules[0];
  r->active = true; r->field = PF_FIELD_CHANNEL;
  r->op = PF_OP_EQ; r->int_val = 6;
  g_pf.count = 1;
  TEST_ASSERT_TRUE(pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -50, 6));
  TEST_ASSERT_FALSE(pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -50, 11));
}

void test_pf_frames_in_counts_all(void) {
  pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -50, 6);
  pf_evaluate(DATA_FRAME,  sizeof(DATA_FRAME),  -60, 11);
  TEST_ASSERT_EQUAL(2, g_pf.frames_in);
}

void test_pf_add_rule_increments_count(void) {
  pf_add_type_rule(0, false);
  TEST_ASSERT_EQUAL(1, g_pf.count);
  pf_add_rssi_rule(-70);
  TEST_ASSERT_EQUAL(2, g_pf.count);
}

void test_pf_max_rules_capacity(void) {
  for (int i = 0; i < PF_MAX_RULES; i++)
    TEST_ASSERT_TRUE(pf_add_rssi_rule(-90 + i));
  TEST_ASSERT_FALSE(pf_add_rssi_rule(-40));  // table full
}

void test_pf_drop_counts_correctly(void) {
  g_pf.default_accept = false;
  pf_add_type_rule(0, false);
  pf_evaluate(DATA_FRAME, sizeof(DATA_FRAME), -50, 6);  // data, no match → drop
  TEST_ASSERT_EQUAL(1, g_pf.frames_drop);
}

void test_pf_pass_counts_correctly(void) {
  pf_add_type_rule(0, false);
  pf_evaluate(MGMT_FRAME, sizeof(MGMT_FRAME), -50, 6);
  TEST_ASSERT_EQUAL(1, g_pf.frames_pass);
}

void test_pf_short_frame_rejected_by_rule(void) {
  g_pf.default_accept = false;
  PfRule *r = &g_pf.rules[0];
  r->active = true; r->field = PF_FIELD_DST_MAC; r->op = PF_OP_EQ;
  memset(r->mac_val, 0xAA, 6); memset(r->mac_mask, 0xff, 6);
  g_pf.count = 1;
  uint8_t short_frame[3] = {0x00, 0x00, 0x00};
  // Short frame can't match any MAC rule → drop (no match + default reject)
  TEST_ASSERT_FALSE(pf_evaluate(short_frame, 3, -50, 6));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_pf_default_accept_all);
  RUN_TEST(test_pf_default_reject_all);
  RUN_TEST(test_pf_type_rule_accepts_mgmt);
  RUN_TEST(test_pf_type_rule_rejects_data);
  RUN_TEST(test_pf_negate_type_rule);
  RUN_TEST(test_pf_rssi_rule_passes_strong_signal);
  RUN_TEST(test_pf_rssi_rule_drops_weak_signal);
  RUN_TEST(test_pf_channel_rule_eq);
  RUN_TEST(test_pf_frames_in_counts_all);
  RUN_TEST(test_pf_add_rule_increments_count);
  RUN_TEST(test_pf_max_rules_capacity);
  RUN_TEST(test_pf_drop_counts_correctly);
  RUN_TEST(test_pf_pass_counts_correctly);
  RUN_TEST(test_pf_short_frame_rejected_by_rule);
  return UNITY_END();
}
