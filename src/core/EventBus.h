#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// EventBus — unified structured event system with ring-buffer storage,
// severity filtering, event codes, replay, and JSON export.
//
// Every subsystem emits events through a single bus.  Events have:
//   - Timestamp, subsystem tag, severity, structured code, detail payload.
// The bus stores events in a ring buffer for export and replay.
// Listeners can subscribe to events by subsystem or severity.

// Bounded JSON string escaper — escapes quotes, backslashes, and control chars.
// Returns bytes written (not counting NUL). Output is NUL-terminated.
inline size_t jsonEscapeInto(char *dst, size_t dstLen, const char *src) {
  if (!dst || dstLen == 0)
    return 0;
  size_t w = 0;
  auto put = [&](char c) {
    if (w + 1 < dstLen)
      dst[w++] = c;
  };
  for (size_t i = 0; src && src[i] && w + 1 < dstLen; ++i) {
    unsigned char ch = (unsigned char)src[i];
    if (ch == '"') {
      put('\\');
      put('"');
    } else if (ch == '\\') {
      put('\\');
      put('\\');
    } else if (ch == '\n') {
      put('\\');
      put('n');
    } else if (ch == '\r') {
      put('\\');
      put('r');
    } else if (ch == '\t') {
      put('\\');
      put('t');
    } else if (ch < 0x20) {
      if (w + 6 < dstLen) {
        char hex[8];
        snprintf(hex, sizeof(hex), "\\u%04x", ch);
        for (int j = 0; hex[j]; ++j)
          dst[w++] = hex[j];
      }
    } else {
      put((char)ch);
    }
  }
  dst[w] = '\0';
  return w;
}

#ifdef PHANTOM32_LITE
static constexpr size_t EB_RING_SIZE = 8;
#else
static constexpr size_t EB_RING_SIZE = 64;
#endif
#ifdef PHANTOM32_LITE
static constexpr size_t EB_MAX_LISTENERS = 4;
static constexpr size_t EB_CODE_LEN = 16;
static constexpr size_t EB_DETAIL_LEN = 32;
#else
static constexpr size_t EB_MAX_LISTENERS = 8;
static constexpr size_t EB_CODE_LEN = 16;
static constexpr size_t EB_DETAIL_LEN = 80;
#endif

enum class EventSeverity : uint8_t { DEBUG, INFO, WARNING, ERROR, CRITICAL };

struct Event {
  uint64_t timestampMs;
  char subsystem[16];
  EventSeverity severity;
  char code[EB_CODE_LEN];
  char detail[EB_DETAIL_LEN];
  uint32_t sequenceId;
  bool valid;
};

using EventListenerFn = void (*)(const Event &evt, void *ctx);

struct EventListener {
  EventListenerFn fn;
  void *ctx;
  char filterSubsystem[16];
  EventSeverity minSeverity;
  bool valid;
};

class EventBus {
 public:
  uint32_t emit(const char *subsystem, EventSeverity severity, const char *code, const char *detail,
                uint64_t nowMs) {
    if (!subsystem || !code)
      return 0;

    Event &e = ring_[head_];
    e = Event{};
    e.timestampMs = nowMs;
    strncpy(e.subsystem, subsystem, 15);
    e.severity = severity;
    strncpy(e.code, code, EB_CODE_LEN - 1);
    if (detail)
      strncpy(e.detail, detail, EB_DETAIL_LEN - 1);
    e.sequenceId = ++nextSeq_;
    e.valid = true;

    head_ = (head_ + 1) % EB_RING_SIZE;
    if (count_ < EB_RING_SIZE)
      ++count_;

    // Severity counters
    switch (severity) {
      case EventSeverity::ERROR:
        ++errorCount_;
        break;
      case EventSeverity::CRITICAL:
        ++criticalCount_;
        break;
      case EventSeverity::WARNING:
        ++warningCount_;
        break;
      default:
        break;
    }

    notifyListeners(e);
    return e.sequenceId;
  }

  bool addListener(EventListenerFn fn, void *ctx = nullptr, const char *filterSubsystem = nullptr,
                   EventSeverity minSeverity = EventSeverity::DEBUG) {
    if (!fn || listenerCount_ >= EB_MAX_LISTENERS)
      return false;
    EventListener &l = listeners_[listenerCount_++];
    l = EventListener{};
    l.fn = fn;
    l.ctx = ctx;
    l.minSeverity = minSeverity;
    if (filterSubsystem)
      strncpy(l.filterSubsystem, filterSubsystem, 15);
    l.valid = true;
    return true;
  }

  // Replay events into listeners, optionally filtered.
  size_t replay(const char *subsystem = nullptr, EventSeverity minSeverity = EventSeverity::DEBUG) {
    size_t replayed = 0;
    for (size_t i = 0; i < count_; ++i) {
      size_t idx = (head_ + EB_RING_SIZE - count_ + i) % EB_RING_SIZE;
      const Event &e = ring_[idx];
      if (!e.valid)
        continue;
      if ((uint8_t)e.severity < (uint8_t)minSeverity)
        continue;
      if (subsystem && subsystem[0] && strncmp(e.subsystem, subsystem, 15) != 0)
        continue;
      notifyListeners(e);
      ++replayed;
    }
    return replayed;
  }

  // Export events as JSON to a buffer.
  size_t exportJson(char *buf, size_t bufLen) const {
    if (!buf || bufLen < 16)
      return 0;
    size_t pos = 0;
    auto append = [&](const char *s) {
      while (*s && pos + 1 < bufLen)
        buf[pos++] = *s++;
    };
    append("{\"events\":[");
    bool first = true;
    for (size_t i = 0; i < count_; ++i) {
      size_t idx = (head_ + EB_RING_SIZE - count_ + i) % EB_RING_SIZE;
      const Event &e = ring_[idx];
      if (!e.valid)
        continue;
      if (!first)
        append(",");
      first = false;
      char eSub[48], eCode[48], eDetail[196];
      jsonEscapeInto(eSub, sizeof(eSub), e.subsystem);
      jsonEscapeInto(eCode, sizeof(eCode), e.code);
      jsonEscapeInto(eDetail, sizeof(eDetail), e.detail);
      char tmp[384];
      snprintf(
          tmp, sizeof(tmp),
          "{\"ts\":%llu,\"sub\":\"%s\",\"sev\":%u,\"code\":\"%s\",\"seq\":%u,\"detail\":\"%s\"}",
          (unsigned long long)e.timestampMs, eSub, (unsigned)e.severity, eCode,
          (unsigned)e.sequenceId, eDetail);
      append(tmp);
    }
    append("]}");
    buf[pos] = '\0';
    return pos;
  }

  size_t eventCount() const { return count_; }
  uint32_t nextSequenceId() const { return nextSeq_; }
  uint32_t errorCount() const { return errorCount_; }
  uint32_t criticalCount() const { return criticalCount_; }
  uint32_t warningCount() const { return warningCount_; }

  const Event *eventAt(size_t i) const {
    if (i >= count_)
      return nullptr;
    size_t idx = (head_ + EB_RING_SIZE - count_ + i) % EB_RING_SIZE;
    return &ring_[idx];
  }

  // Count events matching a subsystem and/or severity.
  size_t countEvents(const char *subsystem = nullptr,
                     EventSeverity minSeverity = EventSeverity::DEBUG) const {
    size_t n = 0;
    for (size_t i = 0; i < count_; ++i) {
      size_t idx = (head_ + EB_RING_SIZE - count_ + i) % EB_RING_SIZE;
      const Event &e = ring_[idx];
      if (!e.valid)
        continue;
      if ((uint8_t)e.severity < (uint8_t)minSeverity)
        continue;
      if (subsystem && subsystem[0] && strncmp(e.subsystem, subsystem, 15) != 0)
        continue;
      ++n;
    }
    return n;
  }

  void clear() {
    for (size_t i = 0; i < EB_RING_SIZE; ++i)
      ring_[i] = Event{};
    head_ = 0;
    count_ = 0;
    errorCount_ = 0;
    criticalCount_ = 0;
    warningCount_ = 0;
  }

 private:
  Event ring_[EB_RING_SIZE] = {};
  size_t head_ = 0;
  size_t count_ = 0;
  uint32_t nextSeq_ = 0;
  uint32_t errorCount_ = 0;
  uint32_t criticalCount_ = 0;
  uint32_t warningCount_ = 0;
  EventListener listeners_[EB_MAX_LISTENERS] = {};
  size_t listenerCount_ = 0;

  void notifyListeners(const Event &e) const {
    for (size_t i = 0; i < listenerCount_; ++i) {
      const EventListener &l = listeners_[i];
      if (!l.valid)
        continue;
      if ((uint8_t)e.severity < (uint8_t)l.minSeverity)
        continue;
      if (l.filterSubsystem[0] && strncmp(e.subsystem, l.filterSubsystem, 15) != 0)
        continue;
      l.fn(e, l.ctx);
    }
  }
};
