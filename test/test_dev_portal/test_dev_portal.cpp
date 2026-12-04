// test_dev_portal.cpp — Tests for DevPortal.

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/DevPortal.h"

void setUp() {}
void tearDown() {}

static void test_publish_module() {
  DevPortal dp;
  TEST_ASSERT_TRUE(dp.publishModule("wifi_scan", "phantom32", "WiFi scanner module", "network"));
  TEST_ASSERT_EQUAL(1, (int)dp.count());
}

static void test_publish_null_name() {
  DevPortal dp;
  TEST_ASSERT_FALSE(dp.publishModule(nullptr, "author", "desc", "cat"));
}

static void test_publish_null_author() {
  DevPortal dp;
  TEST_ASSERT_FALSE(dp.publishModule("wifi", nullptr, "desc", "cat"));
}

static void test_publish_duplicate() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "cat");
  TEST_ASSERT_FALSE(dp.publishModule("wifi", "auth2", "desc2", "cat2"));
}

static void test_add_version() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "net");
  TEST_ASSERT_TRUE(dp.addVersion("wifi", "1.0.0", true, 1000));
  TEST_ASSERT_TRUE(dp.addVersion("wifi", "1.1.0", false, 2000));
  const PortalModule *m = dp.lookup("wifi");
  TEST_ASSERT_EQUAL(2, (int)m->versionCount);
}

static void test_add_version_unknown_module() {
  DevPortal dp;
  TEST_ASSERT_FALSE(dp.addVersion("nope", "1.0", true, 0));
}

static void test_add_tag() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "net");
  TEST_ASSERT_TRUE(dp.addTag("wifi", "scanner"));
  TEST_ASSERT_TRUE(dp.addTag("wifi", "deauth"));
  const PortalModule *m = dp.lookup("wifi");
  TEST_ASSERT_EQUAL(2, (int)m->tagCount);
}

static void test_add_tag_overflow() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "net");
  for (size_t i = 0; i < DP_MAX_TAGS; ++i) {
    char t[8];
    snprintf(t, sizeof(t), "t%zu", i);
    dp.addTag("wifi", t);
  }
  TEST_ASSERT_FALSE(dp.addTag("wifi", "extra"));
}

static void test_set_quality_score() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "net");
  TEST_ASSERT_TRUE(dp.setQualityScore("wifi", 95.5f));
  const PortalModule *m = dp.lookup("wifi");
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 95.5f, m->qualityScore);
}

static void test_set_quality_score_out_of_range() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "net");
  TEST_ASSERT_FALSE(dp.setQualityScore("wifi", -1.0f));
  TEST_ASSERT_FALSE(dp.setQualityScore("wifi", 101.0f));
}

static void test_set_verified() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "net");
  TEST_ASSERT_TRUE(dp.setVerified("wifi", true));
  TEST_ASSERT_EQUAL(1, (int)dp.verifiedCount());
}

static void test_record_download() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "net");
  dp.addVersion("wifi", "1.0.0", true, 0);
  TEST_ASSERT_TRUE(dp.recordDownload("wifi"));
  TEST_ASSERT_TRUE(dp.recordDownload("wifi"));
  const PortalModule *m = dp.lookup("wifi");
  TEST_ASSERT_EQUAL(2, (int)m->totalDownloads);
}

static void test_search_by_name() {
  DevPortal dp;
  dp.publishModule("wifi_scan", "auth", "WiFi scanning", "net");
  dp.publishModule("ble_enum", "auth", "BLE enumeration", "ble");
  SearchResult results[4];
  size_t n = dp.search("wifi", results, 4);
  TEST_ASSERT_EQUAL(1, (int)n);
  TEST_ASSERT_EQUAL_STRING("wifi_scan", results[0].module->name);
}

static void test_search_by_description() {
  DevPortal dp;
  dp.publishModule("tool1", "auth", "Advanced WiFi scanner", "net");
  SearchResult results[4];
  size_t n = dp.search("WiFi", results, 4);
  TEST_ASSERT_EQUAL(1, (int)n);
}

static void test_search_by_tag() {
  DevPortal dp;
  dp.publishModule("tool1", "auth", "desc", "net");
  dp.addTag("tool1", "deauth");
  SearchResult results[4];
  size_t n = dp.search("deauth", results, 4);
  TEST_ASSERT_EQUAL(1, (int)n);
}

static void test_search_case_insensitive() {
  DevPortal dp;
  dp.publishModule("WiFi_Scan", "auth", "desc", "net");
  SearchResult results[4];
  size_t n = dp.search("wifi_scan", results, 4);
  TEST_ASSERT_EQUAL(1, (int)n);
}

static void test_search_no_results() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "net");
  SearchResult results[4];
  size_t n = dp.search("bluetooth", results, 4);
  TEST_ASSERT_EQUAL(0, (int)n);
}

static void test_list_by_category() {
  DevPortal dp;
  dp.publishModule("wifi1", "auth", "desc", "network");
  dp.publishModule("wifi2", "auth", "desc", "network");
  dp.publishModule("ble1", "auth", "desc", "bluetooth");
  const PortalModule *out[4];
  size_t n = dp.listByCategory("network", out, 4);
  TEST_ASSERT_EQUAL(2, (int)n);
}

static void test_lookup_missing() {
  DevPortal dp;
  TEST_ASSERT_NULL(dp.lookup("nope"));
}

static void test_export_json() {
  DevPortal dp;
  dp.publishModule("wifi", "auth", "desc", "net");
  dp.addVersion("wifi", "1.0.0", true, 0);
  char buf[512];
  size_t len = dp.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"wifi\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"modules\":["));
}

static void test_export_json_null() {
  DevPortal dp;
  TEST_ASSERT_EQUAL(0, (int)dp.exportJson(nullptr, 100));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_publish_module);
  RUN_TEST(test_publish_null_name);
  RUN_TEST(test_publish_null_author);
  RUN_TEST(test_publish_duplicate);
  RUN_TEST(test_add_version);
  RUN_TEST(test_add_version_unknown_module);
  RUN_TEST(test_add_tag);
  RUN_TEST(test_add_tag_overflow);
  RUN_TEST(test_set_quality_score);
  RUN_TEST(test_set_quality_score_out_of_range);
  RUN_TEST(test_set_verified);
  RUN_TEST(test_record_download);
  RUN_TEST(test_search_by_name);
  RUN_TEST(test_search_by_description);
  RUN_TEST(test_search_by_tag);
  RUN_TEST(test_search_case_insensitive);
  RUN_TEST(test_search_no_results);
  RUN_TEST(test_list_by_category);
  RUN_TEST(test_lookup_missing);
  RUN_TEST(test_export_json);
  RUN_TEST(test_export_json_null);
  return UNITY_END();
}
