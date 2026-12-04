#pragma once
// nai_realm_scan.h — NAI Realm element scanner for Hotspot 2.0.
// Discovers EAP authentication methods and OWE/FILS/802.1X realm information
// from ANQP responses and WNM notification frames.
// Prefix: nrs_

#include <Arduino.h>

#define NRS_MAX_REALMS 20
#define NRS_MAX_EAP 4
#define NRS_MAX_REALM_LEN 64

struct NrsEapMethod {
  uint8_t method;       // EAP type (1=Identity, 13=TLS, 21=TTLS, 25=PEAP, 43=FAST, 50=PWD)
  uint8_t auth_params;  // inner auth params bitmask
};

struct NrsRealm {
  bool active;
  char realm[NRS_MAX_REALM_LEN + 1];
  uint8_t encoding;  // 0=RFC4282, 1=UTF-8
  NrsEapMethod eap[NRS_MAX_EAP];
  uint8_t eap_count;
  uint8_t source_bssid[6];
  uint32_t last_seen;
};

static struct {
  NrsRealm realms[NRS_MAX_REALMS];
  uint8_t count;
  uint32_t frames_parsed;
  bool running;
} g_nrs = {};

static NrsRealm *nrs_find_realm(const char *realm_str) {
  for (int i = 0; i < NRS_MAX_REALMS; i++)
    if (g_nrs.realms[i].active && strcmp(g_nrs.realms[i].realm, realm_str) == 0)
      return &g_nrs.realms[i];
  return nullptr;
}

static NrsRealm *nrs_alloc_realm() {
  for (int i = 0; i < NRS_MAX_REALMS; i++) {
    if (!g_nrs.realms[i].active) {
      memset(&g_nrs.realms[i], 0, sizeof(g_nrs.realms[i]));
      g_nrs.realms[i].active = true;
      g_nrs.count++;
      return &g_nrs.realms[i];
    }
  }
  return nullptr;
}

// Parse NAI Realm List element (ANQP Info ID 263 or as IE in beacon)
// Format: Realm count (LE16), then per-realm records
// Per-record: Length(2) + NAI Realm Encoding(1) + NAI Realm Length(1) + Realm + EAP count(1) + EAP
// methods
void nrs_parse_nai_list(const uint8_t *data, int len, const uint8_t *src_bssid) {
  if (!g_nrs.running || len < 2)
    return;
  g_nrs.frames_parsed++;

  uint16_t realm_count = data[0] | ((uint16_t)data[1] << 8);
  int pos = 2;

  for (uint16_t r = 0; r < realm_count && pos + 4 <= len; r++) {
    uint16_t record_len = data[pos] | ((uint16_t)data[pos + 1] << 8);
    int record_end = pos + 2 + record_len;
    if (record_end > len)
      break;
    pos += 2;

    uint8_t encoding = data[pos++];
    uint8_t realm_len = data[pos++];
    if (pos + realm_len > record_end)
      break;

    char realm_str[NRS_MAX_REALM_LEN + 1] = {};
    uint8_t copy = realm_len < NRS_MAX_REALM_LEN ? realm_len : NRS_MAX_REALM_LEN;
    memcpy(realm_str, data + pos, copy);
    realm_str[copy] = 0;
    pos += realm_len;

    NrsRealm *realm = nrs_find_realm(realm_str);
    if (!realm)
      realm = nrs_alloc_realm();
    if (!realm) {
      pos = record_end;
      continue;
    }

    strncpy(realm->realm, realm_str, NRS_MAX_REALM_LEN);
    realm->encoding = encoding;
    if (src_bssid)
      memcpy(realm->source_bssid, src_bssid, 6);
    realm->last_seen = millis() / 1000;

    // Parse EAP methods
    if (pos >= record_end) {
      pos = record_end;
      continue;
    }
    uint8_t eap_count = data[pos++];
    realm->eap_count = 0;

    for (uint8_t e = 0; e < eap_count && pos + 2 <= record_end; e++) {
      uint8_t eap_len = data[pos++];
      if (pos + eap_len > record_end)
        break;
      uint8_t eap_type = data[pos];

      if (realm->eap_count < NRS_MAX_EAP) {
        realm->eap[realm->eap_count].method = eap_type;
        // Scan auth params (non-EAP inner auth, etc.)
        uint8_t auth_params = 0;
        for (uint8_t ap = 1; ap + 2 <= eap_len;) {
          uint8_t param_id = data[pos + ap + 1];
          uint8_t param_len = data[pos + ap + 1];
          if (param_id == 2)
            auth_params |= 1;  // inner auth type
          ap += 2 + param_len;
        }
        realm->eap[realm->eap_count].auth_params = auth_params;
        realm->eap_count++;
      }
      pos += eap_len;
    }
    pos = record_end;
  }
}

static const char *nrs_eap_name(uint8_t type) {
  switch (type) {
    case 1:
      return "Identity";
    case 13:
      return "TLS";
    case 17:
      return "Leap";
    case 21:
      return "TTLS";
    case 25:
      return "PEAP";
    case 43:
      return "FAST";
    case 50:
      return "PWD";
    case 55:
      return "IKEV2";
    default:
      return "?";
  }
}

static void nrs_routes() {
  extern WebServer server;
  server.on("/api/nai_realm/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_nrs.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/nai_realm/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_nrs.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/nai_realm/all", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String s = "{\"count\":" + String(g_nrs.count) + ",\"records\":[";
    bool first = true;
    for (int i = 0; i < NRS_MAX_REALMS; i++) {
      NrsRealm &r = g_nrs.realms[i];
      if (!r.active)
        continue;
      if (!first)
        s += ",";
      first = false;
      s += "{\"realm\":\"" + String(r.realm) + "\"";
      s += ",\"enc\":" + String(r.encoding);
      s += ",\"eap\":[";
      for (int j = 0; j < r.eap_count; j++) {
        if (j)
          s += ",";
        s += "{\"type\":" + String(r.eap[j].method);
        s += ",\"name\":\"" + String(nrs_eap_name(r.eap[j].method)) + "\"}";
      }
      s += "]}";
    }
    s += "]}";
    server.send(200, "application/json", s);
  });
  server.on("/api/nai_realm/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_nrs, 0, sizeof(g_nrs));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
