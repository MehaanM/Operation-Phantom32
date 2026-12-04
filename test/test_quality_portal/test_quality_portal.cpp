// test_quality_portal.cpp — Tests for QualityPortal.

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/QualityPortal.h"

void setUp() {}
void tearDown() {}

static void test_add_metric() {
  QualityPortal qp;
  TEST_ASSERT_TRUE(
      qp.addMetric("test_count", "Total tests", MetricCategory::TESTING, 1973, 2000, 1.0f));
  TEST_ASSERT_EQUAL(1, (int)qp.metricCount());
}

static void test_add_metric_null_name() {
  QualityPortal qp;
  TEST_ASSERT_FALSE(qp.addMetric(nullptr, "desc", MetricCategory::TESTING, 0, 100, 1.0f));
}

static void test_add_metric_overflow() {
  QualityPortal qp;
  char name[16];
  for (size_t i = 0; i < QP_MAX_METRICS; ++i) {
    snprintf(name, sizeof(name), "m%zu", i);
    qp.addMetric(name, "desc", MetricCategory::TESTING, 50, 100, 1.0f);
  }
  TEST_ASSERT_FALSE(qp.addMetric("extra", "desc", MetricCategory::TESTING, 0, 100, 1.0f));
}

static void test_update_metric() {
  QualityPortal qp;
  qp.addMetric("tests", "Total tests", MetricCategory::TESTING, 100, 200, 1.0f);
  TEST_ASSERT_TRUE(qp.updateMetric("tests", 150));
  const QualityMetric *m = qp.metricAt(0);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 150.0f, m->value);
}

static void test_update_metric_unknown() {
  QualityPortal qp;
  TEST_ASSERT_FALSE(qp.updateMetric("nope", 100));
}

static void test_add_badge() {
  QualityPortal qp;
  TEST_ASSERT_TRUE(qp.addBadge("100% tests", "All tests pass", BadgeLevel::GOLD));
  TEST_ASSERT_EQUAL(1, (int)qp.badgeCount());
}

static void test_award_badge() {
  QualityPortal qp;
  qp.addBadge("100% tests", "All pass", BadgeLevel::GOLD);
  TEST_ASSERT_TRUE(qp.awardBadge("100% tests"));
  QualityScore s = qp.computeScore();
  TEST_ASSERT_EQUAL(1, (int)s.badgesEarned);
}

static void test_award_unknown_badge() {
  QualityPortal qp;
  TEST_ASSERT_FALSE(qp.awardBadge("nope"));
}

static void test_compute_score_single_metric() {
  QualityPortal qp;
  qp.addMetric("tests", "Tests", MetricCategory::TESTING, 80, 100, 1.0f);
  QualityScore s = qp.computeScore();
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 80.0f, s.testing);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 80.0f, s.overall);
}

static void test_compute_score_multi_category() {
  QualityPortal qp;
  qp.addMetric("tests", "Tests", MetricCategory::TESTING, 90, 100, 1.0f);
  qp.addMetric("audit", "Audit", MetricCategory::SECURITY, 80, 100, 1.0f);
  qp.addMetric("uptime", "Uptime", MetricCategory::RELIABILITY, 95, 100, 1.0f);
  QualityScore s = qp.computeScore();
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 90.0f, s.testing);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 80.0f, s.security);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 95.0f, s.reliability);
}

static void test_compute_score_exceeds_target_capped() {
  QualityPortal qp;
  qp.addMetric("tests", "Tests", MetricCategory::TESTING, 150, 100, 1.0f);
  QualityScore s = qp.computeScore();
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 100.0f, s.testing);
}

static void test_compute_score_weighted() {
  QualityPortal qp;
  qp.addMetric("unit", "Unit tests", MetricCategory::TESTING, 100, 100, 2.0f);
  qp.addMetric("integ", "Integration", MetricCategory::TESTING, 50, 100, 1.0f);
  QualityScore s = qp.computeScore();
  float expected = ((1.0f * 2.0f) + (0.5f * 1.0f)) / 3.0f * 100;
  TEST_ASSERT_FLOAT_WITHIN(1.0f, expected, s.testing);
}

static void test_compute_score_zero_target() {
  QualityPortal qp;
  qp.addMetric("misc", "Misc", MetricCategory::DOCUMENTATION, 100, 0, 1.0f);
  QualityScore s = qp.computeScore();
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, s.documentation);
}

static void test_metric_at_valid() {
  QualityPortal qp;
  qp.addMetric("tests", "Tests", MetricCategory::TESTING, 100, 200, 1.0f);
  const QualityMetric *m = qp.metricAt(0);
  TEST_ASSERT_NOT_NULL(m);
  TEST_ASSERT_EQUAL_STRING("tests", m->name);
}

static void test_metric_at_out_of_range() {
  QualityPortal qp;
  TEST_ASSERT_NULL(qp.metricAt(0));
}

static void test_export_json() {
  QualityPortal qp;
  qp.addMetric("tests", "Tests", MetricCategory::TESTING, 100, 100, 1.0f);
  qp.addBadge("pass", "All pass", BadgeLevel::GOLD);
  qp.awardBadge("pass");
  char buf[512];
  size_t len = qp.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"overall\":"));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"badges\":1"));
}

static void test_export_json_null() {
  QualityPortal qp;
  TEST_ASSERT_EQUAL(0, (int)qp.exportJson(nullptr, 100));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_add_metric);
  RUN_TEST(test_add_metric_null_name);
  RUN_TEST(test_add_metric_overflow);
  RUN_TEST(test_update_metric);
  RUN_TEST(test_update_metric_unknown);
  RUN_TEST(test_add_badge);
  RUN_TEST(test_award_badge);
  RUN_TEST(test_award_unknown_badge);
  RUN_TEST(test_compute_score_single_metric);
  RUN_TEST(test_compute_score_multi_category);
  RUN_TEST(test_compute_score_exceeds_target_capped);
  RUN_TEST(test_compute_score_weighted);
  RUN_TEST(test_compute_score_zero_target);
  RUN_TEST(test_metric_at_valid);
  RUN_TEST(test_metric_at_out_of_range);
  RUN_TEST(test_export_json);
  RUN_TEST(test_export_json_null);
  return UNITY_END();
}
