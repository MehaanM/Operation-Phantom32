#pragma once
// spatial_reuse.h — 802.11ax Spatial Reuse parameter set analyzer.
// Passively captures SR Parameter Set elements and builds per-AP spatial
// reuse profiles including OBSS PD threshold analysis.
// Prefix: sr_

#include <Arduino.h>

#define SR_MAX_APS 20

struct SrRecord {
  bool active;
  uint8_t bssid[6];
  char ssid[33];
  uint8_t ch;
  int8_t rssi;
  uint32_t last_seen;

  bool sr_valid;
  uint8_t sr_control;                 // SR Control byte
  bool srg_obss_pd_allowed;           // SRG OBSS PD SR Allowed
  bool non_srg_obss_pd_sr;            // Non-SRG OBSS PD SR Allowed
  bool psr_disallowed;                // PSR Disallowed
  int8_t non_srg_obss_pd_max_offset;  // in dB, signed offset from -82 dBm
  int8_t srg_obss_pd_min_offset;
  int8_t srg_obss_pd_max_offset;
  uint8_t srg_bss_color_bitmap[8];
  uint8_t srg_partial_bssid_bitmap[8];
};

static struct {
  SrRecord aps[SR_MAX_APS];
  uint8_t count;
  uint32_t frames_seen;
  bool running;
} g_sr = {};

static bool sr_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static SrRecord *sr_find(const uint8_t *bssid) {
  for (int i = 0; i < SR_MAX_APS; i++)
    if (g_sr.aps[i].active && sr_mac_eq(g_sr.aps[i].bssid, bssid))
      return &g_sr.aps[i];
  return nullptr;
}

static SrRecord *sr_alloc(const uint8_t *bssid) {
  for (int i = 0; i < SR_MAX_APS; i++) {
    if (!g_sr.aps[i].active) {
      memset(&g_sr.aps[i], 0, sizeof(g_sr.aps[i]));
      g_sr.aps[i].active = true;
      memcpy(g_sr.aps[i].bssid, bssid, 6);
      g_sr.count++;
      return &g_sr.aps[i];
    }
  }
  return nullptr;
}

// Parse SR Parameter Set element (Extension ID=39)
static void sr_parse(SrRecord *r, const uint8_t *data, uint8_t len) {
  if (len < 1)
    return;
  r->sr_valid = true;
  r->sr_control = data[0];
  r->psr_disallowed = (data[0] >> 0) & 1;
  r->non_srg_obss_pd_sr = (data[0] >> 1) & 1;
  r->srg_obss_pd_allowed = (data[0] >> 2) & 1;

  int pos = 1;
  if (r->non_srg_obss_pd_sr && pos < len) {
    r->non_srg_obss_pd_max_offset = (int8_t)data[pos++];
  }
  if (r->srg_obss_pd_allowed) {
    if (pos < len)
      r->srg_obss_pd_min_offset = (int8_t)data[pos++];
    if (pos < len)
      r->srg_obss_pd_max_offset = (int8_t)data[pos++];
    if (pos + 8 <= len) {
      memcpy(r->srg_bss_color_bitmap, data + pos, 8);
      pos += 8;
    }
    if (pos + 8 <= len) {
      memcpy(r->srg_partial_bssid_bitmap, data + pos, 8);
      pos += 8;
    }
  }
}

void sr_ingest_frame(const uint8_t *payload, int payload_len, const uint8_t *bssid, int8_t rssi,
                     uint8_t ch) {
  if (!g_sr.running || payload_len < 12)
    return;
  g_sr.frames_seen++;
  SrRecord *r = sr_find(bssid);
  if (!r)
    r = sr_alloc(bssid);
  if (!r)
    return;
  r->ch = ch;
  r->rssi = rssi;
  r->last_seen = millis() / 1000;

  int offset = 12;
  while (offset + 2 <= payload_len) {
    uint8_t eid = payload[offset], elen = payload[offset + 1];
    if (offset + 2 + elen > payload_len)
      break;
    const uint8_t *ed = payload + offset + 2;
    if (eid == 0 && elen <= 32) {
      memcpy(r->ssid, ed, elen);
      r->ssid[elen] = 0;
    } else if (eid == 255 && elen >= 2 && ed[0] == 39)
      sr_parse(r, ed + 1, elen - 1);
    offset += 2 + elen;
  }
}

static void sr_routes() {
  extern WebServer server;
  server.on("/api/spatial_reuse/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_sr.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spatial_reuse/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_sr.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/spatial_reuse/all", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String s = "{\"count\":" + String(g_sr.count) + ",\"records\":[";
    bool first = true;
    for (int i = 0; i < SR_MAX_APS; i++) {
      SrRecord &r = g_sr.aps[i];
      if (!r.active || !r.sr_valid)
        continue;
      if (!first)
        s += ",";
      first = false;
      char mac[18];
      snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X", r.bssid[0], r.bssid[1],
               r.bssid[2], r.bssid[3], r.bssid[4], r.bssid[5]);
      s += "{\"bssid\":\"" + String(mac) + "\",\"ssid\":\"" + String(r.ssid) + "\"";
      s += ",\"psr_dis\":" + String(r.psr_disallowed ? 1 : 0);
      s += ",\"non_srg_sr\":" + String(r.non_srg_obss_pd_sr ? 1 : 0);
      s += ",\"srg_allowed\":" + String(r.srg_obss_pd_allowed ? 1 : 0);
      s += ",\"non_srg_pd_max_offset\":" + String(r.non_srg_obss_pd_max_offset) + "}";
    }
    s += "]}";
    server.send(200, "application/json", s);
  });
  server.on("/api/spatial_reuse/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_sr, 0, sizeof(g_sr));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
