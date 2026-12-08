#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// TransactionalNvs — atomic multi-key NVS write with rollback.
//
// Groups related key-value writes into a transaction that either fully
// persists or fully rolls back on any single-key failure.  Designed for
// credential changes where partial writes leave the device in an
// inconsistent state.
//
// Usage:
//   TransactionalNvs txn;
//   txn.begin("auth");
//   txn.stage("hash", newHash);
//   txn.stage("salt", newSalt);
//   if (!txn.commit()) { /* all writes rolled back */ }

static constexpr size_t PHANTOM_TNV_MAX_KEYS = 8;
static constexpr size_t PHANTOM_TNV_VALUE_SIZE = 128;

enum class TxnState : uint8_t { IDLE, STAGING, COMMITTED, ROLLED_BACK, FAILED };

struct TxnEntry {
  char key[32];
  char oldValue[PHANTOM_TNV_VALUE_SIZE];
  char newValue[PHANTOM_TNV_VALUE_SIZE];
  bool hasOldValue;
  bool written;
  bool valid;
};

struct TxnResult {
  TxnState state;
  size_t keysStaged;
  size_t keysWritten;
  size_t keysRolledBack;
  char failedKey[32];
};

class TransactionalNvs {
 public:
  bool begin(const char *ns) {
    if (!ns || !ns[0] || state_ != TxnState::IDLE)
      return false;
    if (strlen(ns) >= sizeof(ns_))
      return false;
    strncpy(ns_, ns, sizeof(ns_) - 1);
    ns_[sizeof(ns_) - 1] = '\0';
    state_ = TxnState::STAGING;
    count_ = 0;
    result_ = TxnResult{};
    return true;
  }

  bool stage(const char *key, const char *newValue, const char *currentValue = nullptr) {
    if (!key || !key[0] || !newValue || state_ != TxnState::STAGING)
      return false;
    if (strlen(key) > 31 || strlen(newValue) >= PHANTOM_TNV_VALUE_SIZE)
      return false;
    if (currentValue && strlen(currentValue) >= PHANTOM_TNV_VALUE_SIZE)
      return false;
    if (count_ >= PHANTOM_TNV_MAX_KEYS)
      return false;
    // Reject duplicate key
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(entries_[i].key, key, 31) == 0)
        return false;
    TxnEntry &e = entries_[count_++];
    e = TxnEntry{};
    strncpy(e.key, key, 31);
    strncpy(e.newValue, newValue, PHANTOM_TNV_VALUE_SIZE - 1);
    if (currentValue) {
      strncpy(e.oldValue, currentValue, PHANTOM_TNV_VALUE_SIZE - 1);
      e.hasOldValue = true;
    }
    e.valid = true;
    return true;
  }

  // Simulate commit for native testing.  On real hardware, override with
  // Preferences-backed implementation.  Returns true if all writes succeed.
  bool commit() {
    if (state_ != TxnState::STAGING || count_ == 0) {
      state_ = TxnState::FAILED;
      return false;
    }

    result_.keysStaged = count_;

    for (size_t i = 0; i < count_; ++i) {
      bool ok = writeKey(entries_[i].key, entries_[i].newValue);
      if (!ok) {
        strncpy(result_.failedKey, entries_[i].key, 31);
        bool rollbackClean = true;
        for (size_t j = 0; j < i; ++j) {
          if (!entries_[j].written)
            continue;
          if (entries_[j].hasOldValue) {
            if (writeKey(entries_[j].key, entries_[j].oldValue))
              ++result_.keysRolledBack;
            else
              rollbackClean = false;
          } else {
            if (removeKey(entries_[j].key))
              ++result_.keysRolledBack;
            else
              rollbackClean = false;
          }
        }
        state_ = rollbackClean ? TxnState::ROLLED_BACK : TxnState::FAILED;
        result_.state = state_;
        return false;
      }
      entries_[i].written = true;
      ++result_.keysWritten;
    }

    state_ = TxnState::COMMITTED;
    result_.state = TxnState::COMMITTED;
    return true;
  }

  void reset() {
    state_ = TxnState::IDLE;
    count_ = 0;
    for (size_t i = 0; i < PHANTOM_TNV_MAX_KEYS; ++i)
      entries_[i] = TxnEntry{};
    result_ = TxnResult{};
    ns_[0] = '\0';
  }

  TxnState state() const { return state_; }
  const TxnResult &result() const { return result_; }
  size_t stagedCount() const { return count_; }
  const char *nameSpace() const { return ns_; }

  const TxnEntry *entryAt(size_t i) const { return i < count_ ? &entries_[i] : nullptr; }

  // Inject a write failure for testing.
  void injectFailureAt(const char *key) {
    if (key)
      strncpy(failKey_, key, 31);
  }
  void clearInjectedFailure() { failKey_[0] = '\0'; }

 private:
  TxnEntry entries_[PHANTOM_TNV_MAX_KEYS] = {};
  size_t count_ = 0;
  TxnState state_ = TxnState::IDLE;
  TxnResult result_ = {};
  char ns_[16] = {};
  char failKey_[32] = {};

  bool writeKey(const char *key, const char *value) {
    if (!key || !value)
      return false;
    if (failKey_[0] && strncmp(key, failKey_, 31) == 0)
      return false;
#ifndef PHANTOM32_NATIVE_TEST
    Preferences prefs;
    if (!prefs.begin(ns_, false))
      return false;
    size_t written = prefs.putString(key, value);
    prefs.end();
    return written > 0;
#else
    (void)value;
    return true;
#endif
  }

  bool removeKey(const char *key) {
    if (!key)
      return false;
    if (failKey_[0] && strncmp(key, failKey_, 31) == 0)
      return false;
#ifndef PHANTOM32_NATIVE_TEST
    Preferences prefs;
    if (!prefs.begin(ns_, false))
      return false;
    bool ok = prefs.remove(key);
    prefs.end();
    return ok;
#else
    return true;
#endif
  }
};
