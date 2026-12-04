#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// QualityPortal — public quality metrics and scoring system.
//
// Collects and aggregates quality metrics across the firmware:
// test coverage, build health, security audit results, documentation
// completeness, and user-reported issues.  Computes a composite
// quality score and exports it for the public quality dashboard.

static constexpr size_t QP_MAX_METRICS = 16;
static constexpr size_t QP_MAX_BADGES = 8;
static constexpr size_t QP_NAME_LEN = 32;
static constexpr size_t QP_DESC_LEN = 64;

enum class MetricCategory : uint8_t { TESTING, SECURITY, RELIABILITY, DOCUMENTATION, BUILD };

enum class BadgeLevel : uint8_t { NONE, BRONZE, SILVER, GOLD, PLATINUM };

struct QualityMetric {
  char name[QP_NAME_LEN];
  char description[QP_DESC_LEN];
  MetricCategory category;
  float value;
  float target;
  float weight;
  bool valid;
};

struct QualityBadge {
  char name[QP_NAME_LEN];
  BadgeLevel level;
  char criteria[QP_DESC_LEN];
  bool earned;
  bool valid;
};

struct QualityScore {
  float overall;
  float testing;
  float security;
  float reliability;
  float documentation;
  float build;
  size_t badgesEarned;
  size_t totalBadges;
};

class QualityPortal {
 public:
  bool addMetric(const char *name, const char *desc, MetricCategory cat, float value, float target,
                 float weight) {
    if (!name || !name[0] || metricCount_ >= QP_MAX_METRICS)
      return false;
    QualityMetric &m = metrics_[metricCount_++];
    memset(&m, 0, sizeof(m));
    strncpy(m.name, name, QP_NAME_LEN - 1);
    if (desc)
      strncpy(m.description, desc, QP_DESC_LEN - 1);
    m.category = cat;
    m.value = value;
    m.target = target;
    m.weight = weight;
    m.valid = true;
    return true;
  }

  bool updateMetric(const char *name, float value) {
    QualityMetric *m = findMetric(name);
    if (!m)
      return false;
    m->value = value;
    return true;
  }

  bool addBadge(const char *name, const char *criteria, BadgeLevel level) {
    if (!name || !name[0] || badgeCount_ >= QP_MAX_BADGES)
      return false;
    QualityBadge &b = badges_[badgeCount_++];
    memset(&b, 0, sizeof(b));
    strncpy(b.name, name, QP_NAME_LEN - 1);
    if (criteria)
      strncpy(b.criteria, criteria, QP_DESC_LEN - 1);
    b.level = level;
    b.earned = false;
    b.valid = true;
    return true;
  }

  bool awardBadge(const char *name) {
    for (size_t i = 0; i < badgeCount_; ++i) {
      if (badges_[i].valid && strncmp(badges_[i].name, name, QP_NAME_LEN - 1) == 0) {
        badges_[i].earned = true;
        return true;
      }
    }
    return false;
  }

  QualityScore computeScore() const {
    QualityScore s = {};
    float totalWeight[5] = {};
    float weightedSum[5] = {};

    for (size_t i = 0; i < metricCount_; ++i) {
      if (!metrics_[i].valid)
        continue;
      float ratio = metrics_[i].target > 0 ? metrics_[i].value / metrics_[i].target : 0;
      if (ratio > 1.0f)
        ratio = 1.0f;
      size_t cat = (size_t)metrics_[i].category;
      if (cat < 5) {
        weightedSum[cat] += ratio * metrics_[i].weight;
        totalWeight[cat] += metrics_[i].weight;
      }
    }

    s.testing = totalWeight[0] > 0 ? (weightedSum[0] / totalWeight[0]) * 100 : 0;
    s.security = totalWeight[1] > 0 ? (weightedSum[1] / totalWeight[1]) * 100 : 0;
    s.reliability = totalWeight[2] > 0 ? (weightedSum[2] / totalWeight[2]) * 100 : 0;
    s.documentation = totalWeight[3] > 0 ? (weightedSum[3] / totalWeight[3]) * 100 : 0;
    s.build = totalWeight[4] > 0 ? (weightedSum[4] / totalWeight[4]) * 100 : 0;

    float allWeight = 0, allSum = 0;
    for (size_t i = 0; i < 5; ++i) {
      allSum += weightedSum[i];
      allWeight += totalWeight[i];
    }
    s.overall = allWeight > 0 ? (allSum / allWeight) * 100 : 0;

    s.totalBadges = badgeCount_;
    for (size_t i = 0; i < badgeCount_; ++i)
      if (badges_[i].valid && badges_[i].earned)
        ++s.badgesEarned;

    return s;
  }

  size_t metricCount() const { return metricCount_; }
  size_t badgeCount() const { return badgeCount_; }

  const QualityMetric *metricAt(size_t i) const {
    return (i < metricCount_ && metrics_[i].valid) ? &metrics_[i] : nullptr;
  }

  size_t exportJson(char *buf, size_t bufLen) const {
    if (!buf || bufLen < 16)
      return 0;
    QualityScore s = computeScore();
    size_t pos = 0;
    auto append = [&](const char *str) {
      while (*str && pos + 1 < bufLen)
        buf[pos++] = *str++;
    };
    char tmp[256];
    snprintf(tmp, sizeof(tmp),
             "{\"overall\":%.1f,\"testing\":%.1f,\"security\":%.1f,\"reliability\":%.1f,"
             "\"docs\":%.1f,\"build\":%.1f,\"badges\":%zu,\"totalBadges\":%zu}",
             (double)s.overall, (double)s.testing, (double)s.security, (double)s.reliability,
             (double)s.documentation, (double)s.build, s.badgesEarned, s.totalBadges);
    append(tmp);
    buf[pos] = '\0';
    return pos;
  }

 private:
  QualityMetric *findMetric(const char *name) {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < metricCount_; ++i)
      if (metrics_[i].valid && strncmp(metrics_[i].name, name, QP_NAME_LEN - 1) == 0)
        return &metrics_[i];
    return nullptr;
  }

  QualityMetric metrics_[QP_MAX_METRICS] = {};
  size_t metricCount_ = 0;
  QualityBadge badges_[QP_MAX_BADGES] = {};
  size_t badgeCount_ = 0;
};
