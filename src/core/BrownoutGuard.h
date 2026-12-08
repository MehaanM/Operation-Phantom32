#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// BrownoutGuard — power-loss safe configuration preservation.
//
// Maintains a "last known good" configuration snapshot that can be restored
// after an unexpected power loss.  Tracks boot reason to detect brownout
// resets and applies recovery logic when a write-in-progress flag is detected.
//
// On real hardware, integrates with the ESP32 brownout detector and RTC memory.
// On native builds, all state is simulated for testing.

#define BG_NVS_NS "phantom32"

#ifdef PHANTOM32_LITE
static constexpr size_t BG_MAX_KEYS = 6;
static constexpr size_t BG_VALUE_SIZE = 72;
#else
static constexpr size_t BG_MAX_KEYS = 16;
static constexpr size_t BG_VALUE_SIZE = 72;
#endif

enum class BootReason : uint8_t { NORMAL, BROWNOUT, WATCHDOG, PANIC, DEEP_SLEEP, UNKNOWN };

enum class ConfigState : uint8_t { CLEAN, WRITE_IN_PROGRESS, DIRTY, RECOVERED };

struct ConfigBackup {
  char key[32];
  char value[BG_VALUE_SIZE];
  bool valid;
};

class BrownoutGuard {
 public:
  void setBootReason(BootReason reason) { bootReason_ = reason; }
  BootReason bootReason() const { return bootReason_; }

  bool wasUncleanShutdown() const {
    return bootReason_ == BootReason::BROWNOUT || bootReason_ == BootReason::WATCHDOG ||
           bootReason_ == BootReason::PANIC;
  }

  // Mark start of a critical write sequence — persisted to NVS so recovery
  // can detect interrupted writes across reboots.
  // Returns false if the persistent marker could not be written.
  bool beginCriticalWrite() {
    configState_ = ConfigState::WRITE_IN_PROGRESS;
    return persistMarker(true);
  }

  // Mark end of a successful write sequence.
  // Returns false if the persistent marker could not be cleared — the in-memory
  // state remains WRITE_IN_PROGRESS so the caller can decide how to handle it.
  bool endCriticalWrite() {
    if (configState_ != ConfigState::WRITE_IN_PROGRESS)
      return true;
    if (!persistMarker(false))
      return false;
    configState_ = ConfigState::CLEAN;
    return true;
  }

  // Backup a key-value pair before modifying it.
  // Persists to NVS so backups survive power loss.
  // Returns false if NVS persistence fails (RAM state is still updated).
  bool backup(const char *key, const char *value) {
    if (!key || !key[0] || !value)
      return false;
    if (strlen(value) >= BG_VALUE_SIZE)
      return false;
    for (size_t i = 0; i < backupCount_; ++i) {
      if (strncmp(backups_[i].key, key, 31) == 0) {
        strncpy(backups_[i].value, value, BG_VALUE_SIZE - 1);
        backups_[i].value[BG_VALUE_SIZE - 1] = '\0';
        return persistBackups();
      }
    }
    if (backupCount_ >= BG_MAX_KEYS)
      return false;
    ConfigBackup &b = backups_[backupCount_++];
    b = ConfigBackup{};
    strncpy(b.key, key, 31);
    strncpy(b.value, value, BG_VALUE_SIZE - 1);
    b.value[BG_VALUE_SIZE - 1] = '\0';
    b.valid = true;
    return persistBackups();
  }

  // Load persisted write-in-progress marker and backup snapshots from NVS.
  // Returns false if NVS could not be opened (state is indeterminate).
  bool loadPersistedState() {
#ifndef PHANTOM32_NATIVE_TEST
    Preferences prefs;
    if (!prefs.begin(BG_NVS_NS, true)) {
      persistLoadFailed_ = true;
      return false;
    }
    if (prefs.getBool("bg_wip", false))
      configState_ = ConfigState::WRITE_IN_PROGRESS;
    backupCount_ = prefs.getUInt("bg_cnt", 0);
    if (backupCount_ > BG_MAX_KEYS)
      backupCount_ = BG_MAX_KEYS;
    for (size_t i = 0; i < backupCount_; ++i) {
      char kKey[16], vKey[16];
      snprintf(kKey, sizeof(kKey), "bg_k%u", (unsigned)i);
      snprintf(vKey, sizeof(vKey), "bg_v%u", (unsigned)i);
      String k = prefs.getString(kKey, "");
      String v = prefs.getString(vKey, "");
      if (k.length() > 0) {
        strncpy(backups_[i].key, k.c_str(), 31);
        strncpy(backups_[i].value, v.c_str(), BG_VALUE_SIZE - 1);
        backups_[i].valid = true;
      }
    }
    prefs.end();
#endif
    return true;
  }

  bool persistLoadFailed() const { return persistLoadFailed_; }

  // Check if recovery is needed after boot.
  // The persistent write-in-progress marker is sufficient — a physical power
  // cut can cause ESP_RST_POWERON (classified as NORMAL), so we must not
  // require an unclean boot reason.
  bool needsRecovery() const { return configState_ == ConfigState::WRITE_IN_PROGRESS; }

  // Restore backed-up values to NVS and mark config as recovered.
  // Returns number of keys successfully restored.
  // Clears backups and recovery marker ONLY when every key restores.
  // On partial failure, backups are retained for a retry on next boot.
  size_t recover(const char *ns = nullptr) {
    if (!needsRecovery())
      return 0;
    size_t restored = 0;
    size_t validCount = 0;
    for (size_t i = 0; i < backupCount_; ++i) {
      if (!backups_[i].valid)
        continue;
      ++validCount;
      if (restoreKey(ns, backups_[i].key, backups_[i].value))
        ++restored;
    }
    ++recoveryCount_;
    if (validCount > 0 && restored == validCount) {
      if (!persistMarker(false)) {
        configState_ = ConfigState::DIRTY;
        return restored;
      }
      configState_ = ConfigState::RECOVERED;
      clearBackups();
    } else {
      configState_ = ConfigState::DIRTY;
    }
    return restored;
  }

  // Clear backups after a successful write cycle.
  // Returns false if persisted backup cleanup failed (RAM is still cleared).
  bool clearBackups() {
    for (size_t i = 0; i < BG_MAX_KEYS; ++i)
      backups_[i] = ConfigBackup{};
    backupCount_ = 0;
    return clearPersistedBackups();
  }

  ConfigState configState() const { return configState_; }
  size_t backupCount() const { return backupCount_; }
  uint32_t recoveryCount() const { return recoveryCount_; }
  uint32_t brownoutCount() const { return brownoutCount_; }

  void recordBrownout() { ++brownoutCount_; }

  const ConfigBackup *backupAt(size_t i) const {
    return (i < backupCount_ && backups_[i].valid) ? &backups_[i] : nullptr;
  }

  const ConfigBackup *backupFor(const char *key) const {
    if (!key)
      return nullptr;
    for (size_t i = 0; i < backupCount_; ++i)
      if (strncmp(backups_[i].key, key, 31) == 0)
        return &backups_[i];
    return nullptr;
  }

#ifndef PHANTOM32_NATIVE_TEST
  // Detect boot reason from ESP32 reset register.
  void detectBootReason() {
    esp_reset_reason_t r = esp_reset_reason();
    switch (r) {
      case ESP_RST_BROWNOUT:
        bootReason_ = BootReason::BROWNOUT;
        ++brownoutCount_;
        break;
      case ESP_RST_TASK_WDT:
      case ESP_RST_INT_WDT:
        bootReason_ = BootReason::WATCHDOG;
        break;
      case ESP_RST_PANIC:
        bootReason_ = BootReason::PANIC;
        break;
      case ESP_RST_DEEPSLEEP:
        bootReason_ = BootReason::DEEP_SLEEP;
        break;
      case ESP_RST_POWERON:
      case ESP_RST_SW:
        bootReason_ = BootReason::NORMAL;
        break;
      default:
        bootReason_ = BootReason::UNKNOWN;
        break;
    }
  }
#endif

 private:
  bool persistMarker(bool writing) {
#ifndef PHANTOM32_NATIVE_TEST
    Preferences prefs;
    if (!prefs.begin(BG_NVS_NS, false))
      return false;
    bool ok = prefs.putBool("bg_wip", writing) > 0;
    prefs.end();
    return ok;
#else
    (void)writing;
    return true;
#endif
  }

  bool persistBackups() {
#ifndef PHANTOM32_NATIVE_TEST
    Preferences prefs;
    if (!prefs.begin(BG_NVS_NS, false))
      return false;
    bool ok = true;
    if (prefs.putUInt("bg_cnt", (uint32_t)backupCount_) == 0)
      ok = false;
    for (size_t i = 0; i < backupCount_; ++i) {
      char kKey[16], vKey[16];
      snprintf(kKey, sizeof(kKey), "bg_k%u", (unsigned)i);
      snprintf(vKey, sizeof(vKey), "bg_v%u", (unsigned)i);
      if (prefs.putString(kKey, backups_[i].key) == 0)
        ok = false;
      if (prefs.putString(vKey, backups_[i].value) == 0)
        ok = false;
    }
    prefs.end();
    return ok;
#else
    return true;
#endif
  }

  bool clearPersistedBackups() {
#ifndef PHANTOM32_NATIVE_TEST
    Preferences prefs;
    if (!prefs.begin(BG_NVS_NS, false))
      return false;
    bool ok = (prefs.putUInt("bg_cnt", 0) > 0);
    for (size_t i = 0; i < BG_MAX_KEYS; ++i) {
      char kKey[16], vKey[16];
      snprintf(kKey, sizeof(kKey), "bg_k%u", (unsigned)i);
      snprintf(vKey, sizeof(vKey), "bg_v%u", (unsigned)i);
      prefs.remove(kKey);
      prefs.remove(vKey);
    }
    prefs.end();
    return ok;
#else
    return true;
#endif
  }

  bool restoreKey(const char *ns, const char *key, const char *value) {
    if (!key || !value)
      return false;
#ifndef PHANTOM32_NATIVE_TEST
    Preferences prefs;
    if (!prefs.begin(ns ? ns : BG_NVS_NS, false))
      return false;
    size_t written = prefs.putString(key, value);
    prefs.end();
    return written > 0;
#else
    (void)ns;
    return true;
#endif
  }

  ConfigBackup backups_[BG_MAX_KEYS] = {};
  size_t backupCount_ = 0;
  BootReason bootReason_ = BootReason::NORMAL;
  ConfigState configState_ = ConfigState::CLEAN;
  uint32_t recoveryCount_ = 0;
  uint32_t brownoutCount_ = 0;
  bool persistLoadFailed_ = false;
};
