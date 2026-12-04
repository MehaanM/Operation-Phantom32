#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// SafeStartup — startup-sequencing guard that prevents protected routes from
// being served before authentication, NVS, and other critical subsystems are
// fully initialized.
//
// Each required subsystem registers itself and calls markReady() when
// initialization completes.  isSystemReady() returns true only when all
// registered subsystems are ready.  Route handlers check this before serving.

static constexpr size_t SS_MAX_SUBSYSTEMS = 16;

enum class StartupPhase : uint8_t {
  PRE_INIT,
  NVS_INIT,
  AUTH_INIT,
  MODULE_INIT,
  NETWORK_INIT,
  READY,
  FAILED
};

struct StartupEntry {
  char name[32];
  bool ready;
  bool required;
  uint64_t readyAtMs;
  bool valid;
};

class SafeStartup {
 public:
  bool registerSubsystem(const char *name, bool required = true) {
    if (!name || !name[0])
      return false;
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(entries_[i].name, name, 31) == 0)
        return true;
    if (count_ >= SS_MAX_SUBSYSTEMS)
      return false;
    StartupEntry &e = entries_[count_++];
    memset(&e, 0, sizeof(e));
    strncpy(e.name, name, 31);
    e.required = required;
    e.valid = true;
    return true;
  }

  bool markReady(const char *name, uint64_t nowMs) {
    StartupEntry *e = find(name);
    if (!e)
      return false;
    e->ready = true;
    e->readyAtMs = nowMs;
    // Auto-advance phase
    if (allRequiredReady() && phase_ != StartupPhase::READY)
      phase_ = StartupPhase::READY;
    return true;
  }

  bool markFailed(const char *name) {
    StartupEntry *e = find(name);
    if (!e)
      return false;
    e->ready = false;
    if (e->required)
      phase_ = StartupPhase::FAILED;
    return true;
  }

  void setPhase(StartupPhase phase) { phase_ = phase; }
  StartupPhase phase() const { return phase_; }

  bool isSystemReady() const { return phase_ == StartupPhase::READY; }

  bool isSubsystemReady(const char *name) const {
    const StartupEntry *e = findConst(name);
    return e && e->ready;
  }

  bool allRequiredReady() const {
    for (size_t i = 0; i < count_; ++i)
      if (entries_[i].valid && entries_[i].required && !entries_[i].ready)
        return false;
    return count_ > 0;
  }

  size_t readyCount() const {
    size_t n = 0;
    for (size_t i = 0; i < count_; ++i)
      if (entries_[i].valid && entries_[i].ready)
        ++n;
    return n;
  }

  size_t pendingCount() const {
    size_t n = 0;
    for (size_t i = 0; i < count_; ++i)
      if (entries_[i].valid && !entries_[i].ready)
        ++n;
    return n;
  }

  size_t totalCount() const { return count_; }

  const StartupEntry *entryAt(size_t i) const {
    return (i < count_ && entries_[i].valid) ? &entries_[i] : nullptr;
  }

  const StartupEntry *entryFor(const char *name) const { return findConst(name); }

  // Time from first registration to full readiness.
  uint64_t startupDurationMs() const {
    uint64_t maxMs = 0;
    for (size_t i = 0; i < count_; ++i)
      if (entries_[i].valid && entries_[i].ready && entries_[i].readyAtMs > maxMs)
        maxMs = entries_[i].readyAtMs;
    return maxMs;
  }

 private:
  StartupEntry entries_[SS_MAX_SUBSYSTEMS] = {};
  size_t count_ = 0;
  StartupPhase phase_ = StartupPhase::PRE_INIT;

  StartupEntry *find(const char *name) {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(entries_[i].name, name, 31) == 0)
        return &entries_[i];
    return nullptr;
  }

  const StartupEntry *findConst(const char *name) const {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(entries_[i].name, name, 31) == 0)
        return &entries_[i];
    return nullptr;
  }
};
