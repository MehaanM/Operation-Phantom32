// test_dashboard_engine.cpp — Tests for DashboardEngine.

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/DashboardEngine.h"

void setUp() {}
void tearDown() {}

static void test_register_card() {
  DashboardEngine de;
  TEST_ASSERT_TRUE(de.registerCard("wifi", "WiFi Scanner", "📡", "network"));
  TEST_ASSERT_EQUAL(1, (int)de.count());
}

static void test_register_null_id() {
  DashboardEngine de;
  TEST_ASSERT_FALSE(de.registerCard(nullptr, "Title", "X", "cat"));
}

static void test_register_empty_id() {
  DashboardEngine de;
  TEST_ASSERT_FALSE(de.registerCard("", "Title", "X", "cat"));
}

static void test_register_duplicate() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi Scanner", "📡", "network");
  TEST_ASSERT_FALSE(de.registerCard("wifi", "Another", "X", "cat"));
}

static void test_set_status() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi Scanner", "📡", "network");
  TEST_ASSERT_TRUE(de.setStatus("wifi", CardStatus::ACTIVE));
  const DashboardCard *c = de.card("wifi");
  TEST_ASSERT_NOT_NULL(c);
  TEST_ASSERT_EQUAL(CardStatus::ACTIVE, c->status);
}

static void test_set_status_unknown() {
  DashboardEngine de;
  TEST_ASSERT_FALSE(de.setStatus("nope", CardStatus::ACTIVE));
}

static void test_add_metric() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi", "📡", "net");
  TEST_ASSERT_TRUE(de.addMetric("wifi", "RSSI", "-42", "dBm"));
  const DashboardCard *c = de.card("wifi");
  TEST_ASSERT_EQUAL(1, (int)c->metricCount);
  TEST_ASSERT_EQUAL_STRING("RSSI", c->metrics[0].label);
}

static void test_add_metric_overflow() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi", "📡", "net");
  for (size_t i = 0; i < DE_MAX_METRICS; ++i) {
    char label[16];
    snprintf(label, sizeof(label), "m%zu", i);
    de.addMetric("wifi", label, "0", "");
  }
  TEST_ASSERT_FALSE(de.addMetric("wifi", "extra", "0", ""));
}

static void test_add_action() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi", "📡", "net");
  TEST_ASSERT_TRUE(de.addAction("wifi", "Start Scan", "/api/scan", true, false, false));
  const DashboardCard *c = de.card("wifi");
  TEST_ASSERT_EQUAL(1, (int)c->actionCount);
  TEST_ASSERT_EQUAL_STRING("Start Scan", c->actions[0].label);
  TEST_ASSERT_TRUE(c->actions[0].requiresAuth);
}

static void test_add_action_overflow() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi", "📡", "net");
  for (size_t i = 0; i < DE_MAX_ACTIONS; ++i)
    de.addAction("wifi", "Act", "/api/x", false, false, false);
  TEST_ASSERT_FALSE(de.addAction("wifi", "Extra", "/api/y", false, false, false));
}

static void test_set_visible() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi", "📡", "net");
  TEST_ASSERT_TRUE(de.setVisible("wifi", false));
  const DashboardCard *c = de.card("wifi");
  TEST_ASSERT_FALSE(c->visible);
}

static void test_summary() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi", "📡", "net");
  de.registerCard("ble", "BLE", "📱", "net");
  de.registerCard("diag", "Diag", "🔧", "sys");
  de.setStatus("wifi", CardStatus::ACTIVE);
  de.setStatus("ble", CardStatus::WARNING);
  de.setStatus("diag", CardStatus::ERROR);
  DashboardSummary s = de.summary();
  TEST_ASSERT_EQUAL(3, (int)s.totalCards);
  TEST_ASSERT_EQUAL(1, (int)s.activeCards);
  TEST_ASSERT_EQUAL(1, (int)s.warningCards);
  TEST_ASSERT_EQUAL(1, (int)s.errorCards);
}

static void test_summary_hidden_excluded() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi", "📡", "net");
  de.setStatus("wifi", CardStatus::ACTIVE);
  de.setVisible("wifi", false);
  DashboardSummary s = de.summary();
  TEST_ASSERT_EQUAL(0, (int)s.totalCards);
}

static void test_export_json() {
  DashboardEngine de;
  de.registerCard("wifi", "WiFi", "📡", "net");
  de.setStatus("wifi", CardStatus::ACTIVE);
  char buf[512];
  size_t len = de.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"wifi\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"cards\":["));
}

static void test_export_json_null() {
  DashboardEngine de;
  TEST_ASSERT_EQUAL(0, (int)de.exportJson(nullptr, 100));
}

static void test_card_lookup_null() {
  DashboardEngine de;
  TEST_ASSERT_NULL(de.card(nullptr));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_register_card);
  RUN_TEST(test_register_null_id);
  RUN_TEST(test_register_empty_id);
  RUN_TEST(test_register_duplicate);
  RUN_TEST(test_set_status);
  RUN_TEST(test_set_status_unknown);
  RUN_TEST(test_add_metric);
  RUN_TEST(test_add_metric_overflow);
  RUN_TEST(test_add_action);
  RUN_TEST(test_add_action_overflow);
  RUN_TEST(test_set_visible);
  RUN_TEST(test_summary);
  RUN_TEST(test_summary_hidden_excluded);
  RUN_TEST(test_export_json);
  RUN_TEST(test_export_json_null);
  RUN_TEST(test_card_lookup_null);
  return UNITY_END();
}
