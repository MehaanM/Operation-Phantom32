// test_watchdog_manager.cpp — Tests for WatchdogManager.

#include <stdio.h>

#include "unity.h"
#include "core/WatchdogManager.h"

void setUp() {}
void tearDown() {}

// ── registration ──────────────────────────────────────────────────────────────

static void test_register_subsystem() {
  WatchdogManager wdm;
  TEST_ASSERT_TRUE(wdm.registerSubsystem("wifi", 5000));
  TEST_ASSERT_EQUAL(1, (int)wdm.subsystemCount());
}

static void test_register_null_name_rejected() {
  WatchdogManager wdm;
  TEST_ASSERT_FALSE(wdm.registerSubsystem(nullptr, 5000));
}

static void test_register_empty_name_rejected() {
  WatchdogManager wdm;
  TEST_ASSERT_FALSE(wdm.registerSubsystem("", 5000));
}

static void test_register_zero_timeout_rejected() {
  WatchdogManager wdm;
  TEST_ASSERT_FALSE(wdm.registerSubsystem("wifi", 0));
}

static void test_register_duplicate_updates_timeout() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 5000);
  wdm.registerSubsystem("wifi", 10000);
  TEST_ASSERT_EQUAL(1, (int)wdm.subsystemCount());
  const WatchdogEntry *e = wdm.entryFor("wifi");
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL(10000, (int)e->timeoutMs);
}

static void test_register_max_subsystems() {
  WatchdogManager wdm;
  char name[8];
  for (size_t i = 0; i < WDM_MAX_SUBSYSTEMS; ++i) {
    snprintf(name, sizeof(name), "s%zu", i);
    TEST_ASSERT_TRUE(wdm.registerSubsystem(name, 5000));
  }
  TEST_ASSERT_FALSE(wdm.registerSubsystem("overflow", 5000));
}

// ── feed ──────────────────────────────────────────────────────────────────────

static void test_feed_success() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 5000);
  TEST_ASSERT_TRUE(wdm.feed("wifi", 1000));
}

static void test_feed_unknown_subsystem() {
  WatchdogManager wdm;
  TEST_ASSERT_FALSE(wdm.feed("unknown", 1000));
}

// ── stall detection ───────────────────────────────────────────────────────────

static void test_no_stall_within_timeout() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 5000);
  wdm.feed("wifi", 1000);
  wdm.check(4000);
  TEST_ASSERT_TRUE(wdm.isHealthy());
  TEST_ASSERT_EQUAL(0, (int)wdm.stalledCount());
}

static void test_warning_at_half_timeout() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 10000);
  wdm.feed("wifi", 1000);
  wdm.check(7000);
  const WatchdogEntry *e = wdm.entryFor("wifi");
  TEST_ASSERT_EQUAL(WatchdogState::WARNING, e->state);
  TEST_ASSERT_TRUE(wdm.isHealthy());
}

static void test_stall_after_timeout() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 5000);
  wdm.feed("wifi", 1000);
  wdm.check(7000);
  TEST_ASSERT_FALSE(wdm.isHealthy());
  TEST_ASSERT_EQUAL(1, (int)wdm.stalledCount());
  TEST_ASSERT_EQUAL(1, (int)wdm.totalStalls());
}

static void test_stall_count_increments() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 5000);
  wdm.feed("wifi", 1000);
  wdm.check(7000);
  const WatchdogEntry *e = wdm.entryFor("wifi");
  TEST_ASSERT_EQUAL(1, (int)e->stallCount);
}

static void test_stall_does_not_re_trigger() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 5000);
  wdm.feed("wifi", 1000);
  wdm.check(7000);
  wdm.check(8000);
  TEST_ASSERT_EQUAL(1, (int)wdm.totalStalls());
}

// ── recovery ──────────────────────────────────────────────────────────────────

static void test_feed_after_stall_recovers() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 5000);
  wdm.feed("wifi", 1000);
  wdm.check(7000);
  TEST_ASSERT_FALSE(wdm.isHealthy());

  wdm.feed("wifi", 8000);
  TEST_ASSERT_TRUE(wdm.isHealthy());
  const WatchdogEntry *e = wdm.entryFor("wifi");
  TEST_ASSERT_EQUAL(WatchdogState::RECOVERED, e->state);
  TEST_ASSERT_EQUAL(1, (int)wdm.totalRecoveries());
}

// ── recovery callback ─────────────────────────────────────────────────────────

static int g_recovery_count;
static char g_recovery_name[32];

static void recoveryCb(const char *name, void *ctx) {
  strncpy(g_recovery_name, name, 31);
  ++g_recovery_count;
  (void)ctx;
}

static void test_recovery_callback_invoked() {
  g_recovery_count = 0;
  g_recovery_name[0] = '\0';
  WatchdogManager wdm;
  wdm.registerSubsystem("ble", 3000);
  wdm.setRecoveryCallback("ble", recoveryCb);
  wdm.feed("ble", 1000);
  wdm.check(5000);
  TEST_ASSERT_EQUAL(1, g_recovery_count);
  TEST_ASSERT_EQUAL_STRING("ble", g_recovery_name);
}

static void test_no_callback_without_registration() {
  g_recovery_count = 0;
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 3000);
  wdm.feed("wifi", 1000);
  wdm.check(5000);
  TEST_ASSERT_EQUAL(0, g_recovery_count);
}

// ── multiple subsystems ───────────────────────────────────────────────────────

static void test_mixed_subsystem_states() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 5000);
  wdm.registerSubsystem("ble", 3000);
  wdm.registerSubsystem("web", 10000);
  wdm.feed("wifi", 1000);
  wdm.feed("ble", 1000);
  wdm.feed("web", 1000);

  wdm.check(5000);
  TEST_ASSERT_EQUAL(1, (int)wdm.stalledCount());  // ble stalled
  TEST_ASSERT_FALSE(wdm.isHealthy());
}

// ── entry queries ─────────────────────────────────────────────────────────────

static void test_entry_for_null() {
  WatchdogManager wdm;
  TEST_ASSERT_NULL(wdm.entryFor(nullptr));
}

static void test_entry_at_valid() {
  WatchdogManager wdm;
  wdm.registerSubsystem("wifi", 5000);
  const WatchdogEntry *e = wdm.entryAt(0);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL_STRING("wifi", e->name);
}

static void test_entry_at_out_of_range() {
  WatchdogManager wdm;
  TEST_ASSERT_NULL(wdm.entryAt(0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_register_subsystem);
  RUN_TEST(test_register_null_name_rejected);
  RUN_TEST(test_register_empty_name_rejected);
  RUN_TEST(test_register_zero_timeout_rejected);
  RUN_TEST(test_register_duplicate_updates_timeout);
  RUN_TEST(test_register_max_subsystems);
  RUN_TEST(test_feed_success);
  RUN_TEST(test_feed_unknown_subsystem);
  RUN_TEST(test_no_stall_within_timeout);
  RUN_TEST(test_warning_at_half_timeout);
  RUN_TEST(test_stall_after_timeout);
  RUN_TEST(test_stall_count_increments);
  RUN_TEST(test_stall_does_not_re_trigger);
  RUN_TEST(test_feed_after_stall_recovers);
  RUN_TEST(test_recovery_callback_invoked);
  RUN_TEST(test_no_callback_without_registration);
  RUN_TEST(test_mixed_subsystem_states);
  RUN_TEST(test_entry_for_null);
  RUN_TEST(test_entry_at_valid);
  RUN_TEST(test_entry_at_out_of_range);
  return UNITY_END();
}
