#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// WatchdogManager — per-subsystem software watchdog with stall detection.
//
// Each registered subsystem must call feed() within its timeout period.
// If a subsystem stalls, the manager records the event and optionally
// invokes a recovery callback.  On real hardware, also feeds the ESP32
// task watchdog to prevent hard resets.

static constexpr size_t WDM_MAX_SUBSYSTEMS = 16;

enum class WatchdogState : uint8_t { OK, WARNING, STALLED, RECOVERED };

struct WatchdogEntry {
  char name[32];
  uint32_t timeoutMs;
  uint64_t lastFeedMs;
  uint64_t stallDetectedMs;
  WatchdogState state;
  uint32_t stallCount;
  bool valid;
};

using WatchdogRecoveryCb = void (*)(const char *name, void *ctx);

struct WatchdogCallback {
  char name[32];
  WatchdogRecoveryCb fn;
  void *ctx;
  bool valid;
};

class WatchdogManager {
 public:
  bool registerSubsystem(const char *name, uint32_t timeoutMs) {
    if (!name || !name[0] || timeoutMs == 0)
      return false;
    // Update timeout if already registered
    for (size_t i = 0; i < count_; ++i) {
      if (strncmp(entries_[i].name, name, 31) == 0) {
        entries_[i].timeoutMs = timeoutMs;
        return true;
      }
    }
    if (count_ >= WDM_MAX_SUBSYSTEMS)
      return false;
    WatchdogEntry &e = entries_[count_++];
    memset(&e, 0, sizeof(e));
    strncpy(e.name, name, 31);
    e.timeoutMs = timeoutMs;
    e.state = WatchdogState::OK;
    e.valid = true;
    return true;
  }

  bool setRecoveryCallback(const char *name, WatchdogRecoveryCb fn, void *ctx = nullptr) {
    if (!name || !fn)
      return false;
    for (size_t i = 0; i < cbCount_; ++i) {
      if (strncmp(cbs_[i].name, name, 31) == 0) {
        cbs_[i].fn = fn;
        cbs_[i].ctx = ctx;
        return true;
      }
    }
    if (cbCount_ >= WDM_MAX_SUBSYSTEMS)
      return false;
    WatchdogCallback &c = cbs_[cbCount_++];
    memset(&c, 0, sizeof(c));
    strncpy(c.name, name, 31);
    c.fn = fn;
    c.ctx = ctx;
    c.valid = true;
    return true;
  }

  // Called by each subsystem to signal liveness.
  bool feed(const char *name, uint64_t nowMs) {
    WatchdogEntry *e = find(name);
    if (!e)
      return false;
    e->lastFeedMs = nowMs;
    if (e->state == WatchdogState::STALLED || e->state == WatchdogState::WARNING) {
      e->state = WatchdogState::RECOVERED;
      ++totalRecoveries_;
    } else {
      e->state = WatchdogState::OK;
    }
    return true;
  }

  // Tick — check all subsystems for stalls. Call from main loop.
  void check(uint64_t nowMs) {
    for (size_t i = 0; i < count_; ++i) {
      WatchdogEntry &e = entries_[i];
      if (!e.valid || e.state == WatchdogState::STALLED)
        continue;
      if (e.lastFeedMs == 0) {
        e.lastFeedMs = nowMs;
        continue;
      }
      uint64_t elapsed = nowMs - e.lastFeedMs;
      if (elapsed > e.timeoutMs) {
        e.state = WatchdogState::STALLED;
        e.stallDetectedMs = nowMs;
        ++e.stallCount;
        ++totalStalls_;
        invokeRecovery(e.name);
      } else if (elapsed > e.timeoutMs / 2) {
        if (e.state != WatchdogState::WARNING)
          e.state = WatchdogState::WARNING;
      }
    }
  }

  bool isHealthy() const {
    for (size_t i = 0; i < count_; ++i)
      if (entries_[i].valid && entries_[i].state == WatchdogState::STALLED)
        return false;
    return true;
  }

  size_t stalledCount() const {
    size_t n = 0;
    for (size_t i = 0; i < count_; ++i)
      if (entries_[i].valid && entries_[i].state == WatchdogState::STALLED)
        ++n;
    return n;
  }

  uint32_t totalStalls() const { return totalStalls_; }
  uint32_t totalRecoveries() const { return totalRecoveries_; }
  size_t subsystemCount() const { return count_; }

  const WatchdogEntry *entryFor(const char *name) const {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(entries_[i].name, name, 31) == 0)
        return &entries_[i];
    return nullptr;
  }

  const WatchdogEntry *entryAt(size_t i) const {
    return (i < count_ && entries_[i].valid) ? &entries_[i] : nullptr;
  }

 private:
  WatchdogEntry entries_[WDM_MAX_SUBSYSTEMS] = {};
  WatchdogCallback cbs_[WDM_MAX_SUBSYSTEMS] = {};
  size_t count_ = 0;
  size_t cbCount_ = 0;
  uint32_t totalStalls_ = 0;
  uint32_t totalRecoveries_ = 0;

  WatchdogEntry *find(const char *name) {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(entries_[i].name, name, 31) == 0)
        return &entries_[i];
    return nullptr;
  }

  void invokeRecovery(const char *name) {
    for (size_t i = 0; i < cbCount_; ++i) {
      if (strncmp(cbs_[i].name, name, 31) == 0 && cbs_[i].fn) {
        cbs_[i].fn(name, cbs_[i].ctx);
        return;
      }
    }
  }
};
