#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// ResourceBudget — per-module resource tracking and enforcement.
//
// Each module declares resource limits (stack, heap, NVS, CPU time).
// The budget tracker records usage samples and enforces soft and hard
// limits. Soft-limit violations trigger warnings; hard-limit violations
// can trigger shutdown.
//
// Usage
//   ResourceBudget<8> budget;
//   budget.registerModule("wifi_scanner", {.heapLimit = 8192, .stackLimit = 4096});
//   budget.recordUsage("wifi_scanner", {.heapUsed = 4000, .stackUsed = 2048});
//   if (budget.isOverBudget("wifi_scanner")) { ... }

static constexpr size_t RB_NAME_LEN = 32;

struct ResourceLimits {
  uint32_t heapLimit = 0;
  uint32_t stackLimit = 0;
  uint32_t nvsLimit = 0;
  uint32_t cpuTimeLimitMs = 0;
  float softLimitRatio = 0.8f;
};

struct ResourceUsage {
  uint32_t heapUsed = 0;
  uint32_t stackUsed = 0;
  uint32_t nvsUsed = 0;
  uint32_t cpuTimeMs = 0;
};

enum class BudgetStatus : uint8_t { OK, SOFT_LIMIT, HARD_LIMIT };

struct BudgetEntry {
  char name[RB_NAME_LEN];
  ResourceLimits limits;
  ResourceUsage usage;
  ResourceUsage peak;
  uint32_t sampleCount;
  uint32_t violationCount;
  bool valid;
};

struct BudgetSummary {
  size_t totalModules;
  size_t withinBudget;
  size_t softViolations;
  size_t hardViolations;
  uint32_t totalHeapUsed;
  uint32_t totalHeapBudget;
};

template <size_t N>
class ResourceBudget {
 public:
  bool registerModule(const char *name, const ResourceLimits &limits) {
    if (!name || !name[0] || count_ >= N)
      return false;
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(entries_[i].name, name, RB_NAME_LEN - 1) == 0)
        return false;
    BudgetEntry &e = entries_[count_++];
    memset(&e, 0, sizeof(e));
    strncpy(e.name, name, RB_NAME_LEN - 1);
    e.limits = limits;
    e.valid = true;
    return true;
  }

  bool recordUsage(const char *name, const ResourceUsage &usage) {
    BudgetEntry *e = find(name);
    if (!e)
      return false;
    e->usage = usage;
    ++e->sampleCount;
    if (usage.heapUsed > e->peak.heapUsed)
      e->peak.heapUsed = usage.heapUsed;
    if (usage.stackUsed > e->peak.stackUsed)
      e->peak.stackUsed = usage.stackUsed;
    if (usage.nvsUsed > e->peak.nvsUsed)
      e->peak.nvsUsed = usage.nvsUsed;
    if (usage.cpuTimeMs > e->peak.cpuTimeMs)
      e->peak.cpuTimeMs = usage.cpuTimeMs;
    if (status(name) == BudgetStatus::HARD_LIMIT)
      ++e->violationCount;
    return true;
  }

  BudgetStatus status(const char *name) const {
    const BudgetEntry *e = findConst(name);
    if (!e)
      return BudgetStatus::OK;
    if (isHardViolation(*e))
      return BudgetStatus::HARD_LIMIT;
    if (isSoftViolation(*e))
      return BudgetStatus::SOFT_LIMIT;
    return BudgetStatus::OK;
  }

  bool isOverBudget(const char *name) const { return status(name) == BudgetStatus::HARD_LIMIT; }

  bool isNearBudget(const char *name) const {
    BudgetStatus s = status(name);
    return s == BudgetStatus::SOFT_LIMIT || s == BudgetStatus::HARD_LIMIT;
  }

  const ResourceUsage *currentUsage(const char *name) const {
    const BudgetEntry *e = findConst(name);
    return e ? &e->usage : nullptr;
  }

  const ResourceUsage *peakUsage(const char *name) const {
    const BudgetEntry *e = findConst(name);
    return e ? &e->peak : nullptr;
  }

  uint32_t violationCount(const char *name) const {
    const BudgetEntry *e = findConst(name);
    return e ? e->violationCount : 0;
  }

  BudgetSummary summary() const {
    BudgetSummary s = {};
    s.totalModules = count_;
    for (size_t i = 0; i < count_; ++i) {
      if (!entries_[i].valid)
        continue;
      s.totalHeapUsed += entries_[i].usage.heapUsed;
      s.totalHeapBudget += entries_[i].limits.heapLimit;
      if (isHardViolation(entries_[i]))
        ++s.hardViolations;
      else if (isSoftViolation(entries_[i]))
        ++s.softViolations;
      else
        ++s.withinBudget;
    }
    return s;
  }

  size_t findOverBudget(const char **out, size_t maxOut) const {
    size_t n = 0;
    for (size_t i = 0; i < count_ && n < maxOut; ++i) {
      if (!entries_[i].valid)
        continue;
      if (isHardViolation(entries_[i]))
        out[n++] = entries_[i].name;
    }
    return n;
  }

  size_t count() const { return count_; }

  size_t exportJson(char *buf, size_t bufLen) const {
    if (!buf || bufLen < 16)
      return 0;
    size_t pos = 0;
    auto append = [&](const char *s) {
      while (*s && pos + 1 < bufLen)
        buf[pos++] = *s++;
    };
    append("{\"modules\":[");
    bool first = true;
    for (size_t i = 0; i < count_; ++i) {
      if (!entries_[i].valid)
        continue;
      if (!first)
        append(",");
      first = false;
      char tmp[192];
      snprintf(tmp, sizeof(tmp),
               "{\"name\":\"%s\",\"heap\":%u,\"heapLimit\":%u,\"stack\":%u,\"stackLimit\":%u,"
               "\"status\":%u}",
               entries_[i].name, entries_[i].usage.heapUsed, entries_[i].limits.heapLimit,
               entries_[i].usage.stackUsed, entries_[i].limits.stackLimit,
               (unsigned)statusOf(entries_[i]));
      append(tmp);
    }
    append("]}");
    buf[pos] = '\0';
    return pos;
  }

 private:
  BudgetEntry *find(const char *name) {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (entries_[i].valid && strncmp(entries_[i].name, name, RB_NAME_LEN - 1) == 0)
        return &entries_[i];
    return nullptr;
  }

  const BudgetEntry *findConst(const char *name) const {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (entries_[i].valid && strncmp(entries_[i].name, name, RB_NAME_LEN - 1) == 0)
        return &entries_[i];
    return nullptr;
  }

  static bool exceedsLimit(uint32_t used, uint32_t limit) { return limit > 0 && used > limit; }

  static bool exceedsSoft(uint32_t used, uint32_t limit, float ratio) {
    return limit > 0 && used > (uint32_t)(limit * ratio);
  }

  static bool isHardViolation(const BudgetEntry &e) {
    return exceedsLimit(e.usage.heapUsed, e.limits.heapLimit) ||
           exceedsLimit(e.usage.stackUsed, e.limits.stackLimit) ||
           exceedsLimit(e.usage.nvsUsed, e.limits.nvsLimit) ||
           exceedsLimit(e.usage.cpuTimeMs, e.limits.cpuTimeLimitMs);
  }

  static bool isSoftViolation(const BudgetEntry &e) {
    return exceedsSoft(e.usage.heapUsed, e.limits.heapLimit, e.limits.softLimitRatio) ||
           exceedsSoft(e.usage.stackUsed, e.limits.stackLimit, e.limits.softLimitRatio) ||
           exceedsSoft(e.usage.nvsUsed, e.limits.nvsLimit, e.limits.softLimitRatio) ||
           exceedsSoft(e.usage.cpuTimeMs, e.limits.cpuTimeLimitMs, e.limits.softLimitRatio);
  }

  static BudgetStatus statusOf(const BudgetEntry &e) {
    if (isHardViolation(e))
      return BudgetStatus::HARD_LIMIT;
    if (isSoftViolation(e))
      return BudgetStatus::SOFT_LIMIT;
    return BudgetStatus::OK;
  }

  BudgetEntry entries_[N] = {};
  size_t count_ = 0;
};
