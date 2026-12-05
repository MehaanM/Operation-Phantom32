#pragma once
// custom_module.h — Example Phantom32 extension module.
//
// Demonstrates the pattern for adding a new tool module to Phantom32:
// - Header-only, no .cpp needed
// - Integrates with EventBus for observability
// - Respects PHANTOM32_LITE for DRAM-constrained boards
// - Provides JSON export for the dashboard API
//
// To integrate:
//   1. #include "custom_module.h" in main.cpp
//   2. Call init() during setup
//   3. Register the API endpoint in your route table
//   4. Add a dashboard card to website/index.html

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef PHANTOM32_LITE
static constexpr size_t CM_MAX_ENTRIES = 16;
#else
static constexpr size_t CM_MAX_ENTRIES = 64;
#endif

struct CustomEntry {
  char label[32];
  uint32_t value;
  uint32_t timestampMs;
};

class CustomModule {
 public:
  bool init() {
    count_ = 0;
    initialized_ = true;
    return true;
  }

  bool addEntry(const char *label, uint32_t value, uint32_t timestampMs) {
    if (!initialized_ || !label || count_ >= CM_MAX_ENTRIES)
      return false;
    CustomEntry &e = entries_[count_];
    snprintf(e.label, sizeof(e.label), "%s", label);
    e.value = value;
    e.timestampMs = timestampMs;
    ++count_;
    return true;
  }

  size_t count() const { return count_; }
  bool isInitialized() const { return initialized_; }

  const CustomEntry *entry(size_t idx) const {
    if (idx >= count_)
      return nullptr;
    return &entries_[idx];
  }

  size_t exportJson(char *buf, size_t bufLen) const {
    if (!buf || bufLen < 4)
      return 0;
    size_t pos = 0;
    auto append = [&](const char *s) {
      while (*s && pos + 1 < bufLen)
        buf[pos++] = *s++;
    };
    append("{\"module\":\"custom\",\"count\":");
    char tmp[16];
    snprintf(tmp, sizeof(tmp), "%zu", count_);
    append(tmp);
    append(",\"maxEntries\":");
    snprintf(tmp, sizeof(tmp), "%zu", (size_t)CM_MAX_ENTRIES);
    append(tmp);
    append(",\"entries\":[");
    for (size_t i = 0; i < count_; ++i) {
      if (i > 0)
        append(",");
      char entry[128];
      snprintf(entry, sizeof(entry), "{\"label\":\"%s\",\"value\":%u,\"ts\":%u}", entries_[i].label,
               entries_[i].value, entries_[i].timestampMs);
      append(entry);
    }
    append("]}");
    buf[pos] = '\0';
    return pos;
  }

 private:
  CustomEntry entries_[CM_MAX_ENTRIES] = {};
  size_t count_ = 0;
  bool initialized_ = false;
};
