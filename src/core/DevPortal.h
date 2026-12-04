#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// DevPortal — developer portal data model for the module ecosystem.
//
// Tracks published modules in a local registry with metadata, version
// history, compatibility declarations, and quality scores.  Provides
// search, dependency resolution, and compatibility checking for the
// module marketplace.

static constexpr size_t DP_MAX_MODULES = 32;
static constexpr size_t DP_MAX_VERSIONS = 8;
static constexpr size_t DP_MAX_TAGS = 6;
static constexpr size_t DP_NAME_LEN = 32;
static constexpr size_t DP_DESC_LEN = 128;
static constexpr size_t DP_TAG_LEN = 16;
static constexpr size_t DP_VER_LEN = 16;

struct ModuleVersion {
  char version[DP_VER_LEN];
  uint32_t releaseTimestamp;
  uint32_t downloads;
  bool stable;
  bool valid;
};

struct PortalModule {
  char name[DP_NAME_LEN];
  char author[DP_NAME_LEN];
  char description[DP_DESC_LEN];
  char category[DP_NAME_LEN];
  char tags[DP_MAX_TAGS][DP_TAG_LEN];
  size_t tagCount;
  ModuleVersion versions[DP_MAX_VERSIONS];
  size_t versionCount;
  uint32_t totalDownloads;
  float qualityScore;
  bool verified;
  bool valid;
};

struct SearchResult {
  const PortalModule *module;
  float relevance;
};

class DevPortal {
 public:
  bool publishModule(const char *name, const char *author, const char *description,
                     const char *category) {
    if (!name || !name[0] || !author || count_ >= DP_MAX_MODULES)
      return false;
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(modules_[i].name, name, DP_NAME_LEN - 1) == 0)
        return false;
    PortalModule &m = modules_[count_++];
    memset(&m, 0, sizeof(m));
    strncpy(m.name, name, DP_NAME_LEN - 1);
    strncpy(m.author, author, DP_NAME_LEN - 1);
    if (description)
      strncpy(m.description, description, DP_DESC_LEN - 1);
    if (category)
      strncpy(m.category, category, DP_NAME_LEN - 1);
    m.valid = true;
    return true;
  }

  bool addVersion(const char *name, const char *version, bool stable, uint32_t timestamp) {
    PortalModule *m = find(name);
    if (!m || !version || m->versionCount >= DP_MAX_VERSIONS)
      return false;
    ModuleVersion &v = m->versions[m->versionCount++];
    memset(&v, 0, sizeof(v));
    strncpy(v.version, version, DP_VER_LEN - 1);
    v.stable = stable;
    v.releaseTimestamp = timestamp;
    v.valid = true;
    return true;
  }

  bool addTag(const char *name, const char *tag) {
    PortalModule *m = find(name);
    if (!m || !tag || m->tagCount >= DP_MAX_TAGS)
      return false;
    strncpy(m->tags[m->tagCount++], tag, DP_TAG_LEN - 1);
    return true;
  }

  bool setQualityScore(const char *name, float score) {
    PortalModule *m = find(name);
    if (!m || score < 0.0f || score > 100.0f)
      return false;
    m->qualityScore = score;
    return true;
  }

  bool setVerified(const char *name, bool verified) {
    PortalModule *m = find(name);
    if (!m)
      return false;
    m->verified = verified;
    return true;
  }

  bool recordDownload(const char *name) {
    PortalModule *m = find(name);
    if (!m)
      return false;
    ++m->totalDownloads;
    if (m->versionCount > 0)
      ++m->versions[m->versionCount - 1].downloads;
    return true;
  }

  size_t search(const char *query, SearchResult *results, size_t maxResults) const {
    if (!query || !results)
      return 0;
    size_t n = 0;
    size_t queryLen = strlen(query);
    for (size_t i = 0; i < count_ && n < maxResults; ++i) {
      if (!modules_[i].valid)
        continue;
      float relevance = 0.0f;
      if (caseInsensitiveContains(modules_[i].name, query, queryLen))
        relevance = 1.0f;
      else if (caseInsensitiveContains(modules_[i].description, query, queryLen))
        relevance = 0.5f;
      else if (caseInsensitiveContains(modules_[i].category, query, queryLen))
        relevance = 0.3f;
      else {
        for (size_t t = 0; t < modules_[i].tagCount; ++t) {
          if (caseInsensitiveContains(modules_[i].tags[t], query, queryLen)) {
            relevance = 0.4f;
            break;
          }
        }
      }
      if (relevance > 0.0f)
        results[n++] = {&modules_[i], relevance};
    }
    return n;
  }

  size_t listByCategory(const char *category, const PortalModule **out, size_t maxOut) const {
    if (!category || !out)
      return 0;
    size_t n = 0;
    for (size_t i = 0; i < count_ && n < maxOut; ++i) {
      if (!modules_[i].valid)
        continue;
      if (strncmp(modules_[i].category, category, DP_NAME_LEN - 1) == 0)
        out[n++] = &modules_[i];
    }
    return n;
  }

  const PortalModule *lookup(const char *name) const { return findConst(name); }

  size_t count() const { return count_; }
  size_t verifiedCount() const {
    size_t n = 0;
    for (size_t i = 0; i < count_; ++i)
      if (modules_[i].valid && modules_[i].verified)
        ++n;
    return n;
  }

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
      if (!modules_[i].valid)
        continue;
      if (!first)
        append(",");
      first = false;
      char tmp[192];
      snprintf(tmp, sizeof(tmp),
               "{\"name\":\"%s\",\"author\":\"%s\",\"versions\":%zu,\"downloads\":%u,\"quality\":%."
               "1f,\"verified\":%s}",
               modules_[i].name, modules_[i].author, modules_[i].versionCount,
               modules_[i].totalDownloads, (double)modules_[i].qualityScore,
               modules_[i].verified ? "true" : "false");
      append(tmp);
    }
    append("]}");
    buf[pos] = '\0';
    return pos;
  }

 private:
  static bool caseInsensitiveContains(const char *haystack, const char *needle, size_t needleLen) {
    if (!haystack || !needle || needleLen == 0)
      return false;
    size_t hLen = strlen(haystack);
    if (needleLen > hLen)
      return false;
    for (size_t i = 0; i <= hLen - needleLen; ++i) {
      bool match = true;
      for (size_t j = 0; j < needleLen; ++j) {
        char h = haystack[i + j];
        char n = needle[j];
        if (h >= 'A' && h <= 'Z')
          h += 32;
        if (n >= 'A' && n <= 'Z')
          n += 32;
        if (h != n) {
          match = false;
          break;
        }
      }
      if (match)
        return true;
    }
    return false;
  }

  PortalModule *find(const char *name) {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (modules_[i].valid && strncmp(modules_[i].name, name, DP_NAME_LEN - 1) == 0)
        return &modules_[i];
    return nullptr;
  }

  const PortalModule *findConst(const char *name) const {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (modules_[i].valid && strncmp(modules_[i].name, name, DP_NAME_LEN - 1) == 0)
        return &modules_[i];
    return nullptr;
  }

  PortalModule modules_[DP_MAX_MODULES] = {};
  size_t count_ = 0;
};
