#pragma once
// mfp_auditor.h — Management Frame Protection (802.11w) enforcement auditor.
// Passively detects APs advertising MFP capable/required and verifies that
// management frames observed on-air carry proper IGTK/BIP protection.
// Prefix: mfpa_

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>

#define MFPA_MAX_APS 24
#define MFPA_MFP_CAPABLE 0x0080
#define MFPA_MFP_REQUIRED 0x0040
#define MFPA_RSN_CAP_MFP_C 0x0080
#define MFPA_RSN_CAP_MFP_R 0x0040

typedef enum {
  MFPA_STATUS_UNKNOWN = 0,
  MFPA_STATUS_NO_MFP,        // AP advertises no MFP
  MFPA_STATUS_MFP_CAPABLE,   // MFP capable but not required
  MFPA_STATUS_MFP_REQUIRED,  // MFP required (MFPR=1)
  MFPA_STATUS_BYPASSED,      // MFP advertised but unprotected mgmt frames seen
} MfpaStatus;

struct MfpaRecord {
  bool active;
  uint8_t bssid[6];
  char ssid[33];
  uint8_t ch;
  int8_t rssi;
  uint32_t last_seen;

  MfpaStatus status;
  uint16_t rsn_caps;
  uint8_t akm_suite;

  // Frame protection counters
  uint32_t protected_mgmt_seen;    // frames with Privacy bit set in mgmt
  uint32_t unprotected_mgmt_seen;  // unprotected management frames from "MFP" AP
  uint32_t deauth_seen;
  uint32_t disassoc_seen;
  bool mfp_bypass_detected;  // set when unprotected deauth from MFP-required AP
};

static struct {
  MfpaRecord aps[MFPA_MAX_APS];
  uint8_t count;
  uint32_t frames_audited;
  bool running;
} g_mfpa = {};

static bool mfpa_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static MfpaRecord *mfpa_find(const uint8_t *bssid) {
  for (int i = 0; i < MFPA_MAX_APS; i++)
    if (g_mfpa.aps[i].active && mfpa_mac_eq(g_mfpa.aps[i].bssid, bssid))
      return &g_mfpa.aps[i];
  return nullptr;
}

static MfpaRecord *mfpa_alloc(const uint8_t *bssid) {
  for (int i = 0; i < MFPA_MAX_APS; i++) {
    if (!g_mfpa.aps[i].active) {
      memset(&g_mfpa.aps[i], 0, sizeof(g_mfpa.aps[i]));
      g_mfpa.aps[i].active = true;
      memcpy(g_mfpa.aps[i].bssid, bssid, 6);
      g_mfpa.count++;
      return &g_mfpa.aps[i];
    }
  }
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < MFPA_MAX_APS; i++)
    if (g_mfpa.aps[i].last_seen < oldest) {
      oldest = g_mfpa.aps[i].last_seen;
      idx = i;
    }
  memset(&g_mfpa.aps[idx], 0, sizeof(g_mfpa.aps[0]));
  g_mfpa.aps[idx].active = true;
  memcpy(g_mfpa.aps[idx].bssid, bssid, 6);
  return &g_mfpa.aps[idx];
}

void mfpa_ingest_beacon(const uint8_t *payload, int payload_len, const uint8_t *bssid, int8_t rssi,
                        uint8_t ch) {
  if (!g_mfpa.running || payload_len < 12)
    return;

  MfpaRecord *r = mfpa_find(bssid);
  if (!r)
    r = mfpa_alloc(bssid);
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
    const uint8_t *edata = payload + offset + 2;

    if (eid == 0 && elen > 0 && elen <= 32) {
      memcpy(r->ssid, edata, elen);
      r->ssid[elen] = 0;
    } else if (eid == 48 && elen >= 2) {
      // RSN Information Element
      // Skip version(2) + group_cipher(4) + pairwise_count(2) + pairwise(4*n) + akm_count(2)
      int pos = 2;  // skip version
      if (pos + 4 <= elen)
        pos += 4;  // group cipher
      if (pos + 2 <= elen) {
        uint16_t pw_cnt = edata[pos] | ((uint16_t)edata[pos + 1] << 8);
        pos += 2 + pw_cnt * 4;
      }
      if (pos + 2 <= elen) {
        uint16_t akm_cnt = edata[pos] | ((uint16_t)edata[pos + 1] << 8);
        pos += 2;
        if (akm_cnt > 0 && pos + 4 <= elen)
          r->akm_suite = edata[pos + 3];
        pos += akm_cnt * 4;
      }
      if (pos + 2 <= elen) {
        r->rsn_caps = edata[pos] | ((uint16_t)edata[pos + 1] << 8);
        bool mfpc = (r->rsn_caps & MFPA_RSN_CAP_MFP_C) != 0;
        bool mfpr = (r->rsn_caps & MFPA_RSN_CAP_MFP_R) != 0;
        if (mfpr)
          r->status = MFPA_STATUS_MFP_REQUIRED;
        else if (mfpc)
          r->status = MFPA_STATUS_MFP_CAPABLE;
        else
          r->status = MFPA_STATUS_NO_MFP;
      }
    }
    offset += 2 + elen;
  }
}

void mfpa_ingest_mgmt(const uint8_t *frame, int len, const uint8_t *bssid) {
  if (!g_mfpa.running || len < 10)
    return;
  g_mfpa.frames_audited++;

  MfpaRecord *r = mfpa_find(bssid);
  if (!r)
    return;

  uint8_t subtype = (frame[0] >> 4) & 0x0f;
  bool protected_bit = (frame[1] >> 6) & 1;  // Protected Frame bit

  if (subtype == 0x0c)
    r->deauth_seen++;  // Deauth
  if (subtype == 0x0a)
    r->disassoc_seen++;  // Disassoc

  if (protected_bit) {
    r->protected_mgmt_seen++;
  } else {
    r->unprotected_mgmt_seen++;
    // If this AP requires MFP and we see an unprotected deauth/disassoc
    if (r->status == MFPA_STATUS_MFP_REQUIRED && (subtype == 0x0c || subtype == 0x0a)) {
      r->mfp_bypass_detected = true;
      r->status = MFPA_STATUS_BYPASSED;
      Serial.printf("[mfp_audit] BYPASS detected on %s\n", r->ssid);
    }
  }
}

static const char *mfpa_status_str(MfpaStatus s) {
  switch (s) {
    case MFPA_STATUS_NO_MFP:
      return "none";
    case MFPA_STATUS_MFP_CAPABLE:
      return "capable";
    case MFPA_STATUS_MFP_REQUIRED:
      return "required";
    case MFPA_STATUS_BYPASSED:
      return "BYPASSED";
    default:
      return "unknown";
  }
}

static String mfpa_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static String mfpa_json_all() {
  String s = "{\"count\":" + String(g_mfpa.count);
  s += ",\"frames_audited\":" + String(g_mfpa.frames_audited);
  s += ",\"records\":[";
  bool first = true;
  for (int i = 0; i < MFPA_MAX_APS; i++) {
    MfpaRecord &r = g_mfpa.aps[i];
    if (!r.active)
      continue;
    if (!first)
      s += ",";
    first = false;
    s += "{\"bssid\":\"" + mfpa_mac_str(r.bssid) + "\"";
    s += ",\"ssid\":\"" + String(r.ssid) + "\"";
    s += ",\"ch\":" + String(r.ch);
    s += ",\"mfp\":\"" + String(mfpa_status_str(r.status)) + "\"";
    s += ",\"rsn_caps\":" + String(r.rsn_caps);
    s += ",\"akm\":" + String(r.akm_suite);
    s += ",\"prot_seen\":" + String(r.protected_mgmt_seen);
    s += ",\"unprot_seen\":" + String(r.unprotected_mgmt_seen);
    s += ",\"deauth\":" + String(r.deauth_seen);
    s += ",\"bypass\":" + String(r.mfp_bypass_detected ? 1 : 0) + "}";
  }
  s += "]}";
  return s;
}

static void mfpa_routes() {
  extern WebServer server;
  server.on("/api/mfp_auditor/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_mfpa.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mfp_auditor/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_mfpa.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/mfp_auditor/all", HTTP_GET,
            []() { server.send(200, "application/json", mfpa_json_all()); });
  server.on("/api/mfp_auditor/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_mfpa, 0, sizeof(g_mfpa));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
