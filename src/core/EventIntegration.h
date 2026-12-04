#pragma once
#include "EventBus.h"
#include "IModule.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// EventIntegration — connects the EventBus to module lifecycle.
//
// Automatically emits structured events when modules change state,
// providing a complete audit trail of system behavior.  The integration
// layer is a thin adapter: it reads state from modules and writes
// events to the bus.
//
// Features
//   - State-change events on every module transition
//   - Periodic health-check events
//   - Resource pressure events
//   - Filtered replay by module or severity
//   - System timeline export (JSON)

static constexpr size_t EI_MAX_MODULES = 16;
static constexpr size_t EI_NAME_LEN = 24;

struct ModuleSnapshot {
  char name[EI_NAME_LEN];
  IModule::State lastState;
  uint32_t transitionCount;
  uint32_t lastTransitionMs;
  bool tracked;
};

class EventIntegration {
 public:
  explicit EventIntegration(EventBus &bus) : bus_(bus) {}

  bool trackModule(const char *name, IModule *mod) {
    if (!name || !mod || trackedCount_ >= EI_MAX_MODULES)
      return false;
    for (size_t i = 0; i < trackedCount_; ++i)
      if (strncmp(snapshots_[i].name, name, EI_NAME_LEN - 1) == 0)
        return false;
    ModuleSnapshot &s = snapshots_[trackedCount_];
    memset(&s, 0, sizeof(s));
    strncpy(s.name, name, EI_NAME_LEN - 1);
    s.lastState = mod->state();
    s.tracked = true;
    modules_[trackedCount_] = mod;
    ++trackedCount_;
    return true;
  }

  void poll(uint32_t nowMs) {
    for (size_t i = 0; i < trackedCount_; ++i) {
      if (!snapshots_[i].tracked)
        continue;
      IModule::State current = modules_[i]->state();
      if (current != snapshots_[i].lastState) {
        emitTransition(snapshots_[i].name, snapshots_[i].lastState, current, nowMs);
        snapshots_[i].lastState = current;
        ++snapshots_[i].transitionCount;
        snapshots_[i].lastTransitionMs = nowMs;
      }
    }
  }

  void emitHealthCheck(uint32_t nowMs) {
    for (size_t i = 0; i < trackedCount_; ++i) {
      if (!snapshots_[i].tracked)
        continue;
      bool healthy = modules_[i]->healthCheck();
      EventSeverity sev = healthy ? EventSeverity::INFO : EventSeverity::WARNING;
      bus_.emit(snapshots_[i].name, sev, "HEALTH_CHECK", healthy ? "healthy" : "unhealthy", nowMs);
    }
  }

  void emitCustom(EventSeverity sev, const char *subsystem, const char *message, uint32_t nowMs) {
    bus_.emit(subsystem, sev, "CUSTOM", message, nowMs);
  }

  void emitResourcePressure(const char *subsystem, const char *detail, uint32_t nowMs) {
    bus_.emit(subsystem, EventSeverity::WARNING, "RESOURCE_PRESSURE", detail, nowMs);
  }

  size_t trackedCount() const { return trackedCount_; }

  const ModuleSnapshot *snapshot(size_t i) const {
    return (i < trackedCount_) ? &snapshots_[i] : nullptr;
  }

  uint32_t totalTransitions() const {
    uint32_t t = 0;
    for (size_t i = 0; i < trackedCount_; ++i)
      t += snapshots_[i].transitionCount;
    return t;
  }

  size_t replayByModule(const char *name, Event *out, size_t maxOut) const {
    if (!name || !out)
      return 0;
    size_t n = 0;
    size_t total = bus_.eventCount();
    for (size_t i = 0; i < total && n < maxOut; ++i) {
      const Event *e = bus_.eventAt(i);
      if (e && strncmp(e->subsystem, name, 15) == 0)
        out[n++] = *e;
    }
    return n;
  }

  size_t replayBySeverity(EventSeverity minSev, Event *out, size_t maxOut) const {
    if (!out)
      return 0;
    size_t n = 0;
    size_t total = bus_.eventCount();
    for (size_t i = 0; i < total && n < maxOut; ++i) {
      const Event *e = bus_.eventAt(i);
      if (e && static_cast<uint8_t>(e->severity) >= static_cast<uint8_t>(minSev))
        out[n++] = *e;
    }
    return n;
  }

  size_t exportTimeline(char *buf, size_t bufLen) const {
    if (!buf || bufLen < 16)
      return 0;
    size_t pos = 0;
    auto append = [&](const char *s) {
      while (*s && pos + 1 < bufLen)
        buf[pos++] = *s++;
    };
    append("{\"modules\":[");
    bool first = true;
    for (size_t i = 0; i < trackedCount_; ++i) {
      if (!snapshots_[i].tracked)
        continue;
      if (!first)
        append(",");
      first = false;
      char tmp[128];
      snprintf(tmp, sizeof(tmp), "{\"name\":\"%s\",\"state\":%u,\"transitions\":%u}",
               snapshots_[i].name, (unsigned)snapshots_[i].lastState,
               snapshots_[i].transitionCount);
      append(tmp);
    }
    append("],\"totalEvents\":");
    char te[16];
    snprintf(te, sizeof(te), "%zu", bus_.eventCount());
    append(te);
    append("}");
    buf[pos] = '\0';
    return pos;
  }

 private:
  static const char *stateName(IModule::State s) {
    switch (s) {
      case IModule::State::Uninitialized:
        return "Uninitialized";
      case IModule::State::Initializing:
        return "Initializing";
      case IModule::State::Running:
        return "Running";
      case IModule::State::Stopping:
        return "Stopping";
      case IModule::State::Stopped:
        return "Stopped";
      case IModule::State::Error:
        return "Error";
      case IModule::State::Failed:
        return "Failed";
    }
    return "Unknown";
  }

  void emitTransition(const char *name, IModule::State from, IModule::State to, uint32_t nowMs) {
    EventSeverity sev = EventSeverity::INFO;
    if (to == IModule::State::Error)
      sev = EventSeverity::WARNING;
    if (to == IModule::State::Failed)
      sev = EventSeverity::ERROR;

    char detail[EB_DETAIL_LEN];
    snprintf(detail, sizeof(detail), "%s -> %s", stateName(from), stateName(to));
    bus_.emit(name, sev, "STATE_CHANGE", detail, nowMs);
  }

  EventBus &bus_;
  IModule *modules_[EI_MAX_MODULES] = {};
  ModuleSnapshot snapshots_[EI_MAX_MODULES] = {};
  size_t trackedCount_ = 0;
};
