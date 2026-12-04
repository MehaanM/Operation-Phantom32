#pragma once
// fils_scan.h — 802.11ai FILS (Fast Initial Link Setup) capability scanner.
// Passively identifies FILS-capable APs by detecting FILS Session element,
// FILS Discovery frames, and FILS AKM suites in RSN elements.
// Prefix: fils_

#include <Arduino.h>
#include <WiFi.h>

#define FILS_MAX_APS 20

struct FilsRecord {
  bool active;
  uint8_t bssid[6];
  char ssid[33];
  uint8_t ch;
  int8_t rssi;
  uint32_t last_seen;

  bool fils_capable;
  bool fils_sk;              // FILS Shared Key (AKM 14)
  bool fils_sk_pfs;          // FILS SK with PFS (AKM 15)
  bool fils_pk;              // FILS Public Key (AKM 16)
  bool fils_hessid;          // HESSID in FILS Discovery
  uint8_t fils_disc_period;  // FILS Discovery period in TUs
  uint8_t erp_domain[64];    // ERP domain name from FILS Realm element
  uint8_t erp_domain_len;
};

static struct {
  FilsRecord aps[FILS_MAX_APS];
  uint8_t count;
  uint32_t frames_seen;
  bool running;
} g_fils = {};

static bool fils_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static FilsRecord *fils_find(const uint8_t *bssid) {
  for (int i = 0; i < FILS_MAX_APS; i++)
    if (g_fils.aps[i].active && fils_mac_eq(g_fils.aps[i].bssid, bssid))
      return &g_fils.aps[i];
  return nullptr;
}

static FilsRecord *fils_alloc(const uint8_t *bssid) {
  for (int i = 0; i < FILS_MAX_APS; i++) {
    if (!g_fils.aps[i].active) {
      memset(&g_fils.aps[i], 0, sizeof(g_fils.aps[i]));
      g_fils.aps[i].active = true;
      memcpy(g_fils.aps[i].bssid, bssid, 6);
      g_fils.count++;
      return &g_fils.aps[i];
    }
  }
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < FILS_MAX_APS; i++)
    if (g_fils.aps[i].last_seen < oldest) {
      oldest = g_fils.aps[i].last_seen;
      idx = i;
    }
  memset(&g_fils.aps[idx], 0, sizeof(g_fils.aps[0]));
  g_fils.aps[idx].active = true;
  memcpy(g_fils.aps[idx].bssid, bssid, 6);
  return &g_fils.aps[idx];
}

void fils_ingest_frame(const uint8_t *payload, int payload_len, const uint8_t *bssid, int8_t rssi,
                       uint8_t ch) {
  if (!g_fils.running || payload_len < 12)
    return;
  g_fils.frames_seen++;

  FilsRecord *r = fils_find(bssid);
  if (!r)
    r = fils_alloc(bssid);
  if (!r)
    return;
  r->ch = ch;
  r->rssi = rssi;
  r->last_seen = millis() / 1000;

  int offset = 12;
  while (offset + 2 <= payload_len) {
    uint8_t eid = payload[offset];
    uint8_t elen = payload[offset + 1];
    if (offset + 2 + elen > payload_len)
      break;
    const uint8_t *ed = payload + offset + 2;

    if (eid == 0 && elen <= 32) {
      memcpy(r->ssid, ed, elen);
      r->ssid[elen] = 0;
    } else if (eid == 48 && elen >= 2) {
      // RSN — scan AKM list for FILS AKMs (14, 15, 16)
      int pos = 2;
      if (pos + 4 <= elen)
        pos += 4;
      if (pos + 2 <= elen) {
        uint16_t pw = ed[pos] | ((uint16_t)ed[pos + 1] << 8);
        pos += 2 + pw * 4;
      }
      if (pos + 2 <= elen) {
        uint16_t akm_cnt = ed[pos] | ((uint16_t)ed[pos + 1] << 8);
        pos += 2;
        for (uint16_t a = 0; a < akm_cnt && pos + 4 <= elen; a++, pos += 4) {
          uint8_t akm_type = ed[pos + 3];
          if (akm_type == 14) {
            r->fils_sk = true;
            r->fils_capable = true;
          }
          if (akm_type == 15) {
            r->fils_sk_pfs = true;
            r->fils_capable = true;
          }
          if (akm_type == 16) {
            r->fils_pk = true;
            r->fils_capable = true;
          }
        }
      }
    } else if (eid == 255 && elen >= 2) {
      uint8_t ext = ed[0];
      if (ext == 56 && elen >= 3) {
        // FILS Discovery element (ext_id=56)
        r->fils_capable = true;
        r->fils_disc_period = ed[1];
      } else if (ext == 58) {
        // FILS Realm element: contains ERP domain name
        r->fils_capable = true;
        uint8_t copy = (elen - 1 < 63) ? elen - 1 : 63;
        memcpy(r->erp_domain, ed + 1, copy);
        r->erp_domain_len = copy;
      }
    }
    offset += 2 + elen;
  }
}

static String fils_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static void fils_routes() {
  extern WebServer server;
  server.on("/api/fils_scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_fils.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fils_scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_fils.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/fils_scan/all", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String s = "{\"count\":" + String(g_fils.count) + ",\"records\":[";
    bool first = true;
    for (int i = 0; i < FILS_MAX_APS; i++) {
      FilsRecord &r = g_fils.aps[i];
      if (!r.active)
        continue;
      if (!first)
        s += ",";
      first = false;
      s += "{\"bssid\":\"" + fils_mac_str(r.bssid) + "\"";
      s += ",\"ssid\":\"" + String(r.ssid) + "\"";
      s += ",\"ch\":" + String(r.ch);
      s += ",\"fils\":" + String(r.fils_capable ? 1 : 0);
      s += ",\"fils_sk\":" + String(r.fils_sk ? 1 : 0);
      s += ",\"fils_sk_pfs\":" + String(r.fils_sk_pfs ? 1 : 0);
      s += ",\"fils_pk\":" + String(r.fils_pk ? 1 : 0) + "}";
    }
    s += "]}";
    server.send(200, "application/json", s);
  });
  server.on("/api/fils_scan/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_fils, 0, sizeof(g_fils));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
