// test_brownout_guard.cpp — Tests for BrownoutGuard.

#include <stdio.h>

#include "unity.h"
#include "core/BrownoutGuard.h"

void setUp() {}
void tearDown() {}

// ── boot reason ───────────────────────────────────────────────────────────────

static void test_default_boot_reason_normal() {
  BrownoutGuard bg;
  TEST_ASSERT_EQUAL(BootReason::NORMAL, bg.bootReason());
  TEST_ASSERT_FALSE(bg.wasUncleanShutdown());
}

static void test_brownout_is_unclean() {
  BrownoutGuard bg;
  bg.setBootReason(BootReason::BROWNOUT);
  TEST_ASSERT_TRUE(bg.wasUncleanShutdown());
}

static void test_watchdog_is_unclean() {
  BrownoutGuard bg;
  bg.setBootReason(BootReason::WATCHDOG);
  TEST_ASSERT_TRUE(bg.wasUncleanShutdown());
}

static void test_panic_is_unclean() {
  BrownoutGuard bg;
  bg.setBootReason(BootReason::PANIC);
  TEST_ASSERT_TRUE(bg.wasUncleanShutdown());
}

static void test_deep_sleep_is_clean() {
  BrownoutGuard bg;
  bg.setBootReason(BootReason::DEEP_SLEEP);
  TEST_ASSERT_FALSE(bg.wasUncleanShutdown());
}

// ── critical write markers ────────────────────────────────────────────────────

static void test_begin_end_critical_write() {
  BrownoutGuard bg;
  TEST_ASSERT_EQUAL(ConfigState::CLEAN, bg.configState());
  TEST_ASSERT_TRUE(bg.beginCriticalWrite());
  TEST_ASSERT_EQUAL(ConfigState::WRITE_IN_PROGRESS, bg.configState());
  TEST_ASSERT_TRUE(bg.endCriticalWrite());
  TEST_ASSERT_EQUAL(ConfigState::CLEAN, bg.configState());
}

static void test_end_without_begin_no_change() {
  BrownoutGuard bg;
  TEST_ASSERT_TRUE(bg.endCriticalWrite());
  TEST_ASSERT_EQUAL(ConfigState::CLEAN, bg.configState());
}

// ── backup ────────────────────────────────────────────────────────────────────

static void test_backup_single_key() {
  BrownoutGuard bg;
  TEST_ASSERT_TRUE(bg.backup("ssid", "phantom32"));
  TEST_ASSERT_EQUAL(1, (int)bg.backupCount());
}

static void test_backup_null_key_rejected() {
  BrownoutGuard bg;
  TEST_ASSERT_FALSE(bg.backup(nullptr, "v"));
}

static void test_backup_empty_key_rejected() {
  BrownoutGuard bg;
  TEST_ASSERT_FALSE(bg.backup("", "v"));
}

static void test_backup_null_value_rejected() {
  BrownoutGuard bg;
  TEST_ASSERT_FALSE(bg.backup("key", nullptr));
}

static void test_backup_update_existing() {
  BrownoutGuard bg;
  bg.backup("ssid", "old_name");
  bg.backup("ssid", "new_name");
  TEST_ASSERT_EQUAL(1, (int)bg.backupCount());
  const ConfigBackup *b = bg.backupFor("ssid");
  TEST_ASSERT_NOT_NULL(b);
  TEST_ASSERT_EQUAL_STRING("new_name", b->value);
}

static void test_backup_max_keys() {
  BrownoutGuard bg;
  char key[8];
  for (size_t i = 0; i < BG_MAX_KEYS; ++i) {
    snprintf(key, sizeof(key), "k%zu", i);
    TEST_ASSERT_TRUE(bg.backup(key, "v"));
  }
  TEST_ASSERT_FALSE(bg.backup("overflow", "v"));
}

// ── backup queries ────────────────────────────────────────────────────────────

static void test_backup_at_valid() {
  BrownoutGuard bg;
  bg.backup("key1", "val1");
  const ConfigBackup *b = bg.backupAt(0);
  TEST_ASSERT_NOT_NULL(b);
  TEST_ASSERT_EQUAL_STRING("key1", b->key);
  TEST_ASSERT_EQUAL_STRING("val1", b->value);
}

static void test_backup_at_out_of_range() {
  BrownoutGuard bg;
  TEST_ASSERT_NULL(bg.backupAt(0));
}

static void test_backup_for_missing() {
  BrownoutGuard bg;
  TEST_ASSERT_NULL(bg.backupFor("nope"));
}

static void test_backup_for_null() {
  BrownoutGuard bg;
  TEST_ASSERT_NULL(bg.backupFor(nullptr));
}

// ── recovery ──────────────────────────────────────────────────────────────────

static void test_needs_recovery_brownout_during_write() {
  BrownoutGuard bg;
  bg.setBootReason(BootReason::BROWNOUT);
  bg.beginCriticalWrite();
  TEST_ASSERT_TRUE(bg.needsRecovery());
}

static void test_recovery_on_normal_boot_with_marker() {
  BrownoutGuard bg;
  bg.beginCriticalWrite();
  TEST_ASSERT_TRUE(bg.needsRecovery());
}

static void test_no_recovery_clean_state() {
  BrownoutGuard bg;
  bg.setBootReason(BootReason::BROWNOUT);
  TEST_ASSERT_FALSE(bg.needsRecovery());
}

static void test_recover_returns_backup_count() {
  BrownoutGuard bg;
  bg.setBootReason(BootReason::BROWNOUT);
  bg.beginCriticalWrite();
  bg.backup("ssid", "phantom32");
  bg.backup("pass", "secret");
  TEST_ASSERT_EQUAL(2, (int)bg.recover());
  TEST_ASSERT_EQUAL(ConfigState::RECOVERED, bg.configState());
  TEST_ASSERT_EQUAL(1, (int)bg.recoveryCount());
}

static void test_recover_not_needed_returns_zero() {
  BrownoutGuard bg;
  TEST_ASSERT_EQUAL(0, (int)bg.recover());
}

static void test_recover_empty_backups_stays_dirty() {
  BrownoutGuard bg;
  bg.setBootReason(BootReason::BROWNOUT);
  bg.beginCriticalWrite();
  TEST_ASSERT_EQUAL(0, (int)bg.recover());
  TEST_ASSERT_EQUAL(ConfigState::DIRTY, bg.configState());
}

// ── backup size enforcement ───────────────────────────────────────────────────

static void test_backup_value_too_long_rejected() {
  BrownoutGuard bg;
  char long_val[BG_VALUE_SIZE + 1];
  memset(long_val, 'a', BG_VALUE_SIZE);
  long_val[BG_VALUE_SIZE] = '\0';
  TEST_ASSERT_FALSE(bg.backup("key", long_val));
  TEST_ASSERT_EQUAL(0, (int)bg.backupCount());
}

static void test_backup_exactly_max_minus_one_accepted() {
  BrownoutGuard bg;
  char val[BG_VALUE_SIZE];
  memset(val, 'b', BG_VALUE_SIZE - 1);
  val[BG_VALUE_SIZE - 1] = '\0';
  TEST_ASSERT_TRUE(bg.backup("key", val));
  TEST_ASSERT_EQUAL(1, (int)bg.backupCount());
}

static void test_backup_64_char_hash_accepted() {
  BrownoutGuard bg;
  char hash[65];
  memset(hash, 'f', 64);
  hash[64] = '\0';
  TEST_ASSERT_TRUE(bg.backup("pass_hash", hash));
  const ConfigBackup *b = bg.backupFor("pass_hash");
  TEST_ASSERT_NOT_NULL(b);
  TEST_ASSERT_EQUAL(64, (int)strlen(b->value));
}

static void test_recover_normal_boot_with_backups() {
  BrownoutGuard bg;
  bg.beginCriticalWrite();
  bg.backup("ssid", "phantom32");
  TEST_ASSERT_TRUE(bg.needsRecovery());
  TEST_ASSERT_EQUAL(1, (int)bg.recover());
  TEST_ASSERT_EQUAL(ConfigState::RECOVERED, bg.configState());
}

// ── clear backups ─────────────────────────────────────────────────────────────

static void test_clear_backups() {
  BrownoutGuard bg;
  bg.backup("k", "v");
  bg.clearBackups();
  TEST_ASSERT_EQUAL(0, (int)bg.backupCount());
}

// ── brownout counter ──────────────────────────────────────────────────────────

static void test_brownout_counter() {
  BrownoutGuard bg;
  bg.recordBrownout();
  bg.recordBrownout();
  TEST_ASSERT_EQUAL(2, (int)bg.brownoutCount());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_default_boot_reason_normal);
  RUN_TEST(test_brownout_is_unclean);
  RUN_TEST(test_watchdog_is_unclean);
  RUN_TEST(test_panic_is_unclean);
  RUN_TEST(test_deep_sleep_is_clean);
  RUN_TEST(test_begin_end_critical_write);
  RUN_TEST(test_end_without_begin_no_change);
  RUN_TEST(test_backup_single_key);
  RUN_TEST(test_backup_null_key_rejected);
  RUN_TEST(test_backup_empty_key_rejected);
  RUN_TEST(test_backup_null_value_rejected);
  RUN_TEST(test_backup_update_existing);
  RUN_TEST(test_backup_max_keys);
  RUN_TEST(test_backup_at_valid);
  RUN_TEST(test_backup_at_out_of_range);
  RUN_TEST(test_backup_for_missing);
  RUN_TEST(test_backup_for_null);
  RUN_TEST(test_needs_recovery_brownout_during_write);
  RUN_TEST(test_recovery_on_normal_boot_with_marker);
  RUN_TEST(test_no_recovery_clean_state);
  RUN_TEST(test_recover_returns_backup_count);
  RUN_TEST(test_recover_not_needed_returns_zero);
  RUN_TEST(test_recover_empty_backups_stays_dirty);
  RUN_TEST(test_backup_value_too_long_rejected);
  RUN_TEST(test_backup_exactly_max_minus_one_accepted);
  RUN_TEST(test_backup_64_char_hash_accepted);
  RUN_TEST(test_recover_normal_boot_with_backups);
  RUN_TEST(test_clear_backups);
  RUN_TEST(test_brownout_counter);
  return UNITY_END();
}
