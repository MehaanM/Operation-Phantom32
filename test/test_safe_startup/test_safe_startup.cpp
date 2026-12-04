// test_safe_startup.cpp — Tests for SafeStartup.

#include <stdio.h>

#include "unity.h"
#include "core/SafeStartup.h"

void setUp() {}
void tearDown() {}

// ── registration ──────────────────────────────────────────────────────────────

static void test_register_subsystem() {
  SafeStartup ss;
  TEST_ASSERT_TRUE(ss.registerSubsystem("auth", true));
  TEST_ASSERT_EQUAL(1, (int)ss.totalCount());
}

static void test_register_null_rejected() {
  SafeStartup ss;
  TEST_ASSERT_FALSE(ss.registerSubsystem(nullptr));
}

static void test_register_empty_rejected() {
  SafeStartup ss;
  TEST_ASSERT_FALSE(ss.registerSubsystem(""));
}

static void test_register_duplicate_idempotent() {
  SafeStartup ss;
  ss.registerSubsystem("auth");
  ss.registerSubsystem("auth");
  TEST_ASSERT_EQUAL(1, (int)ss.totalCount());
}

static void test_register_max_subsystems() {
  SafeStartup ss;
  char name[8];
  for (size_t i = 0; i < SS_MAX_SUBSYSTEMS; ++i) {
    snprintf(name, sizeof(name), "s%zu", i);
    TEST_ASSERT_TRUE(ss.registerSubsystem(name));
  }
  TEST_ASSERT_FALSE(ss.registerSubsystem("overflow"));
}

// ── mark ready ────────────────────────────────────────────────────────────────

static void test_mark_ready() {
  SafeStartup ss;
  ss.registerSubsystem("auth");
  TEST_ASSERT_TRUE(ss.markReady("auth", 1000));
  TEST_ASSERT_TRUE(ss.isSubsystemReady("auth"));
}

static void test_mark_ready_unknown() {
  SafeStartup ss;
  TEST_ASSERT_FALSE(ss.markReady("nope", 1000));
}

static void test_mark_ready_records_time() {
  SafeStartup ss;
  ss.registerSubsystem("nvs");
  ss.markReady("nvs", 500);
  const StartupEntry *e = ss.entryFor("nvs");
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL(500, (int)e->readyAtMs);
}

// ── system ready ──────────────────────────────────────────────────────────────

static void test_not_ready_until_all_required() {
  SafeStartup ss;
  ss.registerSubsystem("auth", true);
  ss.registerSubsystem("nvs", true);
  ss.markReady("auth", 100);
  TEST_ASSERT_FALSE(ss.isSystemReady());
}

static void test_ready_when_all_required_done() {
  SafeStartup ss;
  ss.registerSubsystem("auth", true);
  ss.registerSubsystem("nvs", true);
  ss.markReady("auth", 100);
  ss.markReady("nvs", 200);
  TEST_ASSERT_TRUE(ss.isSystemReady());
  TEST_ASSERT_EQUAL(StartupPhase::READY, ss.phase());
}

static void test_optional_not_blocking() {
  SafeStartup ss;
  ss.registerSubsystem("auth", true);
  ss.registerSubsystem("display", false);
  ss.markReady("auth", 100);
  TEST_ASSERT_TRUE(ss.isSystemReady());
}

// ── mark failed ───────────────────────────────────────────────────────────────

static void test_mark_failed_required() {
  SafeStartup ss;
  ss.registerSubsystem("auth", true);
  TEST_ASSERT_TRUE(ss.markFailed("auth"));
  TEST_ASSERT_EQUAL(StartupPhase::FAILED, ss.phase());
  TEST_ASSERT_FALSE(ss.isSystemReady());
}

static void test_mark_failed_optional() {
  SafeStartup ss;
  ss.registerSubsystem("display", false);
  ss.markFailed("display");
  TEST_ASSERT_NOT_EQUAL(StartupPhase::FAILED, ss.phase());
}

static void test_mark_failed_unknown() {
  SafeStartup ss;
  TEST_ASSERT_FALSE(ss.markFailed("nope"));
}

// ── phase management ──────────────────────────────────────────────────────────

static void test_initial_phase() {
  SafeStartup ss;
  TEST_ASSERT_EQUAL(StartupPhase::PRE_INIT, ss.phase());
}

static void test_set_phase() {
  SafeStartup ss;
  ss.setPhase(StartupPhase::NVS_INIT);
  TEST_ASSERT_EQUAL(StartupPhase::NVS_INIT, ss.phase());
}

// ── counts ────────────────────────────────────────────────────────────────────

static void test_ready_and_pending_counts() {
  SafeStartup ss;
  ss.registerSubsystem("a", true);
  ss.registerSubsystem("b", true);
  ss.registerSubsystem("c", false);
  ss.markReady("a", 100);
  TEST_ASSERT_EQUAL(1, (int)ss.readyCount());
  TEST_ASSERT_EQUAL(2, (int)ss.pendingCount());
}

// ── startup duration ──────────────────────────────────────────────────────────

static void test_startup_duration() {
  SafeStartup ss;
  ss.registerSubsystem("auth", true);
  ss.registerSubsystem("nvs", true);
  ss.markReady("auth", 100);
  ss.markReady("nvs", 350);
  TEST_ASSERT_EQUAL(350, (int)ss.startupDurationMs());
}

// ── entry queries ─────────────────────────────────────────────────────────────

static void test_entry_at_valid() {
  SafeStartup ss;
  ss.registerSubsystem("auth");
  const StartupEntry *e = ss.entryAt(0);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL_STRING("auth", e->name);
}

static void test_entry_at_out_of_range() {
  SafeStartup ss;
  TEST_ASSERT_NULL(ss.entryAt(0));
}

static void test_subsystem_not_ready_initially() {
  SafeStartup ss;
  ss.registerSubsystem("auth");
  TEST_ASSERT_FALSE(ss.isSubsystemReady("auth"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_register_subsystem);
  RUN_TEST(test_register_null_rejected);
  RUN_TEST(test_register_empty_rejected);
  RUN_TEST(test_register_duplicate_idempotent);
  RUN_TEST(test_register_max_subsystems);
  RUN_TEST(test_mark_ready);
  RUN_TEST(test_mark_ready_unknown);
  RUN_TEST(test_mark_ready_records_time);
  RUN_TEST(test_not_ready_until_all_required);
  RUN_TEST(test_ready_when_all_required_done);
  RUN_TEST(test_optional_not_blocking);
  RUN_TEST(test_mark_failed_required);
  RUN_TEST(test_mark_failed_optional);
  RUN_TEST(test_mark_failed_unknown);
  RUN_TEST(test_initial_phase);
  RUN_TEST(test_set_phase);
  RUN_TEST(test_ready_and_pending_counts);
  RUN_TEST(test_startup_duration);
  RUN_TEST(test_entry_at_valid);
  RUN_TEST(test_entry_at_out_of_range);
  RUN_TEST(test_subsystem_not_ready_initially);
  return UNITY_END();
}
