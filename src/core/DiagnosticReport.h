#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "EventBus.h"

// DiagnosticReport — structured system diagnostic report builder.
//
// Collects system health metrics across all subsystems and generates
// JSON diagnostic reports.  Used by Phantom Doctor and the /api endpoint
// for comprehensive system status export.
//
// Monitors: CPU, RAM, PSRAM, Flash, WiFi, BLE, Modules, Storage, Runtime.

static constexpr size_t DR_MAX_SECTIONS = 16;
static constexpr size_t DR_MAX_ENTRIES = 8;
static constexpr size_t DR_KEY_LEN = 24;
static constexpr size_t DR_VAL_LEN = 48;

enum class DiagStatus : uint8_t { OK, WARNING, ERROR, UNKNOWN };

struct DiagEntry {
  char key[DR_KEY_LEN];
  char value[DR_VAL_LEN];
  DiagStatus status;
  bool valid;
};

struct DiagSection {
  char name[32];
  DiagEntry entries[DR_MAX_ENTRIES];
  size_t entryCount;
  DiagStatus overallStatus;
  bool valid;
};

class DiagnosticReport {
 public:
  bool addSection(const char *name) {
    if (!name || !name[0] || sectionCount_ >= DR_MAX_SECTIONS)
      return false;
    for (size_t i = 0; i < sectionCount_; ++i)
      if (strncmp(sections_[i].name, name, 31) == 0)
        return false;
    DiagSection &s = sections_[sectionCount_++];
    s = DiagSection{};
    strncpy(s.name, name, 31);
    s.overallStatus = DiagStatus::OK;
    s.valid = true;
    return true;
  }

  bool addEntry(const char *section, const char *key, const char *value,
                DiagStatus status = DiagStatus::OK) {
    DiagSection *s = findSection(section);
    if (!s || !key || !key[0])
      return false;
    if (s->entryCount >= DR_MAX_ENTRIES)
      return false;
    DiagEntry &e = s->entries[s->entryCount++];
    e = DiagEntry{};
    strncpy(e.key, key, DR_KEY_LEN - 1);
    if (value)
      strncpy(e.value, value, DR_VAL_LEN - 1);
    e.status = status;
    e.valid = true;

    if ((uint8_t)status > (uint8_t)s->overallStatus)
      s->overallStatus = status;

    return true;
  }

  bool addEntryInt(const char *section, const char *key, int32_t value,
                   DiagStatus status = DiagStatus::OK) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", (int)value);
    return addEntry(section, key, buf, status);
  }

  bool addEntryFloat(const char *section, const char *key, float value,
                     DiagStatus status = DiagStatus::OK) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%.1f", (double)value);
    return addEntry(section, key, buf, status);
  }

  DiagStatus overallStatus() const {
    DiagStatus worst = DiagStatus::OK;
    for (size_t i = 0; i < sectionCount_; ++i) {
      if (!sections_[i].valid)
        continue;
      if ((uint8_t)sections_[i].overallStatus > (uint8_t)worst)
        worst = sections_[i].overallStatus;
    }
    return worst;
  }

  size_t sectionCount() const { return sectionCount_; }

  const DiagSection *sectionAt(size_t i) const {
    return (i < sectionCount_ && sections_[i].valid) ? &sections_[i] : nullptr;
  }

  const DiagSection *sectionFor(const char *name) const {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < sectionCount_; ++i)
      if (strncmp(sections_[i].name, name, 31) == 0)
        return &sections_[i];
    return nullptr;
  }

  size_t errorCount() const {
    size_t n = 0;
    for (size_t i = 0; i < sectionCount_; ++i) {
      if (!sections_[i].valid)
        continue;
      for (size_t j = 0; j < sections_[i].entryCount; ++j)
        if (sections_[i].entries[j].status == DiagStatus::ERROR)
          ++n;
    }
    return n;
  }

  size_t warningCount() const {
    size_t n = 0;
    for (size_t i = 0; i < sectionCount_; ++i) {
      if (!sections_[i].valid)
        continue;
      for (size_t j = 0; j < sections_[i].entryCount; ++j)
        if (sections_[i].entries[j].status == DiagStatus::WARNING)
          ++n;
    }
    return n;
  }

  size_t exportJson(char *buf, size_t bufLen) const {
    if (!buf || bufLen < 32)
      return 0;
    size_t pos = 0;
    auto append = [&](const char *s) {
      while (*s && pos + 1 < bufLen)
        buf[pos++] = *s++;
    };
    append("{\"status\":");
    char tmp[16];
    snprintf(tmp, sizeof(tmp), "%u", (unsigned)overallStatus());
    append(tmp);
    append(",\"sections\":[");

    bool first = true;
    for (size_t i = 0; i < sectionCount_; ++i) {
      const DiagSection &sec = sections_[i];
      if (!sec.valid)
        continue;
      if (!first)
        append(",");
      first = false;

      char eName[72];
      jsonEscapeInto(eName, sizeof(eName), sec.name);
      char hdr[128];
      snprintf(hdr, sizeof(hdr), "{\"name\":\"%s\",\"status\":%u,\"entries\":[", eName,
               (unsigned)sec.overallStatus);
      append(hdr);

      for (size_t j = 0; j < sec.entryCount; ++j) {
        if (j > 0)
          append(",");
        char eKey[56], eVal[108];
        jsonEscapeInto(eKey, sizeof(eKey), sec.entries[j].key);
        jsonEscapeInto(eVal, sizeof(eVal), sec.entries[j].value);
        char entry[256];
        snprintf(entry, sizeof(entry), "{\"key\":\"%s\",\"value\":\"%s\",\"status\":%u}", eKey,
                 eVal, (unsigned)sec.entries[j].status);
        append(entry);
      }
      append("]}");
    }
    append("]}");
    buf[pos] = '\0';
    return pos;
  }

  void clear() {
    memset(sections_, 0, sizeof(sections_));
    sectionCount_ = 0;
  }

 private:
  DiagSection sections_[DR_MAX_SECTIONS] = {};
  size_t sectionCount_ = 0;

  DiagSection *findSection(const char *name) {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < sectionCount_; ++i)
      if (strncmp(sections_[i].name, name, 31) == 0)
        return &sections_[i];
    return nullptr;
  }
};
