// test_diagnostic_report.cpp — Tests for DiagnosticReport.

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/DiagnosticReport.h"

void setUp() {}
void tearDown() {}

// ── sections ──────────────────────────────────────────────────────────────────

static void test_add_section() {
  DiagnosticReport dr;
  TEST_ASSERT_TRUE(dr.addSection("Memory"));
  TEST_ASSERT_EQUAL(1, (int)dr.sectionCount());
}

static void test_add_section_null_rejected() {
  DiagnosticReport dr;
  TEST_ASSERT_FALSE(dr.addSection(nullptr));
}

static void test_add_section_empty_rejected() {
  DiagnosticReport dr;
  TEST_ASSERT_FALSE(dr.addSection(""));
}

static void test_add_section_duplicate_rejected() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  TEST_ASSERT_FALSE(dr.addSection("Memory"));
}

static void test_add_section_max() {
  DiagnosticReport dr;
  char name[8];
  for (size_t i = 0; i < DR_MAX_SECTIONS; ++i) {
    snprintf(name, sizeof(name), "s%zu", i);
    TEST_ASSERT_TRUE(dr.addSection(name));
  }
  TEST_ASSERT_FALSE(dr.addSection("overflow"));
}

// ── entries ───────────────────────────────────────────────────────────────────

static void test_add_entry() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  TEST_ASSERT_TRUE(dr.addEntry("Memory", "Free Heap", "200000", DiagStatus::OK));
}

static void test_add_entry_unknown_section() {
  DiagnosticReport dr;
  TEST_ASSERT_FALSE(dr.addEntry("Nope", "key", "val"));
}

static void test_add_entry_null_key_rejected() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  TEST_ASSERT_FALSE(dr.addEntry("Memory", nullptr, "val"));
}

static void test_add_entry_int() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  TEST_ASSERT_TRUE(dr.addEntryInt("Memory", "Free", 200000));
  const DiagSection *s = dr.sectionFor("Memory");
  TEST_ASSERT_EQUAL_STRING("200000", s->entries[0].value);
}

static void test_add_entry_float() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  TEST_ASSERT_TRUE(dr.addEntryFloat("Memory", "Frag", 45.5f));
  const DiagSection *s = dr.sectionFor("Memory");
  TEST_ASSERT_EQUAL_STRING("45.5", s->entries[0].value);
}

static void test_max_entries_per_section() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  char key[8];
  for (size_t i = 0; i < DR_MAX_ENTRIES; ++i) {
    snprintf(key, sizeof(key), "k%zu", i);
    TEST_ASSERT_TRUE(dr.addEntry("Memory", key, "v"));
  }
  TEST_ASSERT_FALSE(dr.addEntry("Memory", "overflow", "v"));
}

// ── status propagation ────────────────────────────────────────────────────────

static void test_section_status_escalates() {
  DiagnosticReport dr;
  dr.addSection("WiFi");
  dr.addEntry("WiFi", "Signal", "-50", DiagStatus::OK);
  dr.addEntry("WiFi", "Channel", "busy", DiagStatus::WARNING);
  const DiagSection *s = dr.sectionFor("WiFi");
  TEST_ASSERT_EQUAL(DiagStatus::WARNING, s->overallStatus);
}

static void test_overall_status() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  dr.addEntry("Memory", "Free", "200k", DiagStatus::OK);
  dr.addSection("WiFi");
  dr.addEntry("WiFi", "Signal", "none", DiagStatus::ERROR);
  TEST_ASSERT_EQUAL(DiagStatus::ERROR, dr.overallStatus());
}

static void test_overall_ok_when_all_ok() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  dr.addEntry("Memory", "Free", "200k");
  TEST_ASSERT_EQUAL(DiagStatus::OK, dr.overallStatus());
}

// ── counts ────────────────────────────────────────────────────────────────────

static void test_error_count() {
  DiagnosticReport dr;
  dr.addSection("WiFi");
  dr.addEntry("WiFi", "a", "v", DiagStatus::OK);
  dr.addEntry("WiFi", "b", "v", DiagStatus::ERROR);
  dr.addEntry("WiFi", "c", "v", DiagStatus::ERROR);
  TEST_ASSERT_EQUAL(2, (int)dr.errorCount());
}

static void test_warning_count() {
  DiagnosticReport dr;
  dr.addSection("WiFi");
  dr.addEntry("WiFi", "a", "v", DiagStatus::WARNING);
  TEST_ASSERT_EQUAL(1, (int)dr.warningCount());
}

// ── queries ───────────────────────────────────────────────────────────────────

static void test_section_at_valid() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  const DiagSection *s = dr.sectionAt(0);
  TEST_ASSERT_NOT_NULL(s);
  TEST_ASSERT_EQUAL_STRING("Memory", s->name);
}

static void test_section_at_out_of_range() {
  DiagnosticReport dr;
  TEST_ASSERT_NULL(dr.sectionAt(0));
}

static void test_section_for_null() {
  DiagnosticReport dr;
  TEST_ASSERT_NULL(dr.sectionFor(nullptr));
}

// ── JSON export ───────────────────────────────────────────────────────────────

static void test_export_json() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  dr.addEntry("Memory", "Free", "200000");
  char buf[1024];
  size_t len = dr.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"status\":"));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"Memory\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"Free\""));
}

static void test_export_json_null_buffer() {
  DiagnosticReport dr;
  TEST_ASSERT_EQUAL(0, (int)dr.exportJson(nullptr, 100));
}

// ── clear ─────────────────────────────────────────────────────────────────────

static void test_clear() {
  DiagnosticReport dr;
  dr.addSection("Memory");
  dr.addEntry("Memory", "Free", "200k");
  dr.clear();
  TEST_ASSERT_EQUAL(0, (int)dr.sectionCount());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_add_section);
  RUN_TEST(test_add_section_null_rejected);
  RUN_TEST(test_add_section_empty_rejected);
  RUN_TEST(test_add_section_duplicate_rejected);
  RUN_TEST(test_add_section_max);
  RUN_TEST(test_add_entry);
  RUN_TEST(test_add_entry_unknown_section);
  RUN_TEST(test_add_entry_null_key_rejected);
  RUN_TEST(test_add_entry_int);
  RUN_TEST(test_add_entry_float);
  RUN_TEST(test_max_entries_per_section);
  RUN_TEST(test_section_status_escalates);
  RUN_TEST(test_overall_status);
  RUN_TEST(test_overall_ok_when_all_ok);
  RUN_TEST(test_error_count);
  RUN_TEST(test_warning_count);
  RUN_TEST(test_section_at_valid);
  RUN_TEST(test_section_at_out_of_range);
  RUN_TEST(test_section_for_null);
  RUN_TEST(test_export_json);
  RUN_TEST(test_export_json_null_buffer);
  RUN_TEST(test_clear);
  return UNITY_END();
}
