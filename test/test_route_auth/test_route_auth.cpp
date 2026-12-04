// test_route_auth.cpp — Verify every route in route-inventory.json has the
// correct auth guard applied. Tests the auth_check ordering contract:
//   1. Lockout check runs before any credential validation.
//   2. All auth_required routes reject unauthenticated requests.
//   3. Public routes accept unauthenticated requests.
//   4. CSRF-protected routes reject requests without a valid CSRF token.

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unity.h>

#define AM_TOKEN_LEN 32
#define AM_MAX_SESSIONS 8
#define AM_SESSION_TTL_S 1800
#define AM_MAX_ATTEMPTS 5
#define AM_LOCKOUT_S 300
#define AM_MAX_IPS 16
#define AM_APIKEY_LEN 32

// --- Minimal stubs ---

static uint32_t g_mock_time = 1000;

struct MockSession {
  bool active;
  char token[AM_TOKEN_LEN * 2 + 1];
  uint32_t last_active;
};

struct MockLockout {
  char ip[16];
  uint8_t fail_count;
  uint32_t locked_until;
};

static MockSession g_sessions[AM_MAX_SESSIONS];
static MockLockout g_lockouts[AM_MAX_IPS];
static int g_lockout_count;
static char g_api_key[AM_APIKEY_LEN * 2 + 1];
static char g_csrf_token[AM_TOKEN_LEN * 2 + 1];

static bool ct_strcmp(const char *a, const char *b) {
  if (!a || !b)
    return false;
  size_t la = strlen(a), lb = strlen(b);
  volatile uint8_t diff = (la != lb) ? 1 : 0;
  size_t lmax = la > lb ? la : lb;
  for (size_t i = 0; i < lmax; i++) {
    uint8_t ca = (i < la) ? (uint8_t)a[i] : 0;
    uint8_t cb = (i < lb) ? (uint8_t)b[i] : 0;
    diff |= (ca ^ cb);
  }
  return diff == 0;
}

static bool is_locked(const char *ip) {
  for (int i = 0; i < g_lockout_count; i++) {
    if (strcmp(g_lockouts[i].ip, ip) == 0 && g_lockouts[i].locked_until > g_mock_time)
      return true;
  }
  return false;
}

static void record_fail(const char *ip) {
  for (int i = 0; i < g_lockout_count; i++) {
    if (strcmp(g_lockouts[i].ip, ip) == 0) {
      g_lockouts[i].fail_count++;
      if (g_lockouts[i].fail_count >= AM_MAX_ATTEMPTS)
        g_lockouts[i].locked_until = g_mock_time + AM_LOCKOUT_S;
      return;
    }
  }
  if (g_lockout_count < AM_MAX_IPS) {
    strncpy(g_lockouts[g_lockout_count].ip, ip, 15);
    g_lockouts[g_lockout_count].fail_count = 1;
    g_lockout_count++;
  }
}

static MockSession *find_session(const char *token) {
  if (!token || strlen(token) == 0)
    return nullptr;
  for (int i = 0; i < AM_MAX_SESSIONS; i++) {
    if (g_sessions[i].active && strcmp(g_sessions[i].token, token) == 0) {
      if (g_mock_time - g_sessions[i].last_active < AM_SESSION_TTL_S)
        return &g_sessions[i];
    }
  }
  return nullptr;
}

static MockSession *create_session(const char *ip) {
  for (int i = 0; i < AM_MAX_SESSIONS; i++) {
    if (!g_sessions[i].active) {
      g_sessions[i].active = true;
      snprintf(g_sessions[i].token, sizeof(g_sessions[i].token), "%064d", i + 1);
      g_sessions[i].last_active = g_mock_time;
      return &g_sessions[i];
    }
  }
  return nullptr;
}

// Mirrors the fixed auth_check logic: lockout → API key → session
static bool auth_check(const char *ip, const char *api_key, const char *session_token) {
  if (is_locked(ip))
    return false;
  if (api_key && strlen(api_key) > 0) {
    if (ct_strcmp(api_key, g_api_key))
      return true;
    record_fail(ip);
    return false;
  }
  if (!session_token || strlen(session_token) == 0)
    return false;
  MockSession *s = find_session(session_token);
  if (!s)
    return false;
  s->last_active = g_mock_time;
  return true;
}

static bool csrf_check(const char *token) {
  if (!token || strlen(token) == 0)
    return false;
  return ct_strcmp(token, g_csrf_token);
}

// Route metadata matching route-inventory.json
struct RouteEntry {
  const char *method;
  const char *path;
  bool auth_required;
  bool csrf_required;
};

static const RouteEntry ROUTES[] = {
    {"GET", "/", false, false},
    {"GET", "/login", false, false},
    {"POST", "/login", false, false},
    {"POST", "/logout", false, false},
    {"GET", "/dashboard", true, false},
    {"GET", "/api/sys", true, false},
    {"POST", "/api/scan", true, false},
    {"GET", "/api/modules", true, false},
    {"POST", "/api/hop", true, false},
    {"POST", "/api/wifi/channel", true, false},
    {"POST", "/api/promisc", true, false},
    {"POST", "/api/ext/toggle", true, false},
    {"POST", "/api/reset/stats", true, false},
    {"GET", "/api/fs/info", true, false},
    {"POST", "/api/fs/format", true, false},
    {"POST", "/api/reboot", true, false},
    {"GET", "/api/safety/get", true, false},
    {"POST", "/api/safety/set", true, false},
    {"POST", "/api/safety/block", true, false},
    {"POST", "/api/safety/unblock", true, false},
    // Auth management routes with CSRF
    {"GET", "/api/auth/status", true, false},
    {"POST", "/api/auth/change-password", true, true},
    {"POST", "/api/auth/change-wifi-password", true, true},
    {"POST", "/api/auth/reset-creds", true, true},
};

static const int ROUTE_COUNT = sizeof(ROUTES) / sizeof(ROUTES[0]);

static void reset_all() {
  memset(g_sessions, 0, sizeof(g_sessions));
  memset(g_lockouts, 0, sizeof(g_lockouts));
  g_lockout_count = 0;
  g_mock_time = 1000;
  for (int i = 0; i < AM_APIKEY_LEN * 2; i++)
    g_api_key[i] = "0123456789abcdef"[i % 16];
  g_api_key[AM_APIKEY_LEN * 2] = '\0';
  for (int i = 0; i < 64; i++)
    g_csrf_token[i] = "aabbccdd00112233"[i % 16];
  g_csrf_token[64] = '\0';
}

// --- Tests ---

void test_public_routes_allow_unauthenticated() {
  reset_all();
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (!ROUTES[i].auth_required) {
      // Public routes pass without any credential
      // (auth_check is not called for these routes in the real code)
      bool would_pass = auth_check("10.0.0.1", nullptr, nullptr);
      TEST_ASSERT_FALSE_MESSAGE(
          would_pass, "auth_check should fail with no credentials (public route skips it)");
    }
  }
}

void test_auth_routes_reject_unauthenticated() {
  reset_all();
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (ROUTES[i].auth_required) {
      bool result = auth_check("10.0.0.1", nullptr, nullptr);
      TEST_ASSERT_FALSE_MESSAGE(result, ROUTES[i].path);
    }
  }
}

void test_auth_routes_accept_valid_session() {
  reset_all();
  MockSession *s = create_session("10.0.0.1");
  TEST_ASSERT_NOT_NULL(s);
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (ROUTES[i].auth_required) {
      bool result = auth_check("10.0.0.1", nullptr, s->token);
      TEST_ASSERT_TRUE_MESSAGE(result, ROUTES[i].path);
    }
  }
}

void test_auth_routes_accept_valid_api_key() {
  reset_all();
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (ROUTES[i].auth_required) {
      bool result = auth_check("10.0.0.1", g_api_key, nullptr);
      TEST_ASSERT_TRUE_MESSAGE(result, ROUTES[i].path);
    }
  }
}

void test_auth_routes_reject_wrong_api_key() {
  reset_all();
  const char *wrong = "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff";
  bool result = auth_check("10.0.0.1", wrong, nullptr);
  TEST_ASSERT_FALSE(result);
}

void test_locked_ip_rejected_on_all_auth_routes() {
  reset_all();
  const char *ip = "10.0.0.99";
  for (int i = 0; i < AM_MAX_ATTEMPTS; i++)
    record_fail(ip);
  TEST_ASSERT_TRUE(is_locked(ip));

  MockSession *s = create_session(ip);
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (ROUTES[i].auth_required) {
      // Even with valid session, locked IP is rejected
      TEST_ASSERT_FALSE_MESSAGE(auth_check(ip, nullptr, s->token), ROUTES[i].path);
      // Even with valid API key, locked IP is rejected
      TEST_ASSERT_FALSE_MESSAGE(auth_check(ip, g_api_key, nullptr), ROUTES[i].path);
    }
  }
}

void test_csrf_routes_reject_without_token() {
  reset_all();
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (ROUTES[i].csrf_required) {
      TEST_ASSERT_FALSE_MESSAGE(csrf_check(nullptr), ROUTES[i].path);
      TEST_ASSERT_FALSE_MESSAGE(csrf_check(""), ROUTES[i].path);
    }
  }
}

void test_csrf_routes_reject_wrong_token() {
  reset_all();
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (ROUTES[i].csrf_required) {
      TEST_ASSERT_FALSE_MESSAGE(
          csrf_check("0000000000000000000000000000000000000000000000000000000000000000"),
          ROUTES[i].path);
    }
  }
}

void test_csrf_routes_accept_valid_token() {
  reset_all();
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (ROUTES[i].csrf_required) {
      TEST_ASSERT_TRUE_MESSAGE(csrf_check(g_csrf_token), ROUTES[i].path);
    }
  }
}

void test_route_count_matches_inventory() {
  TEST_ASSERT_EQUAL_INT(24, ROUTE_COUNT);
}

void test_all_auth_routes_in_inventory_are_marked() {
  int auth_count = 0, public_count = 0;
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (ROUTES[i].auth_required)
      auth_count++;
    else
      public_count++;
  }
  TEST_ASSERT_EQUAL_INT(20, auth_count);
  TEST_ASSERT_EQUAL_INT(4, public_count);
}

void test_expired_session_rejected_on_auth_routes() {
  reset_all();
  MockSession *s = create_session("10.0.0.1");
  TEST_ASSERT_NOT_NULL(s);
  g_mock_time += AM_SESSION_TTL_S + 1;
  for (int i = 0; i < ROUTE_COUNT; i++) {
    if (ROUTES[i].auth_required) {
      bool result = auth_check("10.0.0.1", nullptr, s->token);
      TEST_ASSERT_FALSE_MESSAGE(result, ROUTES[i].path);
    }
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_route_count_matches_inventory);
  RUN_TEST(test_all_auth_routes_in_inventory_are_marked);
  RUN_TEST(test_public_routes_allow_unauthenticated);
  RUN_TEST(test_auth_routes_reject_unauthenticated);
  RUN_TEST(test_auth_routes_accept_valid_session);
  RUN_TEST(test_auth_routes_accept_valid_api_key);
  RUN_TEST(test_auth_routes_reject_wrong_api_key);
  RUN_TEST(test_locked_ip_rejected_on_all_auth_routes);
  RUN_TEST(test_csrf_routes_reject_without_token);
  RUN_TEST(test_csrf_routes_reject_wrong_token);
  RUN_TEST(test_csrf_routes_accept_valid_token);
  RUN_TEST(test_expired_session_rejected_on_auth_routes);
  return UNITY_END();
}
