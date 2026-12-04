#pragma once
// ax_caps.h — 802.11ax (Wi-Fi 6/6E) HE Capabilities extractor.
// Passive scan of beacon/probe-response frames to parse HE Capabilities,
// HE Operation, and Spatial Reuse elements.
// Prefix: axc_

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>

#define AXC_MAX_APS 24
#define AXC_SSID_LEN 33

struct AxCapRecord {
  bool active;
  uint8_t bssid[6];
  char ssid[AXC_SSID_LEN];
  uint8_t ch;
  int8_t rssi;
  uint32_t last_seen;

  // HE Capabilities fields (abbreviated)
  bool he_supported;
  uint8_t he_mcs_nss;     // Max HE-MCS and NSS Set for mandatory BW
  uint8_t max_ampdu_exp;  // Maximum A-MPDU Length Exponent
  bool twt_responder;     // TWT Responder
  bool twt_requester;     // TWT Requester
  bool he_su_beamformer;  // Single-user beamformer
  bool he_su_beamformee;  // Single-user beamformee
  bool he_mu_beamformer;  // MU beamformer
  bool ofdma_ra;          // UL OFDMA Random Access
  uint8_t bss_color;      // Current BSS Color (0 = not set)
  bool bss_color_disabled;
  uint8_t spatial_reuse_param;  // SR parameter
  bool he_6ghz;                 // Operates on 6 GHz band
};

static struct {
  AxCapRecord aps[AXC_MAX_APS];
  uint8_t count;
  uint32_t frames_seen;
  bool running;
} g_axc = {};

// Element IDs for 802.11ax
#define AXC_EID_HE_CAP 255  // Extension element: HE Capabilities (ext ID 35)
#define AXC_EID_HE_OP 255   // Extension element: HE Operation (ext ID 36)
#define AXC_EXT_HE_CAP 35
#define AXC_EXT_HE_OP 36
#define AXC_EXT_SR 39  // Spatial Reuse Parameter Set

static bool axc_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static AxCapRecord *axc_find(const uint8_t *bssid) {
  for (int i = 0; i < AXC_MAX_APS; i++)
    if (g_axc.aps[i].active && axc_mac_eq(g_axc.aps[i].bssid, bssid))
      return &g_axc.aps[i];
  return nullptr;
}

static AxCapRecord *axc_alloc(const uint8_t *bssid) {
  for (int i = 0; i < AXC_MAX_APS; i++) {
    if (!g_axc.aps[i].active) {
      memset(&g_axc.aps[i], 0, sizeof(g_axc.aps[i]));
      g_axc.aps[i].active = true;
      memcpy(g_axc.aps[i].bssid, bssid, 6);
      g_axc.count++;
      return &g_axc.aps[i];
    }
  }
  // Evict oldest
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < AXC_MAX_APS; i++)
    if (g_axc.aps[i].last_seen < oldest) {
      oldest = g_axc.aps[i].last_seen;
      idx = i;
    }
  memset(&g_axc.aps[idx], 0, sizeof(g_axc.aps[0]));
  g_axc.aps[idx].active = true;
  memcpy(g_axc.aps[idx].bssid, bssid, 6);
  return &g_axc.aps[idx];
}

void axc_parse_he_caps(AxCapRecord *r, const uint8_t *data, uint8_t len) {
  if (len < 6)
    return;
  r->he_supported = true;
  // HE MAC Capabilities (6 bytes, partial decode)
  uint32_t mac_cap_lo = data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16);
  r->twt_requester = (mac_cap_lo >> 1) & 1;
  r->twt_responder = (mac_cap_lo >> 2) & 1;

  if (len < 11)
    return;
  // HE PHY Capabilities (11 bytes, partial decode)
  uint8_t phy0 = data[6];
  r->he_su_beamformer = (phy0 >> 7) & 1;
  if (len < 7)
    return;
  uint8_t phy1 = data[7];
  r->he_su_beamformee = (phy1 >> 0) & 1;
  r->he_mu_beamformer = (phy1 >> 1) & 1;

  // Supported HE-MCS and NSS (at offset 18)
  if (len >= 20) {
    r->he_mcs_nss = data[18];
  }
}

void axc_parse_he_op(AxCapRecord *r, const uint8_t *data, uint8_t len) {
  if (len < 7)
    return;
  // HE Operation Parameters (3 bytes)
  uint32_t params = data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16);
  // VHT Operation Info Present bit 6
  // 6 GHz Operation Info Present bit 17 (Wi-Fi 6E)
  r->he_6ghz = (params >> 17) & 1;

  // BSS Color Information (byte 4)
  if (len >= 5) {
    r->bss_color = data[4] & 0x3f;
    r->bss_color_disabled = (data[4] >> 6) & 1;
  }
}

void axc_ingest_frame(const uint8_t *payload, int payload_len, const uint8_t *bssid, int8_t rssi,
                      uint8_t ch) {
  if (!g_axc.running || payload_len < 12)
    return;
  g_axc.frames_seen++;

  AxCapRecord *r = axc_find(bssid);
  if (!r)
    r = axc_alloc(bssid);
  if (!r)
    return;

  r->ch = ch;
  r->rssi = rssi;
  r->last_seen = millis() / 1000;

  // Parse fixed fields: timestamp(8) + interval(2) + capability(2) = 12 bytes
  int offset = 12;
  while (offset + 2 <= payload_len) {
    uint8_t eid = payload[offset];
    uint8_t elen = payload[offset + 1];
    if (offset + 2 + elen > payload_len)
      break;

    const uint8_t *edata = payload + offset + 2;

    if (eid == 0 && elen > 0 && elen <= 32) {
      // SSID
      memcpy(r->ssid, edata, elen);
      r->ssid[elen] = 0;
    } else if (eid == 255 && elen >= 1) {
      // Extension element
      uint8_t ext_id = edata[0];
      if (ext_id == AXC_EXT_HE_CAP)
        axc_parse_he_caps(r, edata + 1, elen - 1);
      else if (ext_id == AXC_EXT_HE_OP)
        axc_parse_he_op(r, edata + 1, elen - 1);
      else if (ext_id == AXC_EXT_SR && elen >= 2)
        r->spatial_reuse_param = edata[1];
    }

    offset += 2 + elen;
  }
}

static String axc_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static String axc_json_all() {
  String s = "{\"count\":" + String(g_axc.count);
  s += ",\"frames_seen\":" + String(g_axc.frames_seen);
  s += ",\"records\":[";
  bool first = true;
  for (int i = 0; i < AXC_MAX_APS; i++) {
    AxCapRecord &r = g_axc.aps[i];
    if (!r.active)
      continue;
    if (!first)
      s += ",";
    first = false;
    s += "{\"bssid\":\"" + axc_mac_str(r.bssid) + "\"";
    s += ",\"ssid\":\"" + String(r.ssid) + "\"";
    s += ",\"ch\":" + String(r.ch);
    s += ",\"rssi\":" + String(r.rssi);
    s += ",\"he\":" + String(r.he_supported ? 1 : 0);
    s += ",\"twt_resp\":" + String(r.twt_responder ? 1 : 0);
    s += ",\"twt_req\":" + String(r.twt_requester ? 1 : 0);
    s += ",\"mu_bf\":" + String(r.he_mu_beamformer ? 1 : 0);
    s += ",\"bss_color\":" + String(r.bss_color);
    s += ",\"6ghz\":" + String(r.he_6ghz ? 1 : 0);
    s += ",\"sr\":" + String(r.spatial_reuse_param);
    s += "}";
  }
  s += "]}";
  return s;
}

static void axc_routes() {
  extern WebServer server;
  server.on("/api/ax_caps/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_axc.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ax_caps/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_axc.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ax_caps/all", HTTP_GET,
            []() { server.send(200, "application/json", axc_json_all()); });
  server.on("/api/ax_caps/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_axc, 0, sizeof(g_axc));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
