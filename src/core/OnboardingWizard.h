#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// OnboardingWizard — guided first-boot and setup experience.
//
// Tracks setup progress through discrete steps: WiFi configuration,
// password change, firmware update check, module selection, and
// security hardening.  Steps can be skipped, completed, or failed,
// and the wizard reports overall readiness.

static constexpr size_t OW_MAX_STEPS = 12;
static constexpr size_t OW_STEP_LEN = 32;
static constexpr size_t OW_DESC_LEN = 80;

enum class SetupStepStatus : uint8_t { PENDING, IN_PROGRESS, COMPLETED, SKIPPED, FAILED };

struct SetupStep {
  char id[OW_STEP_LEN];
  char title[OW_STEP_LEN];
  char description[OW_DESC_LEN];
  SetupStepStatus status;
  bool required;
  uint8_t order;
  bool valid;
};

struct SetupProgress {
  size_t totalSteps;
  size_t completedSteps;
  size_t skippedSteps;
  size_t failedSteps;
  size_t pendingSteps;
  uint8_t percentComplete;
  bool allRequiredDone;
};

class OnboardingWizard {
 public:
  bool addStep(const char *id, const char *title, const char *desc, bool required) {
    if (!id || !id[0] || !title || count_ >= OW_MAX_STEPS)
      return false;
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(steps_[i].id, id, OW_STEP_LEN - 1) == 0)
        return false;
    SetupStep &s = steps_[count_];
    memset(&s, 0, sizeof(s));
    strncpy(s.id, id, OW_STEP_LEN - 1);
    strncpy(s.title, title, OW_STEP_LEN - 1);
    if (desc)
      strncpy(s.description, desc, OW_DESC_LEN - 1);
    s.required = required;
    s.status = SetupStepStatus::PENDING;
    s.order = (uint8_t)count_;
    s.valid = true;
    ++count_;
    return true;
  }

  bool startStep(const char *id) { return setStatus(id, SetupStepStatus::IN_PROGRESS); }

  bool completeStep(const char *id) { return setStatus(id, SetupStepStatus::COMPLETED); }

  bool skipStep(const char *id) {
    SetupStep *s = find(id);
    if (!s)
      return false;
    if (s->required)
      return false;
    s->status = SetupStepStatus::SKIPPED;
    return true;
  }

  bool failStep(const char *id) { return setStatus(id, SetupStepStatus::FAILED); }

  bool resetStep(const char *id) { return setStatus(id, SetupStepStatus::PENDING); }

  void resetAll() {
    for (size_t i = 0; i < count_; ++i)
      if (steps_[i].valid)
        steps_[i].status = SetupStepStatus::PENDING;
  }

  SetupProgress progress() const {
    SetupProgress p = {};
    p.totalSteps = count_;
    bool allReq = true;
    for (size_t i = 0; i < count_; ++i) {
      if (!steps_[i].valid)
        continue;
      switch (steps_[i].status) {
        case SetupStepStatus::COMPLETED:
          ++p.completedSteps;
          break;
        case SetupStepStatus::SKIPPED:
          ++p.skippedSteps;
          break;
        case SetupStepStatus::FAILED:
          ++p.failedSteps;
          if (steps_[i].required)
            allReq = false;
          break;
        default:
          ++p.pendingSteps;
          if (steps_[i].required)
            allReq = false;
          break;
      }
    }
    p.allRequiredDone = allReq;
    if (count_ > 0)
      p.percentComplete = (uint8_t)((p.completedSteps + p.skippedSteps) * 100 / count_);
    return p;
  }

  const SetupStep *currentStep() const {
    for (size_t i = 0; i < count_; ++i) {
      if (!steps_[i].valid)
        continue;
      if (steps_[i].status == SetupStepStatus::IN_PROGRESS)
        return &steps_[i];
    }
    for (size_t i = 0; i < count_; ++i) {
      if (!steps_[i].valid)
        continue;
      if (steps_[i].status == SetupStepStatus::PENDING)
        return &steps_[i];
    }
    return nullptr;
  }

  const SetupStep *stepAt(size_t i) const {
    return (i < count_ && steps_[i].valid) ? &steps_[i] : nullptr;
  }

  size_t count() const { return count_; }

  bool isComplete() const { return progress().allRequiredDone && progress().pendingSteps == 0; }

  size_t exportJson(char *buf, size_t bufLen) const {
    if (!buf || bufLen < 16)
      return 0;
    size_t pos = 0;
    auto append = [&](const char *s) {
      while (*s && pos + 1 < bufLen)
        buf[pos++] = *s++;
    };
    SetupProgress p = progress();
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "{\"progress\":%u,\"complete\":%s,\"steps\":[", p.percentComplete,
             p.allRequiredDone ? "true" : "false");
    append(tmp);
    bool first = true;
    for (size_t i = 0; i < count_; ++i) {
      if (!steps_[i].valid)
        continue;
      if (!first)
        append(",");
      first = false;
      snprintf(tmp, sizeof(tmp), "{\"id\":\"%s\",\"status\":%u,\"required\":%s}", steps_[i].id,
               (unsigned)steps_[i].status, steps_[i].required ? "true" : "false");
      append(tmp);
    }
    append("]}");
    buf[pos] = '\0';
    return pos;
  }

 private:
  bool setStatus(const char *id, SetupStepStatus status) {
    SetupStep *s = find(id);
    if (!s)
      return false;
    s->status = status;
    return true;
  }

  SetupStep *find(const char *id) {
    if (!id)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (steps_[i].valid && strncmp(steps_[i].id, id, OW_STEP_LEN - 1) == 0)
        return &steps_[i];
    return nullptr;
  }

  SetupStep steps_[OW_MAX_STEPS] = {};
  size_t count_ = 0;
};
