// test_session_manager.cpp — Tests for SessionManager.

#include <stdio.h>

#include "unity.h"
#include "core/SessionManager.h"

void setUp() {}
void tearDown() {}

static void fillToken(Session *s, const char *tok) {
  strncpy(s->token, tok, SM_TOKEN_LEN * 2);
  s->token[SM_TOKEN_LEN * 2] = '\0';
}

// ── create ─────────────────────────────────────────────────────────────────────

static void test_create_session() {
  SessionManager sm;
  Session *s = sm.create("10.0.0.1", 1000);
  TEST_ASSERT_NOT_NULL(s);
  fillToken(s, "tok_aaa");
  TEST_ASSERT_EQUAL(1, (int)sm.activeCount());
  TEST_ASSERT_EQUAL(1, (int)sm.stats().totalCreated);
}

static void test_create_null_ip_rejected() {
  SessionManager sm;
  TEST_ASSERT_NULL(sm.create(nullptr, 1000));
}

static void test_create_at_capacity() {
  SessionManager sm;
  sm.setMaxPerIp(SM_MAX_SESSIONS + 1);
  for (size_t i = 0; i < SM_MAX_SESSIONS; ++i) {
    Session *s = sm.create("10.0.0.1", 1000);
    TEST_ASSERT_NOT_NULL(s);
    char tok[16];
    snprintf(tok, sizeof(tok), "tok_%zu", i);
    fillToken(s, tok);
  }
  TEST_ASSERT_NULL(sm.create("10.0.0.1", 1000));
  TEST_ASSERT_TRUE(sm.stats().totalRejected > 0);
}

// ── per-IP limit ──────────────────────────────────────────────────────────────

static void test_per_ip_limit() {
  SessionManager sm;
  sm.setMaxPerIp(2);
  Session *s1 = sm.create("10.0.0.1", 1000);
  fillToken(s1, "a1");
  Session *s2 = sm.create("10.0.0.1", 1000);
  fillToken(s2, "a2");
  TEST_ASSERT_NULL(sm.create("10.0.0.1", 1000));

  // Different IP is fine
  Session *s3 = sm.create("10.0.0.2", 1000);
  TEST_ASSERT_NOT_NULL(s3);
}

// ── validate ──────────────────────────────────────────────────────────────────

static void test_validate_valid_token() {
  SessionManager sm;
  Session *s = sm.create("10.0.0.1", 1000);
  fillToken(s, "valid_token_123");
  Session *v = sm.validate("valid_token_123", 2000);
  TEST_ASSERT_NOT_NULL(v);
  TEST_ASSERT_EQUAL(2000, (int)v->lastActivityMs);
}

static void test_validate_invalid_token() {
  SessionManager sm;
  Session *s = sm.create("10.0.0.1", 1000);
  fillToken(s, "real_token");
  TEST_ASSERT_NULL(sm.validate("wrong_token", 2000));
}

static void test_validate_null_token() {
  SessionManager sm;
  TEST_ASSERT_NULL(sm.validate(nullptr, 1000));
}

static void test_validate_empty_token() {
  SessionManager sm;
  TEST_ASSERT_NULL(sm.validate("", 1000));
}

static void test_validate_expired_session() {
  SessionManager sm;
  sm.setTtlSeconds(10);
  Session *s = sm.create("10.0.0.1", 1000);
  fillToken(s, "expire_me");
  // 11 seconds later: past the 10-second TTL
  TEST_ASSERT_NULL(sm.validate("expire_me", 12000));
  TEST_ASSERT_EQUAL(0, (int)sm.activeCount());
  TEST_ASSERT_EQUAL(1, (int)sm.stats().totalExpired);
}

// ── sliding window ────────────────────────────────────────────────────────────

static void test_sliding_window_extends_expiry() {
  SessionManager sm;
  sm.setTtlSeconds(10);
  Session *s = sm.create("10.0.0.1", 0);
  fillToken(s, "slide_tok");

  // Validate at 8 seconds (before expiry at 10s)
  Session *v = sm.validate("slide_tok", 8000);
  TEST_ASSERT_NOT_NULL(v);

  // Should now expire at 18s (8+10), not 10s
  Session *v2 = sm.validate("slide_tok", 15000);
  TEST_ASSERT_NOT_NULL(v2);
}

// ── invalidate ────────────────────────────────────────────────────────────────

static void test_invalidate_specific() {
  SessionManager sm;
  Session *s = sm.create("10.0.0.1", 1000);
  fillToken(s, "del_me");
  TEST_ASSERT_TRUE(sm.invalidate("del_me"));
  TEST_ASSERT_EQUAL(0, (int)sm.activeCount());
  TEST_ASSERT_NULL(sm.validate("del_me", 2000));
}

static void test_invalidate_nonexistent() {
  SessionManager sm;
  TEST_ASSERT_FALSE(sm.invalidate("nope"));
}

static void test_invalidate_all() {
  SessionManager sm;
  sm.setMaxPerIp(10);
  Session *s1 = sm.create("10.0.0.1", 1000);
  fillToken(s1, "a");
  Session *s2 = sm.create("10.0.0.2", 1000);
  fillToken(s2, "b");
  TEST_ASSERT_EQUAL(2, (int)sm.invalidateAll());
  TEST_ASSERT_EQUAL(0, (int)sm.activeCount());
}

static void test_invalidate_by_ip() {
  SessionManager sm;
  sm.setMaxPerIp(10);
  Session *s1 = sm.create("10.0.0.1", 1000);
  fillToken(s1, "x");
  Session *s2 = sm.create("10.0.0.1", 1000);
  fillToken(s2, "y");
  Session *s3 = sm.create("10.0.0.2", 1000);
  fillToken(s3, "z");
  TEST_ASSERT_EQUAL(2, (int)sm.invalidateByIp("10.0.0.1"));
  TEST_ASSERT_EQUAL(1, (int)sm.activeCount());
  TEST_ASSERT_NOT_NULL(sm.validate("z", 2000));
}

// ── reap ──────────────────────────────────────────────────────────────────────

static void test_reap_expired() {
  SessionManager sm;
  sm.setTtlSeconds(5);
  Session *s = sm.create("10.0.0.1", 0);
  fillToken(s, "reapme");
  TEST_ASSERT_EQUAL(1, (int)sm.reap(6000));
  TEST_ASSERT_EQUAL(0, (int)sm.activeCount());
}

static void test_reap_keeps_valid() {
  SessionManager sm;
  sm.setTtlSeconds(60);
  Session *s = sm.create("10.0.0.1", 0);
  fillToken(s, "keepme");
  TEST_ASSERT_EQUAL(0, (int)sm.reap(5000));
  TEST_ASSERT_EQUAL(1, (int)sm.activeCount());
}

// ── sessions for IP ───────────────────────────────────────────────────────────

static void test_sessions_for_ip() {
  SessionManager sm;
  sm.setMaxPerIp(5);
  Session *s1 = sm.create("10.0.0.1", 1000);
  fillToken(s1, "aa");
  Session *s2 = sm.create("10.0.0.1", 1000);
  fillToken(s2, "bb");
  Session *s3 = sm.create("10.0.0.2", 1000);
  fillToken(s3, "cc");
  TEST_ASSERT_EQUAL(2, (int)sm.sessionsForIp("10.0.0.1"));
  TEST_ASSERT_EQUAL(1, (int)sm.sessionsForIp("10.0.0.2"));
  TEST_ASSERT_EQUAL(0, (int)sm.sessionsForIp("10.0.0.3"));
}

// ── slot reuse ────────────────────────────────────────────────────────────────

static void test_slot_reuse_after_invalidation() {
  SessionManager sm;
  sm.setMaxPerIp(SM_MAX_SESSIONS + 1);
  for (size_t i = 0; i < SM_MAX_SESSIONS; ++i) {
    Session *s = sm.create("10.0.0.1", 1000);
    char tok[16];
    snprintf(tok, sizeof(tok), "t%zu", i);
    fillToken(s, tok);
  }
  sm.invalidate("t0");
  Session *s = sm.create("10.0.0.1", 2000);
  TEST_ASSERT_NOT_NULL(s);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_create_session);
  RUN_TEST(test_create_null_ip_rejected);
  RUN_TEST(test_create_at_capacity);
  RUN_TEST(test_per_ip_limit);
  RUN_TEST(test_validate_valid_token);
  RUN_TEST(test_validate_invalid_token);
  RUN_TEST(test_validate_null_token);
  RUN_TEST(test_validate_empty_token);
  RUN_TEST(test_validate_expired_session);
  RUN_TEST(test_sliding_window_extends_expiry);
  RUN_TEST(test_invalidate_specific);
  RUN_TEST(test_invalidate_nonexistent);
  RUN_TEST(test_invalidate_all);
  RUN_TEST(test_invalidate_by_ip);
  RUN_TEST(test_reap_expired);
  RUN_TEST(test_reap_keeps_valid);
  RUN_TEST(test_sessions_for_ip);
  RUN_TEST(test_slot_reuse_after_invalidation);
  return UNITY_END();
}
