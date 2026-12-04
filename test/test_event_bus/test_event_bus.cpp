// test_event_bus.cpp — Tests for EventBus.

#include "unity.h"
#include "core/EventBus.h"

void setUp() {}
void tearDown() {}

// ── emit ──────────────────────────────────────────────────────────────────────

static void test_emit_single_event() {
  EventBus bus;
  uint32_t seq = bus.emit("wifi", EventSeverity::INFO, "CONN_OK", "connected", 1000);
  TEST_ASSERT_TRUE(seq > 0);
  TEST_ASSERT_EQUAL(1, (int)bus.eventCount());
}

static void test_emit_null_subsystem_returns_zero() {
  EventBus bus;
  TEST_ASSERT_EQUAL(0, (int)bus.emit(nullptr, EventSeverity::INFO, "X", "d", 0));
}

static void test_emit_null_code_returns_zero() {
  EventBus bus;
  TEST_ASSERT_EQUAL(0, (int)bus.emit("wifi", EventSeverity::INFO, nullptr, "d", 0));
}

static void test_emit_null_detail_ok() {
  EventBus bus;
  uint32_t seq = bus.emit("wifi", EventSeverity::INFO, "X", nullptr, 0);
  TEST_ASSERT_TRUE(seq > 0);
}

static void test_sequence_ids_increment() {
  EventBus bus;
  uint32_t s1 = bus.emit("wifi", EventSeverity::INFO, "A", "d1", 0);
  uint32_t s2 = bus.emit("ble", EventSeverity::WARNING, "B", "d2", 100);
  TEST_ASSERT_EQUAL(s1 + 1, s2);
}

// ── severity counters ─────────────────────────────────────────────────────────

static void test_error_counter() {
  EventBus bus;
  bus.emit("wifi", EventSeverity::ERROR, "ERR", "fail", 0);
  bus.emit("wifi", EventSeverity::ERROR, "ERR", "fail2", 100);
  TEST_ASSERT_EQUAL(2, (int)bus.errorCount());
}

static void test_critical_counter() {
  EventBus bus;
  bus.emit("sys", EventSeverity::CRITICAL, "OOM", "out of mem", 0);
  TEST_ASSERT_EQUAL(1, (int)bus.criticalCount());
}

static void test_warning_counter() {
  EventBus bus;
  bus.emit("ble", EventSeverity::WARNING, "W", "w", 0);
  TEST_ASSERT_EQUAL(1, (int)bus.warningCount());
}

static void test_info_debug_not_counted() {
  EventBus bus;
  bus.emit("wifi", EventSeverity::INFO, "I", "i", 0);
  bus.emit("wifi", EventSeverity::DEBUG, "D", "d", 0);
  TEST_ASSERT_EQUAL(0, (int)bus.errorCount());
  TEST_ASSERT_EQUAL(0, (int)bus.criticalCount());
  TEST_ASSERT_EQUAL(0, (int)bus.warningCount());
}

// ── ring buffer ───────────────────────────────────────────────────────────────

static void test_ring_wraps() {
  EventBus bus;
  for (size_t i = 0; i < EB_RING_SIZE + 10; ++i)
    bus.emit("sys", EventSeverity::INFO, "X", "d", i * 100);
  TEST_ASSERT_EQUAL(EB_RING_SIZE, (int)bus.eventCount());
}

static void test_event_at_valid() {
  EventBus bus;
  bus.emit("wifi", EventSeverity::INFO, "HELLO", "world", 1234);
  const Event *e = bus.eventAt(0);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL_STRING("wifi", e->subsystem);
  TEST_ASSERT_EQUAL_STRING("HELLO", e->code);
  TEST_ASSERT_EQUAL_STRING("world", e->detail);
  TEST_ASSERT_EQUAL(1234, (int)e->timestampMs);
  TEST_ASSERT_TRUE(e->valid);
}

static void test_event_at_out_of_range() {
  EventBus bus;
  TEST_ASSERT_NULL(bus.eventAt(0));
}

// ── listeners ─────────────────────────────────────────────────────────────────

static int g_listener_count;
static EventSeverity g_last_severity;
static char g_last_code[EB_CODE_LEN];

static void testListener(const Event &evt, void *ctx) {
  ++g_listener_count;
  g_last_severity = evt.severity;
  strncpy(g_last_code, evt.code, EB_CODE_LEN - 1);
  (void)ctx;
}

static void test_listener_receives_events() {
  g_listener_count = 0;
  EventBus bus;
  bus.addListener(testListener);
  bus.emit("wifi", EventSeverity::INFO, "CONN", "ok", 0);
  TEST_ASSERT_EQUAL(1, g_listener_count);
  TEST_ASSERT_EQUAL_STRING("CONN", g_last_code);
}

static void test_listener_severity_filter() {
  g_listener_count = 0;
  EventBus bus;
  bus.addListener(testListener, nullptr, nullptr, EventSeverity::ERROR);
  bus.emit("wifi", EventSeverity::INFO, "A", "a", 0);
  TEST_ASSERT_EQUAL(0, g_listener_count);
  bus.emit("wifi", EventSeverity::ERROR, "B", "b", 100);
  TEST_ASSERT_EQUAL(1, g_listener_count);
}

static void test_listener_subsystem_filter() {
  g_listener_count = 0;
  EventBus bus;
  bus.addListener(testListener, nullptr, "ble");
  bus.emit("wifi", EventSeverity::INFO, "A", "a", 0);
  TEST_ASSERT_EQUAL(0, g_listener_count);
  bus.emit("ble", EventSeverity::INFO, "B", "b", 100);
  TEST_ASSERT_EQUAL(1, g_listener_count);
}

static void test_null_listener_rejected() {
  EventBus bus;
  TEST_ASSERT_FALSE(bus.addListener(nullptr));
}

static void test_max_listeners() {
  EventBus bus;
  for (size_t i = 0; i < EB_MAX_LISTENERS; ++i)
    TEST_ASSERT_TRUE(bus.addListener(testListener));
  TEST_ASSERT_FALSE(bus.addListener(testListener));
}

// ── replay ────────────────────────────────────────────────────────────────────

static void test_replay_all() {
  g_listener_count = 0;
  EventBus bus;
  bus.addListener(testListener);
  bus.emit("wifi", EventSeverity::INFO, "A", "a", 0);
  bus.emit("ble", EventSeverity::WARNING, "B", "b", 100);
  g_listener_count = 0;
  size_t replayed = bus.replay();
  TEST_ASSERT_EQUAL(2, (int)replayed);
  TEST_ASSERT_EQUAL(2, g_listener_count);
}

static void test_replay_filtered_by_subsystem() {
  g_listener_count = 0;
  EventBus bus;
  bus.addListener(testListener);
  bus.emit("wifi", EventSeverity::INFO, "A", "a", 0);
  bus.emit("ble", EventSeverity::INFO, "B", "b", 100);
  g_listener_count = 0;
  size_t replayed = bus.replay("ble");
  TEST_ASSERT_EQUAL(1, (int)replayed);
}

static void test_replay_filtered_by_severity() {
  g_listener_count = 0;
  EventBus bus;
  bus.addListener(testListener);
  bus.emit("wifi", EventSeverity::DEBUG, "A", "a", 0);
  bus.emit("wifi", EventSeverity::ERROR, "B", "b", 100);
  g_listener_count = 0;
  size_t replayed = bus.replay(nullptr, EventSeverity::ERROR);
  TEST_ASSERT_EQUAL(1, (int)replayed);
}

// ── countEvents ───────────────────────────────────────────────────────────────

static void test_count_events_all() {
  EventBus bus;
  bus.emit("wifi", EventSeverity::INFO, "A", "a", 0);
  bus.emit("ble", EventSeverity::WARNING, "B", "b", 100);
  TEST_ASSERT_EQUAL(2, (int)bus.countEvents());
}

static void test_count_events_by_subsystem() {
  EventBus bus;
  bus.emit("wifi", EventSeverity::INFO, "A", "a", 0);
  bus.emit("ble", EventSeverity::INFO, "B", "b", 0);
  bus.emit("wifi", EventSeverity::ERROR, "C", "c", 0);
  TEST_ASSERT_EQUAL(2, (int)bus.countEvents("wifi"));
}

static void test_count_events_by_severity() {
  EventBus bus;
  bus.emit("wifi", EventSeverity::DEBUG, "A", "a", 0);
  bus.emit("wifi", EventSeverity::ERROR, "B", "b", 0);
  bus.emit("wifi", EventSeverity::CRITICAL, "C", "c", 0);
  TEST_ASSERT_EQUAL(2, (int)bus.countEvents(nullptr, EventSeverity::ERROR));
}

// ── JSON export ───────────────────────────────────────────────────────────────

static void test_export_json_basic() {
  EventBus bus;
  bus.emit("wifi", EventSeverity::INFO, "CONN", "ok", 1000);
  char buf[512];
  size_t len = bus.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"events\":["));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"sub\":\"wifi\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"code\":\"CONN\""));
}

static void test_export_json_null_buffer() {
  EventBus bus;
  TEST_ASSERT_EQUAL(0, (int)bus.exportJson(nullptr, 100));
}

static void test_export_json_tiny_buffer() {
  EventBus bus;
  char buf[4];
  TEST_ASSERT_EQUAL(0, (int)bus.exportJson(buf, sizeof(buf)));
}

// ── clear ─────────────────────────────────────────────────────────────────────

static void test_clear_resets_all() {
  EventBus bus;
  bus.emit("wifi", EventSeverity::ERROR, "E", "e", 0);
  bus.emit("wifi", EventSeverity::CRITICAL, "C", "c", 0);
  bus.emit("wifi", EventSeverity::WARNING, "W", "w", 0);
  bus.clear();
  TEST_ASSERT_EQUAL(0, (int)bus.eventCount());
  TEST_ASSERT_EQUAL(0, (int)bus.errorCount());
  TEST_ASSERT_EQUAL(0, (int)bus.criticalCount());
  TEST_ASSERT_EQUAL(0, (int)bus.warningCount());
}

// ── JSON escaping ────────────────────────────────────────────────────────────

static void test_json_escape_quotes() {
  char buf[64];
  jsonEscapeInto(buf, sizeof(buf), "say \"hello\"");
  TEST_ASSERT_EQUAL_STRING("say \\\"hello\\\"", buf);
}

static void test_json_escape_backslash() {
  char buf[64];
  jsonEscapeInto(buf, sizeof(buf), "path\\to\\file");
  TEST_ASSERT_EQUAL_STRING("path\\\\to\\\\file", buf);
}

static void test_json_escape_control_chars() {
  char buf[64];
  jsonEscapeInto(buf, sizeof(buf), "line1\nline2\ttab");
  TEST_ASSERT_EQUAL_STRING("line1\\nline2\\ttab", buf);
}

static void test_export_json_escapes_detail() {
  EventBus bus;
  bus.emit("test", EventSeverity::INFO, "CODE", "has \"quotes\" inside", 100);
  char buf[512];
  size_t len = bus.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "has \\\"quotes\\\" inside"));
  TEST_ASSERT_NULL(strstr(buf, "has \"quotes\" inside"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_emit_single_event);
  RUN_TEST(test_emit_null_subsystem_returns_zero);
  RUN_TEST(test_emit_null_code_returns_zero);
  RUN_TEST(test_emit_null_detail_ok);
  RUN_TEST(test_sequence_ids_increment);
  RUN_TEST(test_error_counter);
  RUN_TEST(test_critical_counter);
  RUN_TEST(test_warning_counter);
  RUN_TEST(test_info_debug_not_counted);
  RUN_TEST(test_ring_wraps);
  RUN_TEST(test_event_at_valid);
  RUN_TEST(test_event_at_out_of_range);
  RUN_TEST(test_listener_receives_events);
  RUN_TEST(test_listener_severity_filter);
  RUN_TEST(test_listener_subsystem_filter);
  RUN_TEST(test_null_listener_rejected);
  RUN_TEST(test_max_listeners);
  RUN_TEST(test_replay_all);
  RUN_TEST(test_replay_filtered_by_subsystem);
  RUN_TEST(test_replay_filtered_by_severity);
  RUN_TEST(test_count_events_all);
  RUN_TEST(test_count_events_by_subsystem);
  RUN_TEST(test_count_events_by_severity);
  RUN_TEST(test_export_json_basic);
  RUN_TEST(test_export_json_null_buffer);
  RUN_TEST(test_export_json_tiny_buffer);
  RUN_TEST(test_clear_resets_all);
  RUN_TEST(test_json_escape_quotes);
  RUN_TEST(test_json_escape_backslash);
  RUN_TEST(test_json_escape_control_chars);
  RUN_TEST(test_export_json_escapes_detail);
  return UNITY_END();
}
