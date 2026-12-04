#pragma once
// txop_tracker.h — TXOP (Transmission Opportunity) duration profiler.
// Monitors per-client TXOP allocations from observed QoS Data frames to
// profile congestion and detect excessive TXOP holders.
// Prefix: txop_

#include <Arduino.h>

#define TXOP_MAX_CLIENTS 24

struct TxopEntry {
  bool active;
  uint8_t mac[6];
  uint32_t txop_count;
  uint64_t total_duration_us;
  uint32_t max_txop_us;
  uint32_t min_txop_us;
  uint32_t last_seen;
  uint8_t last_tid;  // last seen TID for this client
  uint8_t last_ch;
};

static struct {
  TxopEntry clients[TXOP_MAX_CLIENTS];
  uint8_t count;
  uint32_t total_txops;
  bool running;
} g_txop = {};

static bool txop_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static TxopEntry *txop_find(const uint8_t *mac) {
  for (int i = 0; i < TXOP_MAX_CLIENTS; i++)
    if (g_txop.clients[i].active && txop_mac_eq(g_txop.clients[i].mac, mac))
      return &g_txop.clients[i];
  return nullptr;
}

static TxopEntry *txop_alloc(const uint8_t *mac) {
  for (int i = 0; i < TXOP_MAX_CLIENTS; i++) {
    if (!g_txop.clients[i].active) {
      memset(&g_txop.clients[i], 0, sizeof(g_txop.clients[i]));
      g_txop.clients[i].active = true;
      g_txop.clients[i].min_txop_us = UINT32_MAX;
      memcpy(g_txop.clients[i].mac, mac, 6);
      g_txop.count++;
      return &g_txop.clients[i];
    }
  }
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < TXOP_MAX_CLIENTS; i++)
    if (g_txop.clients[i].last_seen < oldest) {
      oldest = g_txop.clients[i].last_seen;
      idx = i;
    }
  memset(&g_txop.clients[idx], 0, sizeof(g_txop.clients[0]));
  g_txop.clients[idx].active = true;
  g_txop.clients[idx].min_txop_us = UINT32_MAX;
  memcpy(g_txop.clients[idx].mac, mac, 6);
  return &g_txop.clients[idx];
}

// Extract TXOP duration from QoS Control field Duration sub-field
// QoS Control field (2 bytes at offset 24 of data frame):
// Bits 0-3: TID, bit 4: EOSP, bits 5-6: Ack Policy, bit 7: A-MSDU Present
// Duration bits: in some frames the Duration/ID field gives TXOP in µs
void txop_ingest_data(const uint8_t *frame, int len, uint8_t ch) {
  if (!g_txop.running || len < 26)
    return;
  uint8_t type = (frame[0] >> 2) & 0x03;
  uint8_t subtype = (frame[0] >> 4) & 0x0f;
  if (type != 2)
    return;                          // data only
  bool qos = (subtype & 0x08) != 0;  // bit 3 of subtype = QoS

  // Duration/ID field (bytes 2-3): when bit 15 = 0, it's TXOP duration in µs
  uint16_t dur_id = (uint16_t)(frame[2] | ((uint16_t)frame[3] << 8));
  bool is_cfp = (dur_id >> 15) & 1;
  uint32_t dur_us = is_cfp ? 0 : (uint32_t)(dur_id & 0x7fff);

  // Source MAC at offset 10 for data frames (from-DS=0, to-DS=1 layout)
  // Address layout depends on To-DS / From-DS bits
  bool to_ds = (frame[1] >> 0) & 1;
  bool from_ds = (frame[1] >> 1) & 1;
  const uint8_t *src = nullptr;
  if (!to_ds && !from_ds)
    src = frame + 10;  // STA→STA
  else if (to_ds && !from_ds)
    src = frame + 10;  // STA→AP (SA)
  else if (!to_ds && from_ds)
    src = frame + 16;  // AP→STA (SA)
  if (!src)
    return;

  TxopEntry *e = txop_find(src);
  if (!e)
    e = txop_alloc(src);
  if (!e)
    return;

  if (dur_us > 0) {
    e->txop_count++;
    e->total_duration_us += dur_us;
    if (dur_us > e->max_txop_us)
      e->max_txop_us = dur_us;
    if (dur_us < e->min_txop_us)
      e->min_txop_us = dur_us;
    g_txop.total_txops++;
  }
  e->last_seen = millis() / 1000;
  e->last_ch = ch;
  if (qos && len >= 27)
    e->last_tid = frame[24] & 0x0f;
}

static String txop_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static void txop_routes() {
  extern WebServer server;
  server.on("/api/txop/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_txop.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/txop/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_txop.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/txop/all", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String s = "{\"clients\":" + String(g_txop.count);
    s += ",\"total_txops\":" + String(g_txop.total_txops);
    s += ",\"records\":[";
    bool first = true;
    for (int i = 0; i < TXOP_MAX_CLIENTS; i++) {
      TxopEntry &e = g_txop.clients[i];
      if (!e.active)
        continue;
      if (!first)
        s += ",";
      first = false;
      uint32_t avg_us = e.txop_count ? (uint32_t)(e.total_duration_us / e.txop_count) : 0;
      s += "{\"mac\":\"" + txop_mac_str(e.mac) + "\"";
      s += ",\"count\":" + String(e.txop_count);
      s += ",\"avg_us\":" + String(avg_us);
      s += ",\"max_us\":" + String(e.max_txop_us);
      s += ",\"min_us\":" + String(e.min_txop_us == UINT32_MAX ? 0 : e.min_txop_us);
      s += ",\"last_tid\":" + String(e.last_tid) + "}";
    }
    s += "]}";
    server.send(200, "application/json", s);
  });
  server.on("/api/txop/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_txop, 0, sizeof(g_txop));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
