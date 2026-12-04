#pragma once
// pcap_filter.h — Lightweight BPF-style PCAP capture filter engine.
// Applies simple field-match filters to decide which frames to store/forward.
// Supports frame type, subtype, source/destination MAC, SSID, channel, RSSI.
// Prefix: pf_

#include <Arduino.h>

#define PF_MAX_RULES 16
#define PF_MAX_SSID 32

typedef enum {
  PF_FIELD_ANY = 0,
  PF_FIELD_TYPE,      // 802.11 frame type (0=mgmt,1=ctrl,2=data)
  PF_FIELD_SUBTYPE,   // frame subtype (0-15)
  PF_FIELD_SRC_MAC,   // source MAC (6 bytes, FF:FF:FF:FF:FF:FF = wildcard per byte)
  PF_FIELD_DST_MAC,   // destination MAC
  PF_FIELD_BSSID,     // BSSID field
  PF_FIELD_SSID,      // SSID string match (beacon/probe)
  PF_FIELD_CHANNEL,   // channel number
  PF_FIELD_RSSI_MIN,  // minimum RSSI (signed, e.g. -70)
  PF_FIELD_RSSI_MAX,  // maximum RSSI
} PfField;

typedef enum {
  PF_OP_EQ = 0,
  PF_OP_NEQ,
  PF_OP_GTE,  // for RSSI/channel numeric fields
  PF_OP_LTE,
  PF_OP_CONTAINS,  // for SSID substring match
} PfOp;

struct PfRule {
  bool active;
  bool negate;  // true = reject on match; false = accept on match
  PfField field;
  PfOp op;
  int32_t int_val;                // for TYPE, SUBTYPE, CHANNEL, RSSI
  uint8_t mac_val[6];             // for MAC fields (FF:FF = any byte)
  uint8_t mac_mask[6];            // mask for MAC comparison
  char str_val[PF_MAX_SSID + 1];  // for SSID
};

static struct {
  PfRule rules[PF_MAX_RULES];
  uint8_t count;
  uint32_t frames_in;
  uint32_t frames_pass;
  uint32_t frames_drop;
  bool default_accept;  // if no rule matches, accept or drop
} g_pf = {.default_accept = true};

static bool pf_mac_match(const uint8_t *frame_mac, const uint8_t *rule_mac, const uint8_t *mask) {
  for (int i = 0; i < 6; i++)
    if ((frame_mac[i] & mask[i]) != (rule_mac[i] & mask[i]))
      return false;
  return true;
}

static bool pf_rule_match(const PfRule &rule, const uint8_t *frame, int len, int8_t rssi,
                          uint8_t ch) {
  if (!rule.active)
    return false;
  if (len < 4)
    return false;

  uint8_t type = (frame[0] >> 2) & 0x03;
  uint8_t subtype = (frame[0] >> 4) & 0x0f;

  switch (rule.field) {
    case PF_FIELD_ANY:
      return true;

    case PF_FIELD_TYPE:
      if (rule.op == PF_OP_EQ)
        return (int32_t)type == rule.int_val;
      if (rule.op == PF_OP_NEQ)
        return (int32_t)type != rule.int_val;
      return false;

    case PF_FIELD_SUBTYPE:
      if (rule.op == PF_OP_EQ)
        return (int32_t)subtype == rule.int_val;
      if (rule.op == PF_OP_NEQ)
        return (int32_t)subtype != rule.int_val;
      return false;

    case PF_FIELD_DST_MAC:
      if (len < 10)
        return false;
      return pf_mac_match(frame + 4, rule.mac_val, rule.mac_mask);

    case PF_FIELD_SRC_MAC:
      if (len < 16)
        return false;
      return pf_mac_match(frame + 10, rule.mac_val, rule.mac_mask);

    case PF_FIELD_BSSID:
      if (len < 22)
        return false;
      return pf_mac_match(frame + 16, rule.mac_val, rule.mac_mask);

    case PF_FIELD_SSID: {
      // Scan for SSID element in management frames
      if (type != 0 || len < 24)
        return false;
      int offset = 24;
      while (offset + 2 <= len) {
        uint8_t eid = frame[offset];
        uint8_t elen = frame[offset + 1];
        if (offset + 2 + elen > len)
          break;
        if (eid == 0 && elen <= PF_MAX_SSID) {
          char ssid[PF_MAX_SSID + 1];
          memcpy(ssid, frame + offset + 2, elen);
          ssid[elen] = 0;
          if (rule.op == PF_OP_EQ)
            return strcmp(ssid, rule.str_val) == 0;
          if (rule.op == PF_OP_NEQ)
            return strcmp(ssid, rule.str_val) != 0;
          if (rule.op == PF_OP_CONTAINS)
            return strstr(ssid, rule.str_val) != nullptr;
          return false;
        }
        offset += 2 + elen;
      }
      return false;
    }

    case PF_FIELD_CHANNEL:
      if (rule.op == PF_OP_EQ)
        return (int32_t)ch == rule.int_val;
      if (rule.op == PF_OP_GTE)
        return (int32_t)ch >= rule.int_val;
      if (rule.op == PF_OP_LTE)
        return (int32_t)ch <= rule.int_val;
      return false;

    case PF_FIELD_RSSI_MIN:
      return (int32_t)rssi >= rule.int_val;

    case PF_FIELD_RSSI_MAX:
      return (int32_t)rssi <= rule.int_val;

    default:
      return false;
  }
}

// Returns true if frame should be passed through, false if dropped
bool pf_evaluate(const uint8_t *frame, int len, int8_t rssi, uint8_t ch) {
  g_pf.frames_in++;

  if (g_pf.count == 0) {
    if (g_pf.default_accept) {
      g_pf.frames_pass++;
      return true;
    }
    g_pf.frames_drop++;
    return false;
  }

  for (int i = 0; i < PF_MAX_RULES; i++) {
    PfRule &rule = g_pf.rules[i];
    if (!rule.active)
      continue;

    bool matched = pf_rule_match(rule, frame, len, rssi, ch);
    if (matched) {
      if (rule.negate) {
        g_pf.frames_drop++;
        return false;
      }
      g_pf.frames_pass++;
      return true;
    }
  }

  // No rule matched — use default
  if (g_pf.default_accept) {
    g_pf.frames_pass++;
    return true;
  }
  g_pf.frames_drop++;
  return false;
}

static bool pf_add_type_rule(uint8_t type, bool negate) {
  for (int i = 0; i < PF_MAX_RULES; i++) {
    if (g_pf.rules[i].active)
      continue;
    g_pf.rules[i] = {};
    g_pf.rules[i].active = true;
    g_pf.rules[i].field = PF_FIELD_TYPE;
    g_pf.rules[i].op = PF_OP_EQ;
    g_pf.rules[i].int_val = type;
    g_pf.rules[i].negate = negate;
    g_pf.count++;
    return true;
  }
  return false;
}

static bool pf_add_rssi_rule(int8_t min_rssi) {
  for (int i = 0; i < PF_MAX_RULES; i++) {
    if (g_pf.rules[i].active)
      continue;
    g_pf.rules[i] = {};
    g_pf.rules[i].active = true;
    g_pf.rules[i].field = PF_FIELD_RSSI_MIN;
    g_pf.rules[i].op = PF_OP_GTE;
    g_pf.rules[i].int_val = min_rssi;
    g_pf.count++;
    return true;
  }
  return false;
}

static bool pf_add_ssid_rule(const char *ssid, PfOp op, bool negate) {
  for (int i = 0; i < PF_MAX_RULES; i++) {
    if (g_pf.rules[i].active)
      continue;
    g_pf.rules[i] = {};
    g_pf.rules[i].active = true;
    g_pf.rules[i].field = PF_FIELD_SSID;
    g_pf.rules[i].op = op;
    strncpy(g_pf.rules[i].str_val, ssid, PF_MAX_SSID);
    g_pf.rules[i].negate = negate;
    g_pf.count++;
    return true;
  }
  return false;
}

static void pf_clear() {
  memset(&g_pf, 0, sizeof(g_pf));
  g_pf.default_accept = true;
}

static void pf_routes() {
  extern WebServer server;
  server.on("/api/pcap_filter/stats", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"rules\":" + String(g_pf.count) + ",\"in\":" + String(g_pf.frames_in) +
                    ",\"pass\":" + String(g_pf.frames_pass) +
                    ",\"drop\":" + String(g_pf.frames_drop) +
                    ",\"default_accept\":" + String(g_pf.default_accept ? 1 : 0) + "}");
  });
  server.on("/api/pcap_filter/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    pf_clear();
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap_filter/add_rssi", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String v = server.arg("min");
    if (!v.length()) {
      server.send(400, "application/json", "{\"err\":\"need min\"}");
      return;
    }
    bool ok = pf_add_rssi_rule((int8_t)v.toInt());
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"err\":\"full\"}");
  });
  server.on("/api/pcap_filter/add_ssid", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String ssid = server.arg("ssid");
    String neg = server.arg("negate");
    bool ok = pf_add_ssid_rule(ssid.c_str(), PF_OP_CONTAINS, neg == "1");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"err\":\"full\"}");
  });
  server.on("/api/pcap_filter/default", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String v = server.arg("accept");
    g_pf.default_accept = (v != "0");
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
