#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// SessionManager — session lifecycle with expiration, concurrency limits,
// and invalidation guarantees.
//
// Properties:
//   - Fixed-capacity session table (no heap allocation).
//   - Constant-time token comparison to prevent timing side-channels.
//   - Expired sessions are reaped lazily on validate() and eagerly on reap().
//   - invalidateAll() destroys every session (used after credential change).
//   - Per-IP concurrency limits prevent session exhaustion attacks.
//   - Reboot clears all sessions (RAM-only storage).

#ifdef PHANTOM32_LITE
static constexpr size_t SM_MAX_SESSIONS = 2;
#else
static constexpr size_t SM_MAX_SESSIONS = 8;
#endif
static constexpr size_t SM_TOKEN_LEN = 32;
static constexpr uint32_t SM_DEFAULT_TTL_S = 1800;
static constexpr size_t SM_MAX_PER_IP = 3;

struct Session {
  char token[SM_TOKEN_LEN * 2 + 1];
  char ip[40];
  uint64_t createdMs;
  uint64_t lastActivityMs;
  uint64_t expiresMs;
  bool valid;
};

struct SessionStats {
  uint32_t totalCreated;
  uint32_t totalExpired;
  uint32_t totalInvalidated;
  uint32_t totalRejected;
};

class SessionManager {
 public:
  void setTtlSeconds(uint32_t ttl) { ttlMs_ = (uint64_t)ttl * 1000ULL; }
  uint32_t ttlSeconds() const { return (uint32_t)(ttlMs_ / 1000ULL); }
  void setMaxPerIp(size_t max) { maxPerIp_ = max > 0 ? max : 1; }

  // Create a new session. Returns nullptr if at capacity or IP limit reached.
  // The caller must fill the token with a cryptographically random value.
  Session *create(const char *ip, uint64_t nowMs) {
    if (!ip)
      return nullptr;

    reap(nowMs);

    // Per-IP limit
    size_t ipCount = 0;
    for (size_t i = 0; i < SM_MAX_SESSIONS; ++i)
      if (sessions_[i].valid && strncmp(sessions_[i].ip, ip, 39) == 0)
        ++ipCount;
    if (ipCount >= maxPerIp_) {
      ++stats_.totalRejected;
      return nullptr;
    }

    // Find a free slot
    for (size_t i = 0; i < SM_MAX_SESSIONS; ++i) {
      if (!sessions_[i].valid) {
        Session &s = sessions_[i];
        memset(&s, 0, sizeof(s));
        strncpy(s.ip, ip, 39);
        s.createdMs = nowMs;
        s.lastActivityMs = nowMs;
        s.expiresMs = nowMs + ttlMs_;
        s.valid = true;
        ++count_;
        ++stats_.totalCreated;
        return &s;
      }
    }

    ++stats_.totalRejected;
    return nullptr;
  }

  // Validate a token. Returns the session if valid and not expired, nullptr otherwise.
  // Updates lastActivityMs and extends expiry on success (sliding window).
  Session *validate(const char *token, uint64_t nowMs) {
    if (!token || !token[0])
      return nullptr;
    for (size_t i = 0; i < SM_MAX_SESSIONS; ++i) {
      if (!sessions_[i].valid)
        continue;
      if (nowMs > sessions_[i].expiresMs) {
        invalidateSlot(i);
        ++stats_.totalExpired;
        continue;
      }
      if (ctCompare(sessions_[i].token, token)) {
        sessions_[i].lastActivityMs = nowMs;
        sessions_[i].expiresMs = nowMs + ttlMs_;
        return &sessions_[i];
      }
    }
    return nullptr;
  }

  // Invalidate a specific session by token.
  bool invalidate(const char *token) {
    if (!token)
      return false;
    for (size_t i = 0; i < SM_MAX_SESSIONS; ++i) {
      if (sessions_[i].valid && ctCompare(sessions_[i].token, token)) {
        invalidateSlot(i);
        ++stats_.totalInvalidated;
        return true;
      }
    }
    return false;
  }

  // Invalidate all sessions (credential change, security event).
  size_t invalidateAll() {
    size_t n = 0;
    for (size_t i = 0; i < SM_MAX_SESSIONS; ++i) {
      if (sessions_[i].valid) {
        invalidateSlot(i);
        ++n;
      }
    }
    stats_.totalInvalidated += n;
    return n;
  }

  // Invalidate all sessions for a specific IP.
  size_t invalidateByIp(const char *ip) {
    if (!ip)
      return 0;
    size_t n = 0;
    for (size_t i = 0; i < SM_MAX_SESSIONS; ++i) {
      if (sessions_[i].valid && strncmp(sessions_[i].ip, ip, 39) == 0) {
        invalidateSlot(i);
        ++n;
      }
    }
    stats_.totalInvalidated += n;
    return n;
  }

  // Remove expired sessions.
  size_t reap(uint64_t nowMs) {
    size_t n = 0;
    for (size_t i = 0; i < SM_MAX_SESSIONS; ++i) {
      if (sessions_[i].valid && nowMs > sessions_[i].expiresMs) {
        invalidateSlot(i);
        ++stats_.totalExpired;
        ++n;
      }
    }
    return n;
  }

  size_t activeCount() const { return count_; }
  size_t capacity() const { return SM_MAX_SESSIONS; }
  const SessionStats &stats() const { return stats_; }

  const Session *sessionAt(size_t i) const {
    return (i < SM_MAX_SESSIONS && sessions_[i].valid) ? &sessions_[i] : nullptr;
  }

  size_t sessionsForIp(const char *ip) const {
    if (!ip)
      return 0;
    size_t n = 0;
    for (size_t i = 0; i < SM_MAX_SESSIONS; ++i)
      if (sessions_[i].valid && strncmp(sessions_[i].ip, ip, 39) == 0)
        ++n;
    return n;
  }

 private:
  Session sessions_[SM_MAX_SESSIONS] = {};
  size_t count_ = 0;
  uint64_t ttlMs_ = (uint64_t)SM_DEFAULT_TTL_S * 1000ULL;
  size_t maxPerIp_ = SM_MAX_PER_IP;
  SessionStats stats_ = {};

  void invalidateSlot(size_t i) {
    memset(&sessions_[i], 0, sizeof(Session));
    if (count_ > 0)
      --count_;
  }

  // Constant-time string comparison.
  static bool ctCompare(const char *a, const char *b) {
    if (!a || !b)
      return false;
    size_t la = strlen(a);
    size_t lb = strlen(b);
    volatile uint8_t diff = (la != lb) ? 1 : 0;
    size_t len = la < lb ? la : lb;
    for (size_t i = 0; i < len; ++i)
      diff |= (uint8_t)((unsigned char)a[i] ^ (unsigned char)b[i]);
    return diff == 0;
  }
};
