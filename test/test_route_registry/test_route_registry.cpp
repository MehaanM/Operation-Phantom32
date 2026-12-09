// test_route_registry.cpp — Tests for RouteRegistry.

#include <stdio.h>

#include "unity.h"
#include "core/RouteRegistry.h"

void setUp() {}
void tearDown() {}

// ── registration ──────────────────────────────────────────────────────────────

static void test_register_route() {
  RouteRegistry rr;
  TEST_ASSERT_TRUE(rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION));
  TEST_ASSERT_EQUAL(1, (int)rr.routeCount());
}

static void test_register_null_path_rejected() {
  RouteRegistry rr;
  TEST_ASSERT_FALSE(rr.registerRoute(nullptr, HttpMethod::GET, AuthLevel::NONE));
}

static void test_register_empty_path_rejected() {
  RouteRegistry rr;
  TEST_ASSERT_FALSE(rr.registerRoute("", HttpMethod::GET, AuthLevel::NONE));
}

static void test_register_duplicate_rejected() {
  RouteRegistry rr;
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  TEST_ASSERT_FALSE(rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::NONE));
}

static void test_same_path_different_method_ok() {
  RouteRegistry rr;
  TEST_ASSERT_TRUE(rr.registerRoute("/api/hop", HttpMethod::GET, AuthLevel::SESSION));
  TEST_ASSERT_TRUE(rr.registerRoute("/api/hop", HttpMethod::POST, AuthLevel::SESSION, true));
  TEST_ASSERT_EQUAL(2, (int)rr.routeCount());
}

static void test_register_max_routes() {
  RouteRegistry rr;
  char path[16];
  for (size_t i = 0; i < RR_MAX_ROUTES; ++i) {
    snprintf(path, sizeof(path), "/r/%zu", i);
    TEST_ASSERT_TRUE(rr.registerRoute(path, HttpMethod::GET, AuthLevel::NONE));
  }
  TEST_ASSERT_FALSE(rr.registerRoute("/overflow", HttpMethod::GET, AuthLevel::NONE));
}

// ── lookup ────────────────────────────────────────────────────────────────────

static void test_lookup_found() {
  RouteRegistry rr;
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION, false, RateLimitTier::NONE, 0,
                   "System info");
  const RoutePolicy *p = rr.lookup("/api/sys", HttpMethod::GET);
  TEST_ASSERT_NOT_NULL(p);
  TEST_ASSERT_EQUAL_STRING("/api/sys", p->path);
  TEST_ASSERT_EQUAL(AuthLevel::SESSION, p->auth);
  TEST_ASSERT_EQUAL_STRING("System info", p->description);
}

static void test_lookup_not_found() {
  RouteRegistry rr;
  TEST_ASSERT_NULL(rr.lookup("/nope", HttpMethod::GET));
}

static void test_lookup_null_path() {
  RouteRegistry rr;
  TEST_ASSERT_NULL(rr.lookup(nullptr, HttpMethod::GET));
}

static void test_lookup_wrong_method() {
  RouteRegistry rr;
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  TEST_ASSERT_NULL(rr.lookup("/api/sys", HttpMethod::POST));
}

static void test_lookup_any_method() {
  RouteRegistry rr;
  rr.registerRoute("/health", HttpMethod::ANY, AuthLevel::NONE);
  TEST_ASSERT_NOT_NULL(rr.lookup("/health", HttpMethod::GET));
  TEST_ASSERT_NOT_NULL(rr.lookup("/health", HttpMethod::POST));
}

// ── security queries ──────────────────────────────────────────────────────────

static void test_requires_auth() {
  RouteRegistry rr;
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  rr.registerRoute("/login", HttpMethod::GET, AuthLevel::NONE);
  TEST_ASSERT_TRUE(rr.requiresAuth("/api/sys", HttpMethod::GET));
  TEST_ASSERT_FALSE(rr.requiresAuth("/login", HttpMethod::GET));
}

static void test_requires_csrf() {
  RouteRegistry rr;
  rr.registerRoute("/api/reboot", HttpMethod::POST, AuthLevel::SESSION, true);
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  TEST_ASSERT_TRUE(rr.requiresCsrf("/api/reboot", HttpMethod::POST));
  TEST_ASSERT_FALSE(rr.requiresCsrf("/api/sys", HttpMethod::GET));
}

static void test_is_rate_limited() {
  RouteRegistry rr;
  rr.registerRoute("/login", HttpMethod::POST, AuthLevel::NONE, false, RateLimitTier::RL_HIGH, 5);
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  TEST_ASSERT_TRUE(rr.isRateLimited("/login", HttpMethod::POST));
  TEST_ASSERT_FALSE(rr.isRateLimited("/api/sys", HttpMethod::GET));
}

// ── warnings ──────────────────────────────────────────────────────────────────

static void test_warning_post_without_csrf() {
  RouteRegistry rr;
  rr.registerRoute("/api/data", HttpMethod::POST, AuthLevel::SESSION, false);
  TEST_ASSERT_EQUAL(1, (int)rr.warnings());
}

static void test_no_warning_post_with_csrf() {
  RouteRegistry rr;
  rr.registerRoute("/api/data", HttpMethod::POST, AuthLevel::SESSION, true);
  TEST_ASSERT_EQUAL(0, (int)rr.warnings());
}

static void test_no_warning_public_post() {
  RouteRegistry rr;
  rr.registerRoute("/login", HttpMethod::POST, AuthLevel::NONE, false);
  TEST_ASSERT_EQUAL(0, (int)rr.warnings());
}

// ── stats ─────────────────────────────────────────────────────────────────────

static void test_stats() {
  RouteRegistry rr;
  rr.registerRoute("/login", HttpMethod::GET, AuthLevel::NONE);
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  rr.registerRoute("/api/reboot", HttpMethod::POST, AuthLevel::SESSION, true,
                   RateLimitTier::RL_HIGH, 5);
  RegistryStats s = rr.stats();
  TEST_ASSERT_EQUAL(3, (int)s.totalRoutes);
  TEST_ASSERT_EQUAL(1, (int)s.publicRoutes);
  TEST_ASSERT_EQUAL(2, (int)s.protectedRoutes);
  TEST_ASSERT_EQUAL(1, (int)s.csrfRoutes);
  TEST_ASSERT_EQUAL(1, (int)s.rateLimitedRoutes);
}

// ── audit ─────────────────────────────────────────────────────────────────────

static void test_audit_missing_csrf() {
  RouteRegistry rr;
  rr.registerRoute("/api/a", HttpMethod::POST, AuthLevel::SESSION, true);
  rr.registerRoute("/api/b", HttpMethod::POST, AuthLevel::SESSION, false);
  rr.registerRoute("/api/c", HttpMethod::GET, AuthLevel::SESSION, false);
  const RoutePolicy *out[8];
  size_t n = rr.auditMissingCsrf(out, 8);
  TEST_ASSERT_EQUAL(1, (int)n);
  TEST_ASSERT_EQUAL_STRING("/api/b", out[0]->path);
}

static void test_audit_no_rate_limit() {
  RouteRegistry rr;
  rr.registerRoute("/api/a", HttpMethod::GET, AuthLevel::SESSION, false, RateLimitTier::RL_HIGH,
                   10);
  rr.registerRoute("/api/b", HttpMethod::GET, AuthLevel::SESSION);
  const RoutePolicy *out[8];
  size_t n = rr.auditNoRateLimit(out, 8);
  TEST_ASSERT_EQUAL(1, (int)n);
  TEST_ASSERT_EQUAL_STRING("/api/b", out[0]->path);
}

// ── JSON export ───────────────────────────────────────────────────────────────

static void test_export_json() {
  RouteRegistry rr;
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  char buf[512];
  size_t len = rr.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"routes\":["));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"/api/sys\""));
}

static void test_export_json_null_buffer() {
  RouteRegistry rr;
  TEST_ASSERT_EQUAL(0, (int)rr.exportJson(nullptr, 100));
}

// ── enforcement fail-closed ───────────────────────────────────────────────────

static void test_enforce_null_auth_callback_denies() {
  RouteRegistry rr;
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  auto result = rr.enforcePolicy("/api/sys", HttpMethod::GET);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::DENY_AUTH, (int)result);
}

static void test_enforce_null_csrf_callback_denies() {
  RouteRegistry rr;
  rr.registerRoute("/api/data", HttpMethod::POST, AuthLevel::NONE, true);
  auto result = rr.enforcePolicy("/api/data", HttpMethod::POST);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::DENY_CSRF, (int)result);
}

static void test_enforce_null_rate_limit_callback_denies() {
  RouteRegistry rr;
  rr.registerRoute("/login", HttpMethod::POST, AuthLevel::NONE, false, RateLimitTier::RL_HIGH, 5);
  auto result = rr.enforcePolicy("/login", HttpMethod::POST);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::DENY_RATE_LIMIT, (int)result);
}

static void test_export_json_escapes_quotes() {
  RouteRegistry rr;
  rr.registerRoute("/api/t\"p", HttpMethod::GET, AuthLevel::NONE);
  char buf[512];
  size_t len = rr.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\\\""));
}

static void test_export_json_escapes_backslash() {
  RouteRegistry rr;
  rr.registerRoute("/api/t\\p", HttpMethod::GET, AuthLevel::NONE);
  char buf[512];
  size_t len = rr.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\\\\"));
}

static void test_export_json_escapes_control_chars() {
  RouteRegistry rr;
  rr.registerRoute("/api/t\np", HttpMethod::GET, AuthLevel::NONE);
  char buf[512];
  size_t len = rr.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\\u000a"));
}

static bool g_auth_result = false;
static bool stubAuthCheck() {
  return g_auth_result;
}
static bool g_csrf_result = false;
static bool stubCsrfCheck() {
  return g_csrf_result;
}
static bool g_rl_result = false;
static bool stubRateLimitCheck(uint16_t) {
  return g_rl_result;
}
static bool g_iv_result = false;
static bool stubInputValidationCheck(const char *) {
  return g_iv_result;
}

static void test_enforce_failing_auth_callback_denies() {
  RouteRegistry rr;
  g_auth_result = false;
  rr.setEnforcementCallbacks(stubAuthCheck, stubCsrfCheck, stubRateLimitCheck);
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  auto result = rr.enforcePolicy("/api/sys", HttpMethod::GET);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::DENY_AUTH, (int)result);
}

static void test_enforce_failing_csrf_callback_denies() {
  RouteRegistry rr;
  g_auth_result = true;
  g_csrf_result = false;
  rr.setEnforcementCallbacks(stubAuthCheck, stubCsrfCheck, stubRateLimitCheck);
  rr.registerRoute("/api/data", HttpMethod::POST, AuthLevel::SESSION, true);
  auto result = rr.enforcePolicy("/api/data", HttpMethod::POST);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::DENY_CSRF, (int)result);
}

static void test_enforce_failing_rate_limit_callback_denies() {
  RouteRegistry rr;
  g_auth_result = true;
  g_csrf_result = true;
  g_rl_result = false;
  rr.setEnforcementCallbacks(stubAuthCheck, stubCsrfCheck, stubRateLimitCheck);
  rr.registerRoute("/api/data", HttpMethod::POST, AuthLevel::SESSION, true, RateLimitTier::RL_HIGH,
                   5);
  auto result = rr.enforcePolicy("/api/data", HttpMethod::POST);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::DENY_RATE_LIMIT, (int)result);
}

static void test_enforce_null_input_validation_callback_denies() {
  RouteRegistry rr;
  g_auth_result = true;
  rr.setEnforcementCallbacks(stubAuthCheck, stubCsrfCheck);
  rr.registerRoute("/api/scan", HttpMethod::GET, AuthLevel::SESSION, false, RateLimitTier::NONE, 0,
                   nullptr, true);
  auto result = rr.enforcePolicy("/api/scan", HttpMethod::GET);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::DENY_INPUT, (int)result);
}

static void test_enforce_failing_input_validation_callback_denies() {
  RouteRegistry rr;
  g_auth_result = true;
  g_iv_result = false;
  rr.setEnforcementCallbacks(stubAuthCheck, stubCsrfCheck, nullptr, stubInputValidationCheck);
  rr.registerRoute("/api/scan", HttpMethod::GET, AuthLevel::SESSION, false, RateLimitTier::NONE, 0,
                   nullptr, true);
  auto result = rr.enforcePolicy("/api/scan", HttpMethod::GET);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::DENY_INPUT, (int)result);
}

static void test_enforce_passing_input_validation_allows() {
  RouteRegistry rr;
  g_auth_result = true;
  g_iv_result = true;
  rr.setEnforcementCallbacks(stubAuthCheck, stubCsrfCheck, nullptr, stubInputValidationCheck);
  rr.registerRoute("/api/scan", HttpMethod::GET, AuthLevel::SESSION, false, RateLimitTier::NONE, 0,
                   nullptr, true);
  auto result = rr.enforcePolicy("/api/scan", HttpMethod::GET);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::ALLOW, (int)result);
}

static void test_enforce_all_pass_allows() {
  RouteRegistry rr;
  g_auth_result = true;
  g_csrf_result = true;
  g_rl_result = true;
  rr.setEnforcementCallbacks(stubAuthCheck, stubCsrfCheck, stubRateLimitCheck);
  rr.registerRoute("/api/data", HttpMethod::POST, AuthLevel::SESSION, true, RateLimitTier::RL_HIGH,
                   5);
  auto result = rr.enforcePolicy("/api/data", HttpMethod::POST);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::ALLOW, (int)result);
}

static void test_enforce_unknown_route() {
  RouteRegistry rr;
  auto result = rr.enforcePolicy("/nope", HttpMethod::GET);
  TEST_ASSERT_EQUAL((int)RouteRegistry::PolicyResult::UNKNOWN_ROUTE, (int)result);
}

// ── routeAt ───────────────────────────────────────────────────────────────────

static void test_route_at_valid() {
  RouteRegistry rr;
  rr.registerRoute("/api/sys", HttpMethod::GET, AuthLevel::SESSION);
  const RoutePolicy *p = rr.routeAt(0);
  TEST_ASSERT_NOT_NULL(p);
  TEST_ASSERT_EQUAL_STRING("/api/sys", p->path);
}

static void test_route_at_out_of_range() {
  RouteRegistry rr;
  TEST_ASSERT_NULL(rr.routeAt(0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_register_route);
  RUN_TEST(test_register_null_path_rejected);
  RUN_TEST(test_register_empty_path_rejected);
  RUN_TEST(test_register_duplicate_rejected);
  RUN_TEST(test_same_path_different_method_ok);
  RUN_TEST(test_register_max_routes);
  RUN_TEST(test_lookup_found);
  RUN_TEST(test_lookup_not_found);
  RUN_TEST(test_lookup_null_path);
  RUN_TEST(test_lookup_wrong_method);
  RUN_TEST(test_lookup_any_method);
  RUN_TEST(test_requires_auth);
  RUN_TEST(test_requires_csrf);
  RUN_TEST(test_is_rate_limited);
  RUN_TEST(test_warning_post_without_csrf);
  RUN_TEST(test_no_warning_post_with_csrf);
  RUN_TEST(test_no_warning_public_post);
  RUN_TEST(test_stats);
  RUN_TEST(test_audit_missing_csrf);
  RUN_TEST(test_audit_no_rate_limit);
  RUN_TEST(test_export_json);
  RUN_TEST(test_export_json_null_buffer);
  RUN_TEST(test_enforce_null_auth_callback_denies);
  RUN_TEST(test_enforce_null_csrf_callback_denies);
  RUN_TEST(test_enforce_null_rate_limit_callback_denies);
  RUN_TEST(test_export_json_escapes_quotes);
  RUN_TEST(test_export_json_escapes_backslash);
  RUN_TEST(test_export_json_escapes_control_chars);
  RUN_TEST(test_enforce_failing_auth_callback_denies);
  RUN_TEST(test_enforce_failing_csrf_callback_denies);
  RUN_TEST(test_enforce_failing_rate_limit_callback_denies);
  RUN_TEST(test_enforce_null_input_validation_callback_denies);
  RUN_TEST(test_enforce_failing_input_validation_callback_denies);
  RUN_TEST(test_enforce_passing_input_validation_allows);
  RUN_TEST(test_enforce_all_pass_allows);
  RUN_TEST(test_enforce_unknown_route);
  RUN_TEST(test_route_at_valid);
  RUN_TEST(test_route_at_out_of_range);
  return UNITY_END();
}
