// test_simulator.cpp — Tests for the Phantom32 Simulator.

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/Simulator.h"

void setUp() {}
void tearDown() {}

// Minimal module for testing.
class SimTestModule : public IModule {
 public:
  SimTestModule(const char *n, bool failInit = false) : name_(n), failInit_(failInit) {}
  bool initialize() override {
    if (failInit_)
      return false;
    setRunning();
    return true;
  }
  void update() override { updateCount_++; }
  void shutdown() override { setStopped(); }
  const char *name() const override { return name_; }
  const char *version() const override { return "1.0"; }
  const char *description() const override { return "Test"; }
  int updateCount() const { return updateCount_; }

 private:
  const char *name_;
  bool failInit_;
  int updateCount_ = 0;
};

// ── registration ─────────────────────────────────────────────────────────────

static void test_register_module() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  TEST_ASSERT_TRUE(sim.registerModule(&m));
  TEST_ASSERT_EQUAL(1, (int)sim.moduleCount());
}

static void test_register_null() {
  Simulator<4> sim;
  TEST_ASSERT_FALSE(sim.registerModule(nullptr));
}

static void test_register_overflow() {
  Simulator<2> sim;
  SimTestModule m1("a"), m2("b"), m3("c");
  sim.registerModule(&m1);
  sim.registerModule(&m2);
  TEST_ASSERT_FALSE(sim.registerModule(&m3));
}

// ── clock ────────────────────────────────────────────────────────────────────

static void test_clock_starts_at_zero() {
  Simulator<4> sim;
  TEST_ASSERT_EQUAL(0, (int)sim.clockMs());
}

static void test_advance_time() {
  Simulator<4> sim;
  sim.advanceTime(1000);
  TEST_ASSERT_EQUAL(1000, (int)sim.clockMs());
  sim.advanceTime(500);
  TEST_ASSERT_EQUAL(1500, (int)sim.clockMs());
}

static void test_reset_clock() {
  Simulator<4> sim;
  sim.advanceTime(5000);
  sim.resetClock();
  TEST_ASSERT_EQUAL(0, (int)sim.clockMs());
}

// ── direct module control ────────────────────────────────────────────────────

static void test_initialize_module() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);
  TEST_ASSERT_TRUE(sim.initializeModule(0));
  TEST_ASSERT_TRUE(m.isRunning());
}

static void test_initialize_out_of_range() {
  Simulator<4> sim;
  TEST_ASSERT_FALSE(sim.initializeModule(0));
}

static void test_shutdown_module() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);
  sim.initializeModule(0);
  sim.shutdownModule(0);
  TEST_ASSERT_TRUE(m.isStopped());
}

static void test_update_module() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);
  sim.initializeModule(0);
  sim.updateModule(0);
  sim.updateModule(0);
  TEST_ASSERT_EQUAL(2, m.updateCount());
}

static void test_module_at() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);
  TEST_ASSERT_EQUAL(&m, sim.moduleAt(0));
  TEST_ASSERT_NULL(sim.moduleAt(1));
}

// ── scenario steps ───────────────────────────────────────────────────────────

static void test_add_step() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);
  SimStep step = {};
  step.action = SimAction::ADVANCE_TIME;
  step.valueMs = 1000;
  TEST_ASSERT_TRUE(sim.addStep(step));
  TEST_ASSERT_EQUAL(1, (int)sim.stepCount());
}

static void test_add_step_overflow() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);
  for (size_t i = 0; i < SIM_MAX_STEPS; ++i) {
    SimStep step = {};
    step.action = SimAction::ADVANCE_TIME;
    step.valueMs = 1;
    sim.addStep(step);
  }
  SimStep extra = {};
  extra.action = SimAction::ADVANCE_TIME;
  TEST_ASSERT_FALSE(sim.addStep(extra));
}

static void test_add_step_invalid_module_index() {
  Simulator<4> sim;
  SimStep step = {};
  step.action = SimAction::INITIALIZE;
  step.moduleIndex = 0;
  TEST_ASSERT_FALSE(sim.addStep(step));
}

// ── run scenarios ────────────────────────────────────────────────────────────

static void test_run_init_and_assert() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);

  SimStep s1 = {};
  s1.action = SimAction::INITIALIZE;
  s1.moduleIndex = 0;
  sim.addStep(s1);

  SimStep s2 = {};
  s2.action = SimAction::ASSERT_RUNNING;
  s2.moduleIndex = 0;
  sim.addStep(s2);

  SimResult r = sim.runAll();
  TEST_ASSERT_TRUE(r.allPassed);
  TEST_ASSERT_EQUAL(2, (int)r.stepsRun);
  TEST_ASSERT_EQUAL(2, (int)r.stepsPassed);
  TEST_ASSERT_EQUAL(0, (int)r.stepsFailed);
}

static void test_run_assert_state() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);

  SimStep s1 = {};
  s1.action = SimAction::ASSERT_STATE;
  s1.moduleIndex = 0;
  s1.expectedState = IModule::State::Uninitialized;
  sim.addStep(s1);

  SimResult r = sim.runAll();
  TEST_ASSERT_TRUE(r.allPassed);
}

static void test_run_failing_assert() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);

  SimStep s1 = {};
  s1.action = SimAction::ASSERT_RUNNING;
  s1.moduleIndex = 0;
  sim.addStep(s1);

  SimResult r = sim.runAll();
  TEST_ASSERT_FALSE(r.allPassed);
  TEST_ASSERT_EQUAL(1, (int)r.stepsFailed);
}

static void test_run_time_advances() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);

  SimStep s1 = {};
  s1.action = SimAction::ADVANCE_TIME;
  s1.valueMs = 5000;
  sim.addStep(s1);

  SimResult r = sim.runAll();
  TEST_ASSERT_EQUAL(5000, (int)r.elapsedMs);
}

static void test_inject_error() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);

  SimStep s1 = {};
  s1.action = SimAction::INJECT_ERROR;
  s1.moduleIndex = 0;
  sim.addStep(s1);

  SimStep s2 = {};
  s2.action = SimAction::ASSERT_STATE;
  s2.moduleIndex = 0;
  s2.expectedState = IModule::State::Error;
  sim.addStep(s2);

  SimResult r = sim.runAll();
  TEST_ASSERT_TRUE(r.allPassed);
}

static void test_full_lifecycle_scenario() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);

  SimStep steps[] = {
      {SimAction::ADVANCE_TIME, 0, 100, {}, {}},     {SimAction::INITIALIZE, 0, 0, {}, {}},
      {SimAction::ASSERT_RUNNING, 0, 0, {}, {}},     {SimAction::UPDATE, 0, 0, {}, {}},
      {SimAction::ADVANCE_TIME, 0, 500, {}, {}},     {SimAction::SHUTDOWN, 0, 0, {}, {}},
      {SimAction::ASSERT_NOT_RUNNING, 0, 0, {}, {}},
  };
  for (auto &s : steps)
    sim.addStep(s);

  SimResult r = sim.runAll();
  TEST_ASSERT_TRUE(r.allPassed);
  TEST_ASSERT_EQUAL(7, (int)r.stepsRun);
  TEST_ASSERT_EQUAL(600, (int)r.elapsedMs);
}

// ── reset ────────────────────────────────────────────────────────────────────

static void test_reset() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);

  SimStep s = {};
  s.action = SimAction::ADVANCE_TIME;
  s.valueMs = 1000;
  sim.addStep(s);
  sim.runAll();
  sim.reset();

  TEST_ASSERT_EQUAL(0, (int)sim.clockMs());
  TEST_ASSERT_EQUAL(0, (int)sim.stepCount());
}

static void test_last_result() {
  Simulator<4> sim;
  SimTestModule m("wifi");
  sim.registerModule(&m);

  SimStep s = {};
  s.action = SimAction::ADVANCE_TIME;
  s.valueMs = 100;
  sim.addStep(s);
  sim.runAll();

  const SimResult &r = sim.lastResult();
  TEST_ASSERT_TRUE(r.allPassed);
  TEST_ASSERT_EQUAL(1, (int)r.stepsRun);
}

static void test_emit_event_with_bus() {
  Simulator<4> sim;
  EventBus bus;
  sim.setEventBus(&bus);
  SimTestModule mod("sensor");
  sim.registerModule(&mod);
  SimStep step = {};
  step.action = SimAction::EMIT_EVENT;
  step.moduleIndex = 0;
  strncpy(step.label, "SENSOR_OK", SIM_NAME_LEN - 1);
  sim.addStep(step);
  SimResult r = sim.runAll();
  TEST_ASSERT_TRUE(r.allPassed);
  TEST_ASSERT_EQUAL(1, (int)bus.eventCount());
  const Event *e = bus.eventAt(0);
  TEST_ASSERT_NOT_NULL(e);
  TEST_ASSERT_EQUAL_STRING("sensor", e->subsystem);
  TEST_ASSERT_EQUAL_STRING("SENSOR_OK", e->code);
}

static void test_emit_event_no_bus() {
  Simulator<4> sim;
  SimTestModule mod("sensor");
  sim.registerModule(&mod);
  SimStep step = {};
  step.action = SimAction::EMIT_EVENT;
  step.moduleIndex = 0;
  strncpy(step.label, "SENSOR_OK", SIM_NAME_LEN - 1);
  sim.addStep(step);
  SimResult r = sim.runAll();
  TEST_ASSERT_TRUE(r.allPassed);
  TEST_ASSERT_EQUAL(1, (int)r.stepsRun);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_register_module);
  RUN_TEST(test_register_null);
  RUN_TEST(test_register_overflow);
  RUN_TEST(test_clock_starts_at_zero);
  RUN_TEST(test_advance_time);
  RUN_TEST(test_reset_clock);
  RUN_TEST(test_initialize_module);
  RUN_TEST(test_initialize_out_of_range);
  RUN_TEST(test_shutdown_module);
  RUN_TEST(test_update_module);
  RUN_TEST(test_module_at);
  RUN_TEST(test_add_step);
  RUN_TEST(test_add_step_overflow);
  RUN_TEST(test_add_step_invalid_module_index);
  RUN_TEST(test_run_init_and_assert);
  RUN_TEST(test_run_assert_state);
  RUN_TEST(test_run_failing_assert);
  RUN_TEST(test_run_time_advances);
  RUN_TEST(test_inject_error);
  RUN_TEST(test_full_lifecycle_scenario);
  RUN_TEST(test_reset);
  RUN_TEST(test_last_result);
  RUN_TEST(test_emit_event_with_bus);
  RUN_TEST(test_emit_event_no_bus);
  return UNITY_END();
}
