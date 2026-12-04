// test_resource_budget.cpp — Tests for ResourceBudget.

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/ResourceBudget.h"

void setUp() {}
void tearDown() {}

// ── registration ─────────────────────────────────────────────────────────────

static void test_register_module() {
  ResourceBudget<4> rb;
  TEST_ASSERT_TRUE(rb.registerModule("wifi", {.heapLimit = 8192, .stackLimit = 4096}));
  TEST_ASSERT_EQUAL(1, (int)rb.count());
}

static void test_register_null_name() {
  ResourceBudget<4> rb;
  TEST_ASSERT_FALSE(rb.registerModule(nullptr, {}));
}

static void test_register_empty_name() {
  ResourceBudget<4> rb;
  TEST_ASSERT_FALSE(rb.registerModule("", {}));
}

static void test_register_duplicate() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {});
  TEST_ASSERT_FALSE(rb.registerModule("wifi", {}));
}

static void test_register_overflow() {
  ResourceBudget<2> rb;
  rb.registerModule("a", {});
  rb.registerModule("b", {});
  TEST_ASSERT_FALSE(rb.registerModule("c", {}));
}

// ── usage tracking ───────────────────────────────────────────────────────────

static void test_record_usage() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 8192});
  TEST_ASSERT_TRUE(rb.recordUsage("wifi", {.heapUsed = 4000}));
  const ResourceUsage *u = rb.currentUsage("wifi");
  TEST_ASSERT_NOT_NULL(u);
  TEST_ASSERT_EQUAL(4000, (int)u->heapUsed);
}

static void test_record_unknown_module() {
  ResourceBudget<4> rb;
  TEST_ASSERT_FALSE(rb.recordUsage("nope", {}));
}

static void test_peak_tracking() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 8192});
  rb.recordUsage("wifi", {.heapUsed = 4000});
  rb.recordUsage("wifi", {.heapUsed = 6000});
  rb.recordUsage("wifi", {.heapUsed = 3000});
  const ResourceUsage *p = rb.peakUsage("wifi");
  TEST_ASSERT_NOT_NULL(p);
  TEST_ASSERT_EQUAL(6000, (int)p->heapUsed);
}

// ── budget status ────────────────────────────────────────────────────────────

static void test_within_budget() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 8192});
  rb.recordUsage("wifi", {.heapUsed = 4000});
  TEST_ASSERT_EQUAL(BudgetStatus::OK, rb.status("wifi"));
  TEST_ASSERT_FALSE(rb.isOverBudget("wifi"));
  TEST_ASSERT_FALSE(rb.isNearBudget("wifi"));
}

static void test_soft_limit() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 10000, .softLimitRatio = 0.8f});
  rb.recordUsage("wifi", {.heapUsed = 8500});
  TEST_ASSERT_EQUAL(BudgetStatus::SOFT_LIMIT, rb.status("wifi"));
  TEST_ASSERT_TRUE(rb.isNearBudget("wifi"));
  TEST_ASSERT_FALSE(rb.isOverBudget("wifi"));
}

static void test_hard_limit() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 8192});
  rb.recordUsage("wifi", {.heapUsed = 9000});
  TEST_ASSERT_EQUAL(BudgetStatus::HARD_LIMIT, rb.status("wifi"));
  TEST_ASSERT_TRUE(rb.isOverBudget("wifi"));
}

static void test_stack_violation() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.stackLimit = 4096});
  rb.recordUsage("wifi", {.stackUsed = 5000});
  TEST_ASSERT_TRUE(rb.isOverBudget("wifi"));
}

static void test_zero_limit_means_unlimited() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 0});
  rb.recordUsage("wifi", {.heapUsed = 999999});
  TEST_ASSERT_EQUAL(BudgetStatus::OK, rb.status("wifi"));
}

static void test_violation_count() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 8192});
  rb.recordUsage("wifi", {.heapUsed = 9000});
  rb.recordUsage("wifi", {.heapUsed = 10000});
  rb.recordUsage("wifi", {.heapUsed = 4000});
  TEST_ASSERT_EQUAL(2, (int)rb.violationCount("wifi"));
}

// ── summary ──────────────────────────────────────────────────────────────────

static void test_summary() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 8192, .softLimitRatio = 0.8f});
  rb.registerModule("ble", {.heapLimit = 4096, .softLimitRatio = 0.8f});
  rb.registerModule("ntp", {.heapLimit = 2048, .softLimitRatio = 0.8f});
  rb.recordUsage("wifi", {.heapUsed = 4000});
  rb.recordUsage("ble", {.heapUsed = 2000});
  rb.recordUsage("ntp", {.heapUsed = 1800});
  BudgetSummary s = rb.summary();
  TEST_ASSERT_EQUAL(3, (int)s.totalModules);
  TEST_ASSERT_EQUAL(2, (int)s.withinBudget);
  TEST_ASSERT_EQUAL(0, (int)s.hardViolations);
  TEST_ASSERT_EQUAL(1, (int)s.softViolations);
}

// ── find over budget ─────────────────────────────────────────────────────────

static void test_find_over_budget() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 8192});
  rb.registerModule("ble", {.heapLimit = 4096});
  rb.recordUsage("wifi", {.heapUsed = 9000});
  rb.recordUsage("ble", {.heapUsed = 2000});
  const char *over[4];
  size_t n = rb.findOverBudget(over, 4);
  TEST_ASSERT_EQUAL(1, (int)n);
  TEST_ASSERT_EQUAL_STRING("wifi", over[0]);
}

// ── JSON export ──────────────────────────────────────────────────────────────

static void test_export_json() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.heapLimit = 8192, .stackLimit = 4096});
  rb.recordUsage("wifi", {.heapUsed = 4000, .stackUsed = 2048});
  char buf[512];
  size_t len = rb.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"wifi\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"modules\":["));
}

static void test_export_json_null() {
  ResourceBudget<4> rb;
  TEST_ASSERT_EQUAL(0, (int)rb.exportJson(nullptr, 100));
}

// ── CPU time limit ───────────────────────────────────────────────────────────

static void test_cpu_time_violation() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.cpuTimeLimitMs = 100});
  rb.recordUsage("wifi", {.cpuTimeMs = 150});
  TEST_ASSERT_TRUE(rb.isOverBudget("wifi"));
}

// ── NVS limit ────────────────────────────────────────────────────────────────

static void test_nvs_violation() {
  ResourceBudget<4> rb;
  rb.registerModule("wifi", {.nvsLimit = 1024});
  rb.recordUsage("wifi", {.nvsUsed = 2048});
  TEST_ASSERT_TRUE(rb.isOverBudget("wifi"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_register_module);
  RUN_TEST(test_register_null_name);
  RUN_TEST(test_register_empty_name);
  RUN_TEST(test_register_duplicate);
  RUN_TEST(test_register_overflow);
  RUN_TEST(test_record_usage);
  RUN_TEST(test_record_unknown_module);
  RUN_TEST(test_peak_tracking);
  RUN_TEST(test_within_budget);
  RUN_TEST(test_soft_limit);
  RUN_TEST(test_hard_limit);
  RUN_TEST(test_stack_violation);
  RUN_TEST(test_zero_limit_means_unlimited);
  RUN_TEST(test_violation_count);
  RUN_TEST(test_summary);
  RUN_TEST(test_find_over_budget);
  RUN_TEST(test_export_json);
  RUN_TEST(test_export_json_null);
  RUN_TEST(test_cpu_time_violation);
  RUN_TEST(test_nvs_violation);
  return UNITY_END();
}
