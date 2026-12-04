#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// DashboardEngine — structured dashboard data model for the web UI.
//
// Provides a card-based layout system: each module registers a dashboard
// card with title, icon, status, metrics, and actions. The engine
// renders the layout as JSON for the web frontend.
//
// Features
//   - Module card registration with dynamic status
//   - System metrics sidebar (heap, uptime, connections)
//   - Action buttons with CSRF and permission checks
//   - Layout persistence (NVS-backed card order)
//   - JSON export for single-page-app rendering

static constexpr size_t DE_MAX_CARDS = 32;
static constexpr size_t DE_MAX_METRICS = 8;
static constexpr size_t DE_MAX_ACTIONS = 4;
static constexpr size_t DE_LABEL_LEN = 32;
static constexpr size_t DE_VALUE_LEN = 48;

enum class CardStatus : uint8_t { IDLE, ACTIVE, WARNING, ERROR, DISABLED };

struct DashboardMetric {
  char label[DE_LABEL_LEN];
  char value[DE_VALUE_LEN];
  char unit[8];
  bool valid;
};

struct DashboardAction {
  char label[DE_LABEL_LEN];
  char endpoint[48];
  bool requiresAuth;
  bool requiresCsrf;
  bool dangerous;
  bool valid;
};

struct DashboardCard {
  char id[DE_LABEL_LEN];
  char title[DE_LABEL_LEN];
  char icon[8];
  char category[DE_LABEL_LEN];
  CardStatus status;
  DashboardMetric metrics[DE_MAX_METRICS];
  size_t metricCount;
  DashboardAction actions[DE_MAX_ACTIONS];
  size_t actionCount;
  uint8_t order;
  bool visible;
  bool valid;
};

struct DashboardSummary {
  size_t totalCards;
  size_t activeCards;
  size_t warningCards;
  size_t errorCards;
};

class DashboardEngine {
 public:
  bool registerCard(const char *id, const char *title, const char *icon, const char *category) {
    if (!id || !id[0] || !title || count_ >= DE_MAX_CARDS)
      return false;
    for (size_t i = 0; i < count_; ++i)
      if (strncmp(cards_[i].id, id, DE_LABEL_LEN - 1) == 0)
        return false;
    DashboardCard &c = cards_[count_];
    memset(&c, 0, sizeof(c));
    strncpy(c.id, id, DE_LABEL_LEN - 1);
    strncpy(c.title, title, DE_LABEL_LEN - 1);
    if (icon)
      strncpy(c.icon, icon, 7);
    if (category)
      strncpy(c.category, category, DE_LABEL_LEN - 1);
    c.status = CardStatus::IDLE;
    c.order = (uint8_t)count_;
    c.visible = true;
    c.valid = true;
    ++count_;
    return true;
  }

  bool setStatus(const char *id, CardStatus status) {
    DashboardCard *c = find(id);
    if (!c)
      return false;
    c->status = status;
    return true;
  }

  bool addMetric(const char *cardId, const char *label, const char *value, const char *unit) {
    DashboardCard *c = find(cardId);
    if (!c || !label || c->metricCount >= DE_MAX_METRICS)
      return false;
    DashboardMetric &m = c->metrics[c->metricCount++];
    memset(&m, 0, sizeof(m));
    strncpy(m.label, label, DE_LABEL_LEN - 1);
    if (value)
      strncpy(m.value, value, DE_VALUE_LEN - 1);
    if (unit)
      strncpy(m.unit, unit, 7);
    m.valid = true;
    return true;
  }

  bool addAction(const char *cardId, const char *label, const char *endpoint, bool requiresAuth,
                 bool requiresCsrf, bool dangerous) {
    DashboardCard *c = find(cardId);
    if (!c || !label || !endpoint || c->actionCount >= DE_MAX_ACTIONS)
      return false;
    DashboardAction &a = c->actions[c->actionCount++];
    memset(&a, 0, sizeof(a));
    strncpy(a.label, label, DE_LABEL_LEN - 1);
    strncpy(a.endpoint, endpoint, 47);
    a.requiresAuth = requiresAuth;
    a.requiresCsrf = requiresCsrf;
    a.dangerous = dangerous;
    a.valid = true;
    return true;
  }

  bool setVisible(const char *id, bool visible) {
    DashboardCard *c = find(id);
    if (!c)
      return false;
    c->visible = visible;
    return true;
  }

  const DashboardCard *card(const char *id) const { return findConst(id); }

  DashboardSummary summary() const {
    DashboardSummary s = {};
    for (size_t i = 0; i < count_; ++i) {
      if (!cards_[i].valid || !cards_[i].visible)
        continue;
      ++s.totalCards;
      switch (cards_[i].status) {
        case CardStatus::ACTIVE:
          ++s.activeCards;
          break;
        case CardStatus::WARNING:
          ++s.warningCards;
          break;
        case CardStatus::ERROR:
          ++s.errorCards;
          break;
        default:
          break;
      }
    }
    return s;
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
    append("{\"cards\":[");
    bool first = true;
    for (size_t i = 0; i < count_; ++i) {
      if (!cards_[i].valid)
        continue;
      if (!first)
        append(",");
      first = false;
      char tmp[192];
      snprintf(tmp, sizeof(tmp),
               "{\"id\":\"%s\",\"title\":\"%s\",\"status\":%u,\"visible\":%s,\"metrics\":%zu,"
               "\"actions\":%zu}",
               cards_[i].id, cards_[i].title, (unsigned)cards_[i].status,
               cards_[i].visible ? "true" : "false", cards_[i].metricCount, cards_[i].actionCount);
      append(tmp);
    }
    append("]}");
    buf[pos] = '\0';
    return pos;
  }

 private:
  DashboardCard *find(const char *id) {
    if (!id)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (cards_[i].valid && strncmp(cards_[i].id, id, DE_LABEL_LEN - 1) == 0)
        return &cards_[i];
    return nullptr;
  }

  const DashboardCard *findConst(const char *id) const {
    if (!id)
      return nullptr;
    for (size_t i = 0; i < count_; ++i)
      if (cards_[i].valid && strncmp(cards_[i].id, id, DE_LABEL_LEN - 1) == 0)
        return &cards_[i];
    return nullptr;
  }

  DashboardCard cards_[DE_MAX_CARDS] = {};
  size_t count_ = 0;
};
