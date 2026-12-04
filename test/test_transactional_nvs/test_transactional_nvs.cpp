// test_transactional_nvs.cpp — Tests for TransactionalNvs.

#include <stdio.h>

#include "unity.h"
#include "core/TransactionalNvs.h"

void setUp() {}
void tearDown() {}

// ── begin ──────────────────────────────────────────────────────────────────────

static void test_begin_sets_staging() {
  TransactionalNvs txn;
  TEST_ASSERT_TRUE(txn.begin("auth"));
  TEST_ASSERT_EQUAL(TxnState::STAGING, txn.state());
  TEST_ASSERT_EQUAL_STRING("auth", txn.nameSpace());
}

static void test_begin_null_ns_rejected() {
  TransactionalNvs txn;
  TEST_ASSERT_FALSE(txn.begin(nullptr));
  TEST_ASSERT_EQUAL(TxnState::IDLE, txn.state());
}

static void test_begin_empty_ns_rejected() {
  TransactionalNvs txn;
  TEST_ASSERT_FALSE(txn.begin(""));
  TEST_ASSERT_EQUAL(TxnState::IDLE, txn.state());
}

static void test_begin_twice_rejected() {
  TransactionalNvs txn;
  TEST_ASSERT_TRUE(txn.begin("auth"));
  TEST_ASSERT_FALSE(txn.begin("wifi"));
}

// ── stage ──────────────────────────────────────────────────────────────────────

static void test_stage_single_key() {
  TransactionalNvs txn;
  txn.begin("auth");
  TEST_ASSERT_TRUE(txn.stage("hash", "abc123"));
  TEST_ASSERT_EQUAL(1, (int)txn.stagedCount());
}

static void test_stage_multiple_keys() {
  TransactionalNvs txn;
  txn.begin("auth");
  TEST_ASSERT_TRUE(txn.stage("hash", "abc"));
  TEST_ASSERT_TRUE(txn.stage("salt", "xyz"));
  TEST_ASSERT_EQUAL(2, (int)txn.stagedCount());
}

static void test_stage_with_old_value() {
  TransactionalNvs txn;
  txn.begin("auth");
  TEST_ASSERT_TRUE(txn.stage("hash", "new", "old"));
  const TxnEntry *e = txn.entryAt(0);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_TRUE(e->hasOldValue);
  TEST_ASSERT_EQUAL_STRING("old", e->oldValue);
}

static void test_stage_null_key_rejected() {
  TransactionalNvs txn;
  txn.begin("auth");
  TEST_ASSERT_FALSE(txn.stage(nullptr, "val"));
}

static void test_stage_null_value_rejected() {
  TransactionalNvs txn;
  txn.begin("auth");
  TEST_ASSERT_FALSE(txn.stage("key", nullptr));
}

static void test_stage_duplicate_key_rejected() {
  TransactionalNvs txn;
  txn.begin("auth");
  txn.stage("key1", "a");
  TEST_ASSERT_FALSE(txn.stage("key1", "b"));
  TEST_ASSERT_EQUAL(1, (int)txn.stagedCount());
}

static void test_stage_without_begin_rejected() {
  TransactionalNvs txn;
  TEST_ASSERT_FALSE(txn.stage("key", "val"));
}

static void test_stage_max_keys() {
  TransactionalNvs txn;
  txn.begin("ns");
  char key[8];
  for (size_t i = 0; i < PHANTOM_TNV_MAX_KEYS; ++i) {
    snprintf(key, sizeof(key), "k%zu", i);
    TEST_ASSERT_TRUE(txn.stage(key, "v"));
  }
  TEST_ASSERT_FALSE(txn.stage("overflow", "v"));
}

// ── commit ─────────────────────────────────────────────────────────────────────

static void test_commit_success() {
  TransactionalNvs txn;
  txn.begin("auth");
  txn.stage("hash", "abc");
  txn.stage("salt", "xyz");
  TEST_ASSERT_TRUE(txn.commit());
  TEST_ASSERT_EQUAL(TxnState::COMMITTED, txn.state());
  TEST_ASSERT_EQUAL(2, (int)txn.result().keysWritten);
  TEST_ASSERT_EQUAL(2, (int)txn.result().keysStaged);
}

static void test_commit_empty_fails() {
  TransactionalNvs txn;
  txn.begin("auth");
  TEST_ASSERT_FALSE(txn.commit());
  TEST_ASSERT_EQUAL(TxnState::FAILED, txn.state());
}

static void test_commit_without_begin_fails() {
  TransactionalNvs txn;
  TEST_ASSERT_FALSE(txn.commit());
}

// ── fault injection + rollback ────────────────────────────────────────────────

static void test_injected_failure_causes_rollback() {
  TransactionalNvs txn;
  txn.begin("auth");
  txn.stage("hash", "new_hash", "old_hash");
  txn.stage("salt", "new_salt", "old_salt");
  txn.injectFailureAt("salt");
  TEST_ASSERT_FALSE(txn.commit());
  TEST_ASSERT_EQUAL(TxnState::ROLLED_BACK, txn.state());
  TEST_ASSERT_EQUAL_STRING("salt", txn.result().failedKey);
  TEST_ASSERT_EQUAL(1, (int)txn.result().keysRolledBack);
}

static void test_first_key_failure_no_rollback_needed() {
  TransactionalNvs txn;
  txn.begin("auth");
  txn.stage("hash", "new", "old");
  txn.injectFailureAt("hash");
  TEST_ASSERT_FALSE(txn.commit());
  TEST_ASSERT_EQUAL(TxnState::ROLLED_BACK, txn.state());
  TEST_ASSERT_EQUAL(0, (int)txn.result().keysRolledBack);
}

static void test_clear_injected_failure() {
  TransactionalNvs txn;
  txn.injectFailureAt("key");
  txn.clearInjectedFailure();
  txn.begin("ns");
  txn.stage("key", "val");
  TEST_ASSERT_TRUE(txn.commit());
}

// ── reset ──────────────────────────────────────────────────────────────────────

static void test_reset_allows_reuse() {
  TransactionalNvs txn;
  txn.begin("auth");
  txn.stage("key", "val");
  txn.commit();
  txn.reset();
  TEST_ASSERT_EQUAL(TxnState::IDLE, txn.state());
  TEST_ASSERT_EQUAL(0, (int)txn.stagedCount());
  TEST_ASSERT_TRUE(txn.begin("wifi"));
}

// ── entryAt ────────────────────────────────────────────────────────────────────

static void test_entry_at_valid() {
  TransactionalNvs txn;
  txn.begin("ns");
  txn.stage("k", "v");
  const TxnEntry *e = txn.entryAt(0);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL_STRING("k", e->key);
  TEST_ASSERT_EQUAL_STRING("v", e->newValue);
}

static void test_entry_at_out_of_range() {
  TransactionalNvs txn;
  TEST_ASSERT_NULL(txn.entryAt(0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_begin_sets_staging);
  RUN_TEST(test_begin_null_ns_rejected);
  RUN_TEST(test_begin_empty_ns_rejected);
  RUN_TEST(test_begin_twice_rejected);
  RUN_TEST(test_stage_single_key);
  RUN_TEST(test_stage_multiple_keys);
  RUN_TEST(test_stage_with_old_value);
  RUN_TEST(test_stage_null_key_rejected);
  RUN_TEST(test_stage_null_value_rejected);
  RUN_TEST(test_stage_duplicate_key_rejected);
  RUN_TEST(test_stage_without_begin_rejected);
  RUN_TEST(test_stage_max_keys);
  RUN_TEST(test_commit_success);
  RUN_TEST(test_commit_empty_fails);
  RUN_TEST(test_commit_without_begin_fails);
  RUN_TEST(test_injected_failure_causes_rollback);
  RUN_TEST(test_first_key_failure_no_rollback_needed);
  RUN_TEST(test_clear_injected_failure);
  RUN_TEST(test_reset_allows_reuse);
  RUN_TEST(test_entry_at_valid);
  RUN_TEST(test_entry_at_out_of_range);
  return UNITY_END();
}
