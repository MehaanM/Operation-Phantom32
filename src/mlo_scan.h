#pragma once
// mlo_scan.h — 802.11be Multi-Link Operation (MLO) scanner.
// Passively identifies Wi-Fi 7 APs advertising MLO capabilities and
// maps their affiliated links and per-link configurations.
// Prefix: mlo_

#include <Arduino.h>
#include <WiFi.h>

#define MLO_MAX_APS 16
#define MLO_MAX_LINKS 4

struct MloLink {
  bool valid;
  uint8_t link_id;
  uint8_t bssid[6];
  uint8_t ch;
  uint16_t band_bitmask;  // 0x01=2.4G, 0x02=5G, 0x04=6G
};

struct MloRecord {
  bool active;
  uint8_t mld_mac[6];  // AP MLD MAC address
  char ssid[33];
  uint8_t ch;
  int8_t rssi;
  uint32_t last_seen;

  bool eht_supported;
  uint8_t link_count;
  MloLink links[MLO_MAX_LINKS];

  // EHT Capabilities (partial)
  bool eht_320mhz;  // supports 320 MHz
  bool eht_mlo;     // multi-link
  uint8_t max_mpdus_in_ampdu;
};

static struct {
  MloRecord aps[MLO_MAX_APS];
  uint8_t count;
  uint32_t frames_seen;
  bool running;
} g_mlo = {};

static bool mlo_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static MloRecord *mlo_find(const uint8_t *mld_mac) {
  for (int i = 0; i < MLO_MAX_APS; i++)
    if (g_mlo.aps[i].active && mlo_mac_eq(g_mlo.aps[i].mld_mac, mld_mac))
      return &g_mlo.aps[i];
  return nullptr;
}

static MloRecord *mlo_alloc(const uint8_t *mld_mac) {
  for (int i = 0; i < MLO_MAX_APS; i++) {
    if (!g_mlo.aps[i].active) {
      memset(&g_mlo.aps[i], 0, sizeof(g_mlo.aps[i]));
      g_mlo.aps[i].active = true;
      memcpy(g_mlo.aps[i].mld_mac, mld_mac, 6);
      g_mlo.count++;
      return &g_mlo.aps[i];
    }
  }
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < MLO_MAX_APS; i++)
    if (g_mlo.aps[i].last_seen < oldest) {
      oldest = g_mlo.aps[i].last_seen;
      idx = i;
    }
  memset(&g_mlo.aps[idx], 0, sizeof(g_mlo.aps[0]));
  g_mlo.aps[idx].active = true;
  memcpy(g_mlo.aps[idx].mld_mac, mld_mac, 6);
  return &g_mlo.aps[idx];
}

// Parse Multi-Link element (ID=255, ext_id=107) for AP MLD information
static void mlo_parse_ml_element(MloRecord *r, const uint8_t *data, uint8_t len) {
  if (len < 5)
    return;
  r->eht_mlo = true;

  // Control field (2 bytes): type(3) + probe_req_variant(1) + ...
  uint16_t ctrl = data[0] | ((uint16_t)data[1] << 8);
  uint8_t ml_type = ctrl & 0x07;  // 0=Basic, 1=Probe Request, 2=Reconf, 3=TDLS, 4=Priority Access
  if (ml_type != 0)
    return;

  // Common Info: length(1) + MLD Address(6) + Link ID(1) + BSS Change Count(1) + ...
  if (len < 8)
    return;
  uint8_t ci_len = data[2];
  if (ci_len >= 7 && len >= 3 + ci_len) {
    // MLD Address at bytes 3..8
    memcpy(r->mld_mac, data + 3, 6);
  }

  // Parse Per-STA Profile subelements
  int offset = 2 + ci_len;
  while (offset + 2 <= len) {
    uint8_t sub_id = data[offset];
    uint8_t sub_len = data[offset + 1];
    if (offset + 2 + sub_len > len)
      break;

    if (sub_id == 0 && sub_len >= 7 && r->link_count < MLO_MAX_LINKS) {
      // Per-STA Profile: Link ID(4 bits) + ...
      MloLink &lnk = r->links[r->link_count++];
      lnk.valid = true;
      lnk.link_id = data[offset + 2] & 0x0f;
      if (sub_len >= 8)
        memcpy(lnk.bssid, data + offset + 3, 6);
    }
    offset += 2 + sub_len;
  }
}

// Parse EHT Capabilities element (ID=255, ext_id=108)
static void mlo_parse_eht_caps(MloRecord *r, const uint8_t *data, uint8_t len) {
  if (len < 3)
    return;
  r->eht_supported = true;
  // EHT MAC Capabilities (2 bytes)
  uint16_t mac_caps = data[0] | ((uint16_t)data[1] << 8);
  r->eht_mlo = (mac_caps >> 4) & 1;  // Triggered TXOP Sharing Mode 1 / MLO
  // EHT PHY Capabilities (9 bytes): 320 MHz support in bit 2 of byte 2
  if (len >= 4)
    r->eht_320mhz = (data[3] >> 2) & 1;
}

void mlo_ingest_frame(const uint8_t *payload, int payload_len, const uint8_t *bssid, int8_t rssi,
                      uint8_t ch) {
  if (!g_mlo.running || payload_len < 12)
    return;
  g_mlo.frames_seen++;

  // Use BSSID as key initially; MLO element will update with MLD MAC
  MloRecord *r = mlo_find(bssid);
  if (!r)
    r = mlo_alloc(bssid);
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
    } else if (eid == 255 && elen >= 1) {
      uint8_t ext = ed[0];
      if (ext == 107)
        mlo_parse_ml_element(r, ed + 1, elen - 1);
      else if (ext == 108)
        mlo_parse_eht_caps(r, ed + 1, elen - 1);
    }
    offset += 2 + elen;
  }
}

static String mlo_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static void mlo_routes() {
  extern WebServer server;
  server.on("/api/mlo_scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_mlo.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mlo_scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_mlo.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mlo_scan/all", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String s = "{\"count\":" + String(g_mlo.count) + ",\"records\":[";
    bool first = true;
    for (int i = 0; i < MLO_MAX_APS; i++) {
      MloRecord &r = g_mlo.aps[i];
      if (!r.active)
        continue;
      if (!first)
        s += ",";
      first = false;
      s += "{\"mld\":\"" + mlo_mac_str(r.mld_mac) + "\"";
      s += ",\"ssid\":\"" + String(r.ssid) + "\"";
      s += ",\"ch\":" + String(r.ch);
      s += ",\"eht\":" + String(r.eht_supported ? 1 : 0);
      s += ",\"mlo\":" + String(r.eht_mlo ? 1 : 0);
      s += ",\"320mhz\":" + String(r.eht_320mhz ? 1 : 0);
      s += ",\"links\":" + String(r.link_count) + "}";
    }
    s += "]}";
    server.send(200, "application/json", s);
  });
  server.on("/api/mlo_scan/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_mlo, 0, sizeof(g_mlo));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
