// test_event_integration.cpp — Tests for EventIntegration.

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/EventIntegration.h"

void setUp() {}
void tearDown() {}

// Minimal IModule for testing.
class FakeModule : public IModule {
 public:
  FakeModule(const char *n) { name_ = n; }
  bool initialize() override {
    setRunning();
    return true;
  }
  void update() override {}
  void shutdown() override { setStopped(); }
  const char *name() const override { return name_; }
  const char *version() const override { return "1.0.0"; }
  const char *description() const override { return "Fake module"; }

 private:
  const char *name_;
};

// ── tracking ─────────────────────────────────────────────────────────────────

static void test_track_module() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  TEST_ASSERT_TRUE(ei.trackModule("wifi", &mod));
  TEST_ASSERT_EQUAL(1, (int)ei.trackedCount());
}

static void test_track_null_name() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  TEST_ASSERT_FALSE(ei.trackModule(nullptr, &mod));
}

static void test_track_null_module() {
  EventBus bus;
  EventIntegration ei(bus);
  TEST_ASSERT_FALSE(ei.trackModule("wifi", nullptr));
}

static void test_track_duplicate_name() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule m1("wifi");
  FakeModule m2("wifi");
  ei.trackModule("wifi", &m1);
  TEST_ASSERT_FALSE(ei.trackModule("wifi", &m2));
}

static void test_track_max_modules() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule modules[EI_MAX_MODULES] = {
      FakeModule("m0"),  FakeModule("m1"),  FakeModule("m2"),  FakeModule("m3"),
      FakeModule("m4"),  FakeModule("m5"),  FakeModule("m6"),  FakeModule("m7"),
      FakeModule("m8"),  FakeModule("m9"),  FakeModule("m10"), FakeModule("m11"),
      FakeModule("m12"), FakeModule("m13"), FakeModule("m14"), FakeModule("m15"),
  };
  char names[EI_MAX_MODULES][8];
  for (size_t i = 0; i < EI_MAX_MODULES; ++i) {
    snprintf(names[i], sizeof(names[i]), "m%zu", i);
    TEST_ASSERT_TRUE(ei.trackModule(names[i], &modules[i]));
  }
  FakeModule extra("extra");
  TEST_ASSERT_FALSE(ei.trackModule("extra", &extra));
}

// ── state transitions ────────────────────────────────────────────────────────

static void test_poll_detects_transition() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  ei.trackModule("wifi", &mod);

  mod.beginInitializing();
  ei.poll(1000);
  TEST_ASSERT_EQUAL(1, (int)bus.eventCount());
}

static void test_poll_no_transition_no_event() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  ei.trackModule("wifi", &mod);
  ei.poll(1000);
  TEST_ASSERT_EQUAL(0, (int)bus.eventCount());
}

static void test_transition_count() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  ei.trackModule("wifi", &mod);

  mod.beginInitializing();
  ei.poll(1000);
  mod.initialize();
  ei.poll(2000);
  TEST_ASSERT_EQUAL(2, (int)ei.totalTransitions());
}

static void test_error_transition_severity() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  ei.trackModule("wifi", &mod);

  mod.markError();
  ei.poll(1000);
  TEST_ASSERT_EQUAL(1, (int)bus.eventCount());
  const Event *e = bus.eventAt(0);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL(EventSeverity::WARNING, e->severity);
}

static void test_failed_transition_severity() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  ei.trackModule("wifi", &mod);

  mod.markError();
  ei.poll(1000);
  mod.markFailed();
  ei.poll(2000);
  const Event *e = bus.eventAt(1);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL(EventSeverity::ERROR, e->severity);
}

// ── health checks ────────────────────────────────────────────────────────────

static void test_emit_health_check() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  mod.beginInitializing();
  mod.initialize();
  ei.trackModule("wifi", &mod);
  ei.emitHealthCheck(1000);
  TEST_ASSERT_EQUAL(1, (int)bus.eventCount());
}

// ── custom events ────────────────────────────────────────────────────────────

static void test_emit_custom() {
  EventBus bus;
  EventIntegration ei(bus);
  ei.emitCustom(EventSeverity::INFO, "system", "boot complete", 1000);
  TEST_ASSERT_EQUAL(1, (int)bus.eventCount());
}

static void test_emit_resource_pressure() {
  EventBus bus;
  EventIntegration ei(bus);
  ei.emitResourcePressure("memory", "heap low: 8KB free", 1000);
  TEST_ASSERT_EQUAL(1, (int)bus.eventCount());
  const Event *e = bus.eventAt(0);
  TEST_ASSERT_EQUAL(EventSeverity::WARNING, e->severity);
}

// ── replay ───────────────────────────────────────────────────────────────────

static void test_replay_by_module() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule m1("wifi");
  FakeModule m2("ble");
  ei.trackModule("wifi", &m1);
  ei.trackModule("ble", &m2);

  m1.beginInitializing();
  ei.poll(1000);
  m2.beginInitializing();
  ei.poll(2000);
  m1.initialize();
  ei.poll(3000);

  Event out[8];
  size_t n = ei.replayByModule("wifi", out, 8);
  TEST_ASSERT_EQUAL(2, (int)n);
}

static void test_replay_by_severity() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  ei.trackModule("wifi", &mod);

  mod.beginInitializing();
  ei.poll(1000);
  mod.initialize();
  ei.poll(2000);
  mod.markError();
  ei.poll(3000);

  Event out[8];
  size_t n = ei.replayBySeverity(EventSeverity::WARNING, out, 8);
  TEST_ASSERT_EQUAL(1, (int)n);
}

// ── snapshot ─────────────────────────────────────────────────────────────────

static void test_snapshot() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  ei.trackModule("wifi", &mod);
  mod.beginInitializing();
  ei.poll(1000);
  const ModuleSnapshot *s = ei.snapshot(0);
  TEST_ASSERT_NOT_NULL(s);
  TEST_ASSERT_EQUAL_STRING("wifi", s->name);
  TEST_ASSERT_EQUAL(1, (int)s->transitionCount);
}

static void test_snapshot_out_of_range() {
  EventBus bus;
  EventIntegration ei(bus);
  TEST_ASSERT_NULL(ei.snapshot(0));
}

// ── timeline export ──────────────────────────────────────────────────────────

static void test_export_timeline() {
  EventBus bus;
  EventIntegration ei(bus);
  FakeModule mod("wifi");
  ei.trackModule("wifi", &mod);
  mod.beginInitializing();
  ei.poll(1000);

  char buf[512];
  size_t len = ei.exportTimeline(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"wifi\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"totalEvents\":"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_track_module);
  RUN_TEST(test_track_null_name);
  RUN_TEST(test_track_null_module);
  RUN_TEST(test_track_duplicate_name);
  RUN_TEST(test_track_max_modules);
  RUN_TEST(test_poll_detects_transition);
  RUN_TEST(test_poll_no_transition_no_event);
  RUN_TEST(test_transition_count);
  RUN_TEST(test_error_transition_severity);
  RUN_TEST(test_failed_transition_severity);
  RUN_TEST(test_emit_health_check);
  RUN_TEST(test_emit_custom);
  RUN_TEST(test_emit_resource_pressure);
  RUN_TEST(test_replay_by_module);
  RUN_TEST(test_replay_by_severity);
  RUN_TEST(test_snapshot);
  RUN_TEST(test_snapshot_out_of_range);
  RUN_TEST(test_export_timeline);
  return UNITY_END();
}
