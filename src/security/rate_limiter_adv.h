#pragma once
// rate_limiter_adv.h — Centralized per-endpoint, per-IP, per-tool rate limiter.
//
// All active radio transmission operations (deauth, beacon spam, probe flood,
// etc.) go through rla_check() before transmitting. This provides a single
// enforcement boundary that cannot be bypassed regardless of which tool
// initiated the transmission.
//
// Three independent rate axes:
//   1. Per-tool TX rate (frames/second)
//   2. Per-IP HTTP request rate (requests/minute, for web UI spam prevention)
//   3. Global TX rate budget (all tools combined)
//
// Limits are stored in NVS Preferences and are configurable at runtime via
// the /api/rla/* endpoints.

#include <Arduino.h>
#include <WebServer.h>
#include <Preferences.h>
#include <string.h>
#ifndef PHANTOM32_NATIVE_TEST
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#endif

extern WebServer server;

// ============================================================
// CONFIGURATION
// ============================================================

#ifdef PHANTOM32_LITE
#define RLA_MAX_TOOL_SLOTS 16  // maximum tool entries (reduced for LITE DRAM)
#define RLA_MAX_IP_SLOTS 6     // IPs to rate-track (reduced for LITE DRAM)
#else
#define RLA_MAX_TOOL_SLOTS 32  // maximum tool entries
#define RLA_MAX_IP_SLOTS 16    // IPs to rate-track
#endif
#define RLA_WINDOW_S 1      // rate window in seconds (sliding)
#define RLA_IP_WINDOW_S 60  // HTTP request window in seconds

#define RLA_DEFAULT_TX_FPS 20  // default max TX frames per second per tool
#define RLA_DEFAULT_BURST 50   // burst capacity (frames above steady rate)
#define RLA_GLOBAL_FPS 200     // combined max TX frames/second across all tools
#define RLA_HTTP_REQ_PM 300    // max HTTP requests per minute per IP

#define RLA_NVS_NS "phantom32"
#define RLA_NVS_GLOBAL_FPS "rla_gfps"
#define RLA_NVS_HTTP_RPM "rla_hrpm"
#define RLA_NVS_TOOL_CNT "rla_tcnt"
#define RLA_MAX_PERSISTED_TOOLS 4

// ============================================================
// DATA STRUCTURES
// ============================================================

struct RlaToolSlot {
  char name[24];  // tool name (matches ToolModule name)
  bool active;
  uint32_t max_fps;          // configured max frames/second
  uint32_t burst_capacity;   // token bucket burst capacity
  float tokens;              // current token count (token bucket)
  uint64_t last_refill_us;   // last token refill timestamp (esp_timer_get_time, 64-bit µs)
  uint32_t total_allowed;    // lifetime frames allowed
  uint32_t total_blocked;    // lifetime frames blocked
  uint32_t recent_fps;       // rolling 1s average
  uint32_t recent_count;     // frames in current second window
  uint32_t window_start_us;  // start of current 1s window
};

struct RlaIpSlot {
  char ip[16];
  uint32_t req_count;       // requests in current window
  uint32_t window_start_s;  // start of current window (seconds)
  uint32_t total_blocked;   // lifetime blocked requests from this IP
};

struct RlaGlobalBucket {
  float tokens;
  uint64_t last_refill_us;  // 64-bit µs (esp_timer_get_time); u32 wrapped after ~71 min
  uint32_t max_fps;
  uint32_t total_allowed;
  uint32_t total_blocked;
};

// ============================================================
// STATE
// ============================================================

static RlaToolSlot g_rla_tools[RLA_MAX_TOOL_SLOTS] = {};
static RlaIpSlot g_rla_ips[RLA_MAX_IP_SLOTS] = {};
static RlaGlobalBucket g_rla_global = {.tokens = RLA_GLOBAL_FPS,
                                       .last_refill_us = 0,
                                       .max_fps = RLA_GLOBAL_FPS,
                                       .total_allowed = 0,
                                       .total_blocked = 0};
static uint32_t g_rla_http_rpm = RLA_HTTP_REQ_PM;

#ifndef PHANTOM32_NATIVE_TEST
static SemaphoreHandle_t g_rla_mutex = nullptr;
static inline bool rla_lock() {
  return g_rla_mutex && xSemaphoreTake(g_rla_mutex, pdMS_TO_TICKS(50)) == pdTRUE;
}
static inline void rla_unlock() {
  if (g_rla_mutex)
    xSemaphoreGive(g_rla_mutex);
}
#else
static inline bool rla_lock() {
  return true;
}
static inline void rla_unlock() {}
#endif

// ============================================================
// HELPERS
// ============================================================

static RlaToolSlot *rla_find_tool(const char *name) {
  for (int i = 0; i < RLA_MAX_TOOL_SLOTS; i++) {
    if (g_rla_tools[i].active && strcmp(g_rla_tools[i].name, name) == 0)
      return &g_rla_tools[i];
  }
  return nullptr;
}

static RlaToolSlot *rla_alloc_tool(const char *name) {
  for (int i = 0; i < RLA_MAX_TOOL_SLOTS; i++) {
    if (!g_rla_tools[i].active) {
      RlaToolSlot &s = g_rla_tools[i];
      memset(&s, 0, sizeof(s));
      strncpy(s.name, name, 23);
      s.active = true;
      s.max_fps = RLA_DEFAULT_TX_FPS;
      s.burst_capacity = RLA_DEFAULT_BURST;
      s.tokens = RLA_DEFAULT_TX_FPS;
      s.last_refill_us = esp_timer_get_time();
      return &s;
    }
  }
  return nullptr;
}

static RlaToolSlot *rla_get_or_create(const char *name) {
  RlaToolSlot *s = rla_find_tool(name);
  if (s)
    return s;
  return rla_alloc_tool(name);
}

static void rla_refill_tool(RlaToolSlot *s) {
  uint64_t now_us = esp_timer_get_time();
  float elapsed_s = (float)(now_us - s->last_refill_us) / 1e6f;
  if (elapsed_s <= 0)
    return;
  s->tokens += elapsed_s * s->max_fps;
  if (s->tokens > s->burst_capacity)
    s->tokens = s->burst_capacity;
  s->last_refill_us = now_us;

  // Rolling 1s fps counter
  uint32_t now_us32 = (uint32_t)now_us;
  if ((now_us32 - s->window_start_us) >= 1000000u) {
    s->recent_fps = s->recent_count;
    s->recent_count = 0;
    s->window_start_us = now_us32;
  }
}

static void rla_refill_global() {
  uint64_t now_us = esp_timer_get_time();
  float elapsed_s = (float)(now_us - g_rla_global.last_refill_us) / 1e6f;
  if (elapsed_s <= 0)
    return;
  g_rla_global.tokens += elapsed_s * g_rla_global.max_fps;
  if (g_rla_global.tokens > g_rla_global.max_fps * 2)
    g_rla_global.tokens = g_rla_global.max_fps * 2;
  g_rla_global.last_refill_us = now_us;
}

// ============================================================
// CORE TX RATE CHECK
// ============================================================

// Returns true if the frame is allowed; false if rate-limited.
// Call before every esp_wifi_80211_tx() call.
// Thread-safe: uses a FreeRTOS mutex to protect shared state.
static bool rla_check(const char *tool_name) {
  if (!rla_lock())
    return false;

  // 1. Global token bucket
  rla_refill_global();
  if (g_rla_global.tokens < 1.0f) {
    g_rla_global.total_blocked++;
    rla_unlock();
    return false;
  }

  // 2. Per-tool token bucket
  RlaToolSlot *s = rla_get_or_create(tool_name);
  if (!s) {
    g_rla_global.total_blocked++;
    rla_unlock();
    return false;
  }
  rla_refill_tool(s);
  if (s->tokens < 1.0f) {
    s->total_blocked++;
    g_rla_global.total_blocked++;
    rla_unlock();
    return false;
  }

  // Consume one token from each bucket.
  s->tokens -= 1.0f;
  g_rla_global.tokens -= 1.0f;
  s->total_allowed++;
  s->recent_count++;
  g_rla_global.total_allowed++;
  rla_unlock();
  return true;
}

// ============================================================
// HTTP REQUEST RATE CHECK
// ============================================================

static RlaIpSlot *rla_ip_find_or_add(const char *ip) {
  uint32_t now_s = millis() / 1000;
  for (int i = 0; i < RLA_MAX_IP_SLOTS; i++) {
    if (strcmp(g_rla_ips[i].ip, ip) == 0)
      return &g_rla_ips[i];
  }
  for (int i = 0; i < RLA_MAX_IP_SLOTS; i++) {
    if (!g_rla_ips[i].ip[0]) {
      strncpy(g_rla_ips[i].ip, ip, 15);
      g_rla_ips[i].req_count = 0;
      g_rla_ips[i].window_start_s = now_s;
      return &g_rla_ips[i];
    }
  }
  // Evict the entry with the fewest lifetime blocks (preserves history of abusers).
  uint32_t min_blocked = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < RLA_MAX_IP_SLOTS; i++) {
    if (g_rla_ips[i].total_blocked < min_blocked) {
      min_blocked = g_rla_ips[i].total_blocked;
      idx = i;
    }
  }
  memset(&g_rla_ips[idx], 0, sizeof(RlaIpSlot));
  strncpy(g_rla_ips[idx].ip, ip, 15);
  g_rla_ips[idx].window_start_s = now_s;
  return &g_rla_ips[idx];
}

static bool rla_check_http(const char *ip, uint16_t perMinute = 0) {
  if (!rla_lock())
    return false;
  RlaIpSlot *s = rla_ip_find_or_add(ip);
  if (!s) {
    rla_unlock();
    return false;
  }
  uint32_t now_s = millis() / 1000;
  if ((now_s - s->window_start_s) >= RLA_IP_WINDOW_S) {
    s->req_count = 0;
    s->window_start_s = now_s;
  }
  s->req_count++;
  uint32_t limit = (perMinute > 0) ? perMinute : g_rla_http_rpm;
  if (s->req_count > limit) {
    s->total_blocked++;
    rla_unlock();
    return false;
  }
  rla_unlock();
  return true;
}

// ============================================================
// CONFIGURATION PERSISTENCE
// ============================================================

static bool rla_is_valid_name(const char *name) {
  if (!name || !name[0])
    return false;
  for (const char *p = name; *p; ++p) {
    char c = *p;
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' ||
          c == '_' || c == '-'))
      return false;
  }
  return true;
}

static String rla_json_escape(const char *s) {
  String out;
  for (const char *p = s; *p; ++p) {
    if (*p == '"')
      out += "\\\"";
    else if (*p == '\\')
      out += "\\\\";
    else if ((uint8_t)*p < 0x20)
      out += ' ';
    else
      out += *p;
  }
  return out;
}

static bool rla_parse_uint(const String &s, uint32_t &out) {
  if (s.length() == 0)
    return false;
  char *end = nullptr;
  unsigned long v = strtoul(s.c_str(), &end, 10);
  if (end == s.c_str() || *end != '\0' || v > UINT32_MAX)
    return false;
  out = (uint32_t)v;
  return true;
}

static void rla_load_config() {
  Preferences prefs;
  if (!prefs.begin(RLA_NVS_NS, true))
    return;
  g_rla_global.max_fps = prefs.getUInt(RLA_NVS_GLOBAL_FPS, RLA_GLOBAL_FPS);
  g_rla_global.tokens = g_rla_global.max_fps;
  g_rla_http_rpm = prefs.getUInt(RLA_NVS_HTTP_RPM, RLA_HTTP_REQ_PM);
  uint32_t tcnt = prefs.getUInt(RLA_NVS_TOOL_CNT, 0);
  if (tcnt > RLA_MAX_PERSISTED_TOOLS)
    tcnt = RLA_MAX_PERSISTED_TOOLS;
  for (uint32_t i = 0; i < tcnt; i++) {
    char nk[16], fk[16], bk[16];
    snprintf(nk, sizeof(nk), "rla_tn%u", (unsigned)i);
    snprintf(fk, sizeof(fk), "rla_tf%u", (unsigned)i);
    snprintf(bk, sizeof(bk), "rla_tb%u", (unsigned)i);
    String name = prefs.getString(nk, "");
    if (name.length() == 0)
      continue;
    RlaToolSlot *s = rla_get_or_create(name.c_str());
    if (s) {
      uint32_t fps = prefs.getUInt(fk, RLA_DEFAULT_TX_FPS);
      uint32_t bst = prefs.getUInt(bk, RLA_DEFAULT_BURST);
      s->max_fps = (fps > 0 && fps <= 500) ? fps : RLA_DEFAULT_TX_FPS;
      s->burst_capacity = (bst > 0 && bst <= 1000) ? bst : RLA_DEFAULT_BURST;
      s->tokens = s->burst_capacity;
    }
  }
  prefs.end();
}

static bool rla_save_config() {
  Preferences prefs;
  if (!prefs.begin(RLA_NVS_NS, false))
    return false;
  bool ok = true;
  if (prefs.putUInt(RLA_NVS_GLOBAL_FPS, g_rla_global.max_fps) == 0)
    ok = false;
  if (prefs.putUInt(RLA_NVS_HTTP_RPM, g_rla_http_rpm) == 0)
    ok = false;
  prefs.end();
  return ok;
}

static bool rla_save_tool_config(const char *name, uint32_t max_fps, uint32_t burst) {
  Preferences prefs;
  if (!prefs.begin(RLA_NVS_NS, false))
    return false;
  uint32_t tcnt = prefs.getUInt(RLA_NVS_TOOL_CNT, 0);
  if (tcnt > RLA_MAX_PERSISTED_TOOLS)
    tcnt = RLA_MAX_PERSISTED_TOOLS;
  int slot = -1;
  for (uint32_t i = 0; i < tcnt; i++) {
    char nk[16];
    snprintf(nk, sizeof(nk), "rla_tn%u", (unsigned)i);
    String existing = prefs.getString(nk, "");
    if (existing == name) {
      slot = (int)i;
      break;
    }
  }
  bool new_slot = (slot < 0);
  if (new_slot) {
    if (tcnt >= RLA_MAX_PERSISTED_TOOLS) {
      prefs.end();
      return false;
    }
    slot = (int)tcnt;
  }
  char nk[16], fk[16], bk[16];
  snprintf(nk, sizeof(nk), "rla_tn%u", (unsigned)slot);
  snprintf(fk, sizeof(fk), "rla_tf%u", (unsigned)slot);
  snprintf(bk, sizeof(bk), "rla_tb%u", (unsigned)slot);

  if (prefs.putString(nk, name) == 0) {
    prefs.end();
    return false;
  }
  if (prefs.putUInt(fk, max_fps) == 0) {
    if (new_slot)
      prefs.remove(nk);
    prefs.end();
    return false;
  }
  if (prefs.putUInt(bk, burst) == 0) {
    if (new_slot) {
      prefs.remove(nk);
      prefs.remove(fk);
    }
    prefs.end();
    return false;
  }
  if (new_slot) {
    if (prefs.putUInt(RLA_NVS_TOOL_CNT, tcnt + 1) == 0) {
      prefs.remove(nk);
      prefs.remove(fk);
      prefs.remove(bk);
      prefs.end();
      return false;
    }
  }
  prefs.end();
  return true;
}

// ============================================================
// ROUTE HANDLERS
// ============================================================

static void rla_handle_status() {
  if (!rla_lock()) {
    server.send(503, "application/json", "{\"error\":\"rate limiter busy\"}");
    return;
  }
  String s = "{\"global\":{";
  s += "\"max_fps\":" + String(g_rla_global.max_fps);
  s += ",\"tokens\":" + String((int)g_rla_global.tokens);
  s += ",\"total_allowed\":" + String(g_rla_global.total_allowed);
  s += ",\"total_blocked\":" + String(g_rla_global.total_blocked);
  s += ",\"http_rpm\":" + String(g_rla_http_rpm);
  s += "},\"tools\":[";
  bool first = true;
  for (int i = 0; i < RLA_MAX_TOOL_SLOTS; i++) {
    if (!g_rla_tools[i].active)
      continue;
    if (!first)
      s += ",";
    first = false;
    s += "{\"name\":\"" + rla_json_escape(g_rla_tools[i].name) + "\"";
    s += ",\"max_fps\":" + String(g_rla_tools[i].max_fps);
    s += ",\"burst\":" + String(g_rla_tools[i].burst_capacity);
    s += ",\"tokens\":" + String((int)g_rla_tools[i].tokens);
    s += ",\"fps\":" + String(g_rla_tools[i].recent_fps);
    s += ",\"allowed\":" + String(g_rla_tools[i].total_allowed);
    s += ",\"blocked\":" + String(g_rla_tools[i].total_blocked) + "}";
  }
  s += "]}";
  rla_unlock();
  server.send(200, "application/json", s);
}

static void rla_handle_set_global() {
  if (!rla_lock()) {
    server.send(503, "application/json", "{\"error\":\"rate limiter busy\"}");
    return;
  }
  uint32_t val;
  if (server.hasArg("max_fps")) {
    if (!rla_parse_uint(server.arg("max_fps"), val) || val == 0 || val > 1000) {
      rla_unlock();
      server.send(400, "application/json", "{\"error\":\"max_fps must be 1-1000\"}");
      return;
    }
    g_rla_global.max_fps = val;
  }
  if (server.hasArg("http_rpm")) {
    if (!rla_parse_uint(server.arg("http_rpm"), val) || val == 0 || val > 10000) {
      rla_unlock();
      server.send(400, "application/json", "{\"error\":\"http_rpm must be 1-10000\"}");
      return;
    }
    g_rla_http_rpm = val;
  }
  rla_unlock();
  if (!rla_save_config()) {
    server.send(500, "application/json", "{\"error\":\"NVS write failed\"}");
    return;
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

static void rla_handle_set_tool() {
  if (!server.hasArg("name")) {
    server.send(400, "application/json", "{\"error\":\"name required\"}");
    return;
  }
  String name = server.arg("name");
  if (name.length() == 0 || name.length() > 23 || !rla_is_valid_name(name.c_str())) {
    server.send(400, "application/json", "{\"error\":\"invalid tool name\"}");
    return;
  }
  if (!rla_lock()) {
    server.send(503, "application/json", "{\"error\":\"rate limiter busy\"}");
    return;
  }
  RlaToolSlot *s = rla_get_or_create(name.c_str());
  if (!s) {
    rla_unlock();
    server.send(503, "application/json", "{\"error\":\"table full\"}");
    return;
  }
  uint32_t prev_fps = s->max_fps;
  uint32_t prev_burst = s->burst_capacity;
  uint32_t val;
  if (server.hasArg("max_fps")) {
    if (!rla_parse_uint(server.arg("max_fps"), val) || val == 0 || val > 500) {
      rla_unlock();
      server.send(400, "application/json", "{\"error\":\"max_fps must be 1-500\"}");
      return;
    }
    s->max_fps = val;
  }
  if (server.hasArg("burst")) {
    if (!rla_parse_uint(server.arg("burst"), val) || val == 0 || val > 1000) {
      rla_unlock();
      server.send(400, "application/json", "{\"error\":\"burst must be 1-1000\"}");
      return;
    }
    s->burst_capacity = val;
  }
  uint32_t save_fps = s->max_fps;
  uint32_t save_burst = s->burst_capacity;
  rla_unlock();
  if (!rla_save_tool_config(name.c_str(), save_fps, save_burst)) {
    if (!rla_lock()) {
      server.send(500, "application/json", "{\"error\":\"NVS write failed\"}");
      return;
    }
    s->max_fps = prev_fps;
    s->burst_capacity = prev_burst;
    rla_unlock();
    server.send(500, "application/json", "{\"error\":\"NVS write failed — settings reverted\"}");
    return;
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

static void rla_handle_reset_tool() {
  if (!server.hasArg("name")) {
    server.send(400, "application/json", "{\"error\":\"name required\"}");
    return;
  }
  if (!rla_lock()) {
    server.send(503, "application/json", "{\"error\":\"rate limiter busy\"}");
    return;
  }
  String name = server.arg("name");
  for (int i = 0; i < RLA_MAX_TOOL_SLOTS; i++) {
    if (g_rla_tools[i].active && strcmp(g_rla_tools[i].name, name.c_str()) == 0) {
      g_rla_tools[i].total_allowed = 0;
      g_rla_tools[i].total_blocked = 0;
      g_rla_tools[i].recent_fps = 0;
      g_rla_tools[i].tokens = g_rla_tools[i].burst_capacity;
      rla_unlock();
      server.send(200, "application/json", "{\"ok\":true}");
      return;
    }
  }
  rla_unlock();
  server.send(404, "application/json", "{\"error\":\"tool not found\"}");
}

// ============================================================
// PUBLIC API
// ============================================================

inline void rla_init() {
#ifndef PHANTOM32_NATIVE_TEST
  if (!g_rla_mutex)
    g_rla_mutex = xSemaphoreCreateMutex();
#endif
  rla_load_config();
  g_rla_global.last_refill_us = esp_timer_get_time();
  Serial.printf("[RLA] Rate limiter init. Global max: %u fps, HTTP: %u rpm\n", g_rla_global.max_fps,
                g_rla_http_rpm);
}

inline void rla_routes() {
  server.on("/api/rla/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    rla_handle_status();
  });
  server.on("/api/rla/global", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    if (!am_check_csrf()) {
      server.send(403, "application/json", "{\"error\":\"Invalid or missing CSRF token\"}");
      return;
    }
    rla_handle_set_global();
  });
  server.on("/api/rla/tool", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    if (!am_check_csrf()) {
      server.send(403, "application/json", "{\"error\":\"Invalid or missing CSRF token\"}");
      return;
    }
    rla_handle_set_tool();
  });
  server.on("/api/rla/tool/reset", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    if (!am_check_csrf()) {
      server.send(403, "application/json", "{\"error\":\"Invalid or missing CSRF token\"}");
      return;
    }
    rla_handle_reset_tool();
  });
}

// ============================================================
// SAFE TX WRAPPER
// ============================================================
// Centralized wrapper around esp_wifi_80211_tx that enforces rate
// limiting. All modules should call rla_safe_tx() instead of
// esp_wifi_80211_tx() directly.

#ifndef PHANTOM32_NATIVE_TEST
static inline esp_err_t rla_safe_tx(const char *tool_name, wifi_interface_t ifx, const void *buffer,
                                    int len, bool en_sys_seq) {
  if (!rla_check(tool_name))
    return ESP_FAIL;
  return (esp_wifi_80211_tx)(ifx, buffer, len, en_sys_seq);
}

static inline esp_err_t rla_global_tx(wifi_interface_t ifx, const void *buffer, int len,
                                      bool en_sys_seq) {
  const char *tool = g_active;
  if (tool)
    return rla_safe_tx(tool, ifx, buffer, len, en_sys_seq);
  if (!rla_lock())
    return ESP_FAIL;
  rla_refill_global();
  if (g_rla_global.tokens < 1.0f) {
    g_rla_global.total_blocked++;
    rla_unlock();
    return ESP_FAIL;
  }
  g_rla_global.tokens -= 1.0f;
  g_rla_global.total_allowed++;
  rla_unlock();
  return (esp_wifi_80211_tx)(ifx, buffer, len, en_sys_seq);
}

#define esp_wifi_80211_tx rla_global_tx
#endif
