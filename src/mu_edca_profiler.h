#pragma once
// mu_edca_profiler.h — 802.11ax MU EDCA parameter set profiler.
// Passively captures MU EDCA Parameter Set elements from beacons and
// builds per-AP MU EDCA configuration profiles.
// Prefix: muep_

#include <Arduino.h>

#define MUEP_MAX_APS 20
#define MUEP_AC_COUNT 4

struct MuEdcaAc {
  uint8_t aifsn;
  uint8_t ecw_min;
  uint8_t ecw_max;
  uint8_t timer;  // MU EDCA Timer (in 8TU units)
  bool acm;
};

struct MuEdcaProfile {
  bool active;
  uint8_t bssid[6];
  char ssid[33];
  uint8_t ch;
  int8_t rssi;
  uint32_t last_seen;
  MuEdcaAc ac[MUEP_AC_COUNT];
  bool valid;
  uint8_t update_count;
};

static struct {
  MuEdcaProfile aps[MUEP_MAX_APS];
  uint8_t count;
  bool running;
} g_muep = {};

static bool muep_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static MuEdcaProfile *muep_find(const uint8_t *bssid) {
  for (int i = 0; i < MUEP_MAX_APS; i++)
    if (g_muep.aps[i].active && muep_mac_eq(g_muep.aps[i].bssid, bssid))
      return &g_muep.aps[i];
  return nullptr;
}

static MuEdcaProfile *muep_alloc(const uint8_t *bssid) {
  for (int i = 0; i < MUEP_MAX_APS; i++) {
    if (!g_muep.aps[i].active) {
      memset(&g_muep.aps[i], 0, sizeof(g_muep.aps[i]));
      g_muep.aps[i].active = true;
      memcpy(g_muep.aps[i].bssid, bssid, 6);
      g_muep.count++;
      return &g_muep.aps[i];
    }
  }
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < MUEP_MAX_APS; i++)
    if (g_muep.aps[i].last_seen < oldest) {
      oldest = g_muep.aps[i].last_seen;
      idx = i;
    }
  memset(&g_muep.aps[idx], 0, sizeof(g_muep.aps[0]));
  g_muep.aps[idx].active = true;
  memcpy(g_muep.aps[idx].bssid, bssid, 6);
  return &g_muep.aps[idx];
}

// MU EDCA Parameter Set element (Extension ID=38, in Extension element ID=255)
// Format: QoS Info(1) + 4×AC records(4 bytes each)
// Each AC record: ACI/AIFSN(1) + ECWmin/max(1) + MU EDCA Timer(1) + Reserved(1)
static void muep_parse(MuEdcaProfile *p, const uint8_t *data, uint8_t len) {
  if (len < 17)
    return;
  p->valid = true;
  p->update_count = data[0] & 0x0f;

  for (int i = 0; i < 4; i++) {
    int offset = 1 + i * 4;
    uint8_t aci_aifsn = data[offset];
    uint8_t ecw = data[offset + 1];
    uint8_t timer = data[offset + 2];
    int ac_idx = (aci_aifsn >> 5) & 0x03;
    if (ac_idx < MUEP_AC_COUNT) {
      p->ac[ac_idx].aifsn = aci_aifsn & 0x0f;
      p->ac[ac_idx].acm = (aci_aifsn >> 4) & 1;
      p->ac[ac_idx].ecw_min = ecw & 0x0f;
      p->ac[ac_idx].ecw_max = (ecw >> 4) & 0x0f;
      p->ac[ac_idx].timer = timer;
    }
  }
}

void muep_ingest_frame(const uint8_t *payload, int payload_len, const uint8_t *bssid, int8_t rssi,
                       uint8_t ch) {
  if (!g_muep.running || payload_len < 12)
    return;
  MuEdcaProfile *p = muep_find(bssid);
  if (!p)
    p = muep_alloc(bssid);
  if (!p)
    return;
  p->ch = ch;
  p->rssi = rssi;
  p->last_seen = millis() / 1000;

  int offset = 12;
  while (offset + 2 <= payload_len) {
    uint8_t eid = payload[offset], elen = payload[offset + 1];
    if (offset + 2 + elen > payload_len)
      break;
    const uint8_t *ed = payload + offset + 2;
    if (eid == 0 && elen <= 32) {
      memcpy(p->ssid, ed, elen);
      p->ssid[elen] = 0;
    } else if (eid == 255 && elen >= 2 && ed[0] == 38)
      muep_parse(p, ed + 1, elen - 1);
    offset += 2 + elen;
  }
}

static void muep_routes() {
  extern WebServer server;
  server.on("/api/mu_edca/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_muep.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mu_edca/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_muep.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mu_edca/all", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String s = "{\"count\":" + String(g_muep.count) + ",\"records\":[";
    bool first = true;
    for (int i = 0; i < MUEP_MAX_APS; i++) {
      MuEdcaProfile &p = g_muep.aps[i];
      if (!p.active || !p.valid)
        continue;
      if (!first)
        s += ",";
      first = false;
      char mac[18];
      snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X", p.bssid[0], p.bssid[1],
               p.bssid[2], p.bssid[3], p.bssid[4], p.bssid[5]);
      s += "{\"bssid\":\"" + String(mac) + "\"";
      s += ",\"ssid\":\"" + String(p.ssid) + "\"";
      s += ",\"ch\":" + String(p.ch);
      s += ",\"update_count\":" + String(p.update_count);
      s += ",\"be_aifsn\":" + String(p.ac[0].aifsn);
      s += ",\"be_timer\":" + String(p.ac[0].timer);
      s += ",\"vo_aifsn\":" + String(p.ac[3].aifsn);
      s += ",\"vo_timer\":" + String(p.ac[3].timer) + "}";
    }
    s += "]}";
    server.send(200, "application/json", s);
  });
  server.on("/api/mu_edca/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_muep, 0, sizeof(g_muep));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
