#pragma once
#include "EventBus.h"
#include "IModule.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Simulator — host-side module simulation framework.
//
// Provides a virtual clock, scenario runner, and module sandbox for
// testing module behavior without real hardware.  Scenarios are
// step sequences that inject events, advance time, and assert state.
//
// Usage
//   Simulator<4> sim;
//   sim.registerModule(&myModule);
//   sim.addStep({.action = SimAction::ADVANCE_TIME, .valueMs = 1000});
//   sim.addStep({.action = SimAction::ASSERT_STATE, .expectedState = IModule::State::Running});
//   sim.runAll();

static constexpr size_t SIM_MAX_MODULES = 8;
static constexpr size_t SIM_MAX_STEPS = 32;
static constexpr size_t SIM_NAME_LEN = 24;

enum class SimAction : uint8_t {
  ADVANCE_TIME,
  INITIALIZE,
  SHUTDOWN,
  UPDATE,
  ASSERT_STATE,
  ASSERT_RUNNING,
  ASSERT_NOT_RUNNING,
  INJECT_ERROR,
  HEALTH_CHECK,
  EMIT_EVENT,
};

struct SimStep {
  SimAction action;
  size_t moduleIndex;
  uint32_t valueMs;
  IModule::State expectedState;
  char label[SIM_NAME_LEN];
};

struct SimResult {
  size_t stepsRun;
  size_t stepsPassed;
  size_t stepsFailed;
  uint32_t elapsedMs;
  bool allPassed;
};

template <size_t N>
class Simulator {
 public:
  void setEventBus(EventBus *bus) { bus_ = bus; }

  bool registerModule(IModule *m) {
    if (!m || moduleCount_ >= N)
      return false;
    modules_[moduleCount_++] = m;
    return true;
  }

  bool addStep(const SimStep &step) {
    if (stepCount_ >= SIM_MAX_STEPS)
      return false;
    if (step.moduleIndex >= moduleCount_ && step.action != SimAction::ADVANCE_TIME)
      return false;
    steps_[stepCount_++] = step;
    return true;
  }

  SimResult runAll() {
    SimResult r = {};
    for (size_t i = 0; i < stepCount_; ++i) {
      bool ok = executeStep(steps_[i]);
      ++r.stepsRun;
      if (ok)
        ++r.stepsPassed;
      else
        ++r.stepsFailed;
    }
    r.elapsedMs = clockMs_;
    r.allPassed = (r.stepsFailed == 0);
    lastResult_ = r;
    return r;
  }

  void reset() {
    clockMs_ = 0;
    stepCount_ = 0;
    lastResult_ = {};
  }

  void resetClock() { clockMs_ = 0; }

  uint32_t clockMs() const { return clockMs_; }
  size_t moduleCount() const { return moduleCount_; }
  size_t stepCount() const { return stepCount_; }
  const SimResult &lastResult() const { return lastResult_; }

  IModule *moduleAt(size_t i) { return (i < moduleCount_) ? modules_[i] : nullptr; }

  void advanceTime(uint32_t ms) { clockMs_ += ms; }

  bool initializeModule(size_t idx) {
    if (idx >= moduleCount_)
      return false;
    modules_[idx]->beginInitializing();
    return modules_[idx]->initialize();
  }

  void shutdownModule(size_t idx) {
    if (idx >= moduleCount_)
      return;
    if (modules_[idx]->isRunning()) {
      modules_[idx]->beginStopping();
      modules_[idx]->shutdown();
    }
  }

  void updateModule(size_t idx) {
    if (idx < moduleCount_ && modules_[idx]->isRunning())
      modules_[idx]->update();
  }

 private:
  bool executeStep(const SimStep &step) {
    switch (step.action) {
      case SimAction::ADVANCE_TIME:
        clockMs_ += step.valueMs;
        return true;
      case SimAction::INITIALIZE:
        return initializeModule(step.moduleIndex);
      case SimAction::SHUTDOWN:
        shutdownModule(step.moduleIndex);
        return true;
      case SimAction::UPDATE:
        updateModule(step.moduleIndex);
        return true;
      case SimAction::ASSERT_STATE:
        return modules_[step.moduleIndex]->state() == step.expectedState;
      case SimAction::ASSERT_RUNNING:
        return modules_[step.moduleIndex]->isRunning();
      case SimAction::ASSERT_NOT_RUNNING:
        return !modules_[step.moduleIndex]->isRunning();
      case SimAction::INJECT_ERROR:
        modules_[step.moduleIndex]->markError();
        return true;
      case SimAction::HEALTH_CHECK:
        return modules_[step.moduleIndex]->healthCheck();
      case SimAction::EMIT_EVENT:
        if (bus_) {
          const char *code = step.label[0] ? step.label : "SIM_EVENT";
          const char *sub =
              (step.moduleIndex < moduleCount_) ? modules_[step.moduleIndex]->name() : "simulator";
          bus_->emit(sub, EventSeverity::INFO, code, "", clockMs_);
        }
        return true;
    }
    return false;
  }

  EventBus *bus_ = nullptr;
  IModule *modules_[N] = {};
  size_t moduleCount_ = 0;
  SimStep steps_[SIM_MAX_STEPS] = {};
  size_t stepCount_ = 0;
  uint32_t clockMs_ = 0;
  SimResult lastResult_ = {};
};
