#pragma once
// qos_profiler.h — 802.11e QoS / EDCA parameter profiler.
// Passively captures EDCA Parameter Set elements from beacons and
// builds per-AP QoS configuration profiles.
// Prefix: qp_

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>

#define QP_MAX_APS 20
#define QP_AC_COUNT 4  // BE, BK, VI, VO

static const char *QP_AC_NAMES[QP_AC_COUNT] = {"BE", "BK", "VI", "VO"};

struct EdcaAc {
  uint8_t aifsn;    // Arbitration Interframe Space Number
  uint8_t ecw_min;  // log2(CW_min)
  uint8_t ecw_max;  // log2(CW_max)
  uint16_t txop;    // TXOP Limit in units of 32 µs (0=unlimited)
  bool acm;         // Admission Control Mandatory
};

struct QosProfile {
  bool active;
  uint8_t bssid[6];
  char ssid[33];
  uint8_t ch;
  int8_t rssi;
  uint32_t last_seen;

  EdcaAc ac[QP_AC_COUNT];
  uint8_t qos_info;  // raw QoS Info byte
  bool wmm_valid;
  bool edca_param_valid;
  uint8_t edca_update_count;

  // Statistics derived from observed traffic
  uint32_t vo_frames;  // VO-priority frames seen
  uint32_t vi_frames;  // VI-priority frames seen
  uint32_t be_frames;  // BE-priority frames seen
  uint32_t bk_frames;  // BK-priority frames seen
};

static struct {
  QosProfile aps[QP_MAX_APS];
  uint8_t count;
  uint32_t frames_parsed;
  bool running;
} g_qp = {};

static bool qp_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static QosProfile *qp_find(const uint8_t *bssid) {
  for (int i = 0; i < QP_MAX_APS; i++)
    if (g_qp.aps[i].active && qp_mac_eq(g_qp.aps[i].bssid, bssid))
      return &g_qp.aps[i];
  return nullptr;
}

static QosProfile *qp_alloc(const uint8_t *bssid) {
  for (int i = 0; i < QP_MAX_APS; i++) {
    if (!g_qp.aps[i].active) {
      memset(&g_qp.aps[i], 0, sizeof(g_qp.aps[i]));
      g_qp.aps[i].active = true;
      memcpy(g_qp.aps[i].bssid, bssid, 6);
      g_qp.count++;
      return &g_qp.aps[i];
    }
  }
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < QP_MAX_APS; i++)
    if (g_qp.aps[i].last_seen < oldest) {
      oldest = g_qp.aps[i].last_seen;
      idx = i;
    }
  memset(&g_qp.aps[idx], 0, sizeof(g_qp.aps[0]));
  g_qp.aps[idx].active = true;
  memcpy(g_qp.aps[idx].bssid, bssid, 6);
  return &g_qp.aps[idx];
}

// Parse EDCA Parameter Set element (ID=12, length=18)
// Format: QoS Info (1) + Reserved (1) + 4 × AC Record (4 bytes each)
// Each AC Record: ACI/AIFSN (1) + ECWmin/max (1) + TXOP Limit (2)
static void qp_parse_edca(QosProfile *p, const uint8_t *data, uint8_t len) {
  if (len < 18)
    return;
  p->qos_info = data[0];
  p->edca_update_count = data[0] & 0x0f;
  p->edca_param_valid = true;

  // AC records start at offset 2
  // ACI order: BE=0, BK=1, VI=2, VO=3
  static const int ac_order[4] = {0, 1, 2, 3};  // matches ACI field
  for (int i = 0; i < 4; i++) {
    int offset = 2 + i * 4;
    uint8_t aci_aifsn = data[offset];
    uint8_t ecw = data[offset + 1];
    uint16_t txop = (uint16_t)(data[offset + 2] | ((uint16_t)data[offset + 3] << 8));

    int ac_idx = (aci_aifsn >> 5) & 0x03;  // ACI field
    if (ac_idx < QP_AC_COUNT) {
      p->ac[ac_idx].aifsn = aci_aifsn & 0x0f;
      p->ac[ac_idx].acm = (aci_aifsn >> 4) & 1;
      p->ac[ac_idx].ecw_min = ecw & 0x0f;
      p->ac[ac_idx].ecw_max = (ecw >> 4) & 0x0f;
      p->ac[ac_idx].txop = txop;
    }
  }
}

// Parse WMM/WME Parameter element (vendor OUI 00:50:f2, type 2, subtype 1)
static void qp_parse_wmm(QosProfile *pr, const uint8_t *data, uint8_t len) {
  // WMM param element: OUI(3) + type(1) + subtype(1) + version(1) + QoS Info(1) + rsvd(1) + 4×AC(4)
  if (len < 24)
    return;
  if (data[0] != 0x00 || data[1] != 0x50 || data[2] != 0xf2)
    return;
  if (data[3] != 0x02 || data[4] != 0x01)
    return;

  pr->qos_info = data[6];
  pr->wmm_valid = true;

  for (int i = 0; i < 4; i++) {
    int offset = 8 + i * 4;
    uint8_t aci_aifsn = data[offset];
    uint8_t ecw = data[offset + 1];
    uint16_t txop = (uint16_t)(data[offset + 2] | ((uint16_t)data[offset + 3] << 8));
    int ac_idx = (aci_aifsn >> 5) & 0x03;
    if (ac_idx < QP_AC_COUNT) {
      pr->ac[ac_idx].aifsn = aci_aifsn & 0x0f;
      pr->ac[ac_idx].acm = (aci_aifsn >> 4) & 1;
      pr->ac[ac_idx].ecw_min = ecw & 0x0f;
      pr->ac[ac_idx].ecw_max = (ecw >> 4) & 0x0f;
      pr->ac[ac_idx].txop = txop;
    }
  }
}

void qp_ingest_frame(const uint8_t *payload, int payload_len, const uint8_t *bssid, int8_t rssi,
                     uint8_t ch) {
  if (!g_qp.running || payload_len < 12)
    return;
  g_qp.frames_parsed++;

  QosProfile *pr = qp_find(bssid);
  if (!pr)
    pr = qp_alloc(bssid);
  if (!pr)
    return;

  pr->ch = ch;
  pr->rssi = rssi;
  pr->last_seen = millis() / 1000;

  int offset = 12;
  while (offset + 2 <= payload_len) {
    uint8_t eid = payload[offset];
    uint8_t elen = payload[offset + 1];
    if (offset + 2 + elen > payload_len)
      break;
    const uint8_t *edata = payload + offset + 2;

    if (eid == 0 && elen > 0 && elen <= 32) {
      memcpy(pr->ssid, edata, elen);
      pr->ssid[elen] = 0;
    } else if (eid == 12) {
      qp_parse_edca(pr, edata, elen);
    } else if (eid == 221 && elen >= 4) {
      qp_parse_wmm(pr, edata, elen);
    }

    offset += 2 + elen;
  }
}

static String qp_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static String qp_json_all() {
  String s = "{\"count\":" + String(g_qp.count);
  s += ",\"frames_parsed\":" + String(g_qp.frames_parsed) + ",\"records\":[";
  bool first = true;
  for (int i = 0; i < QP_MAX_APS; i++) {
    QosProfile &pr = g_qp.aps[i];
    if (!pr.active)
      continue;
    if (!first)
      s += ",";
    first = false;
    s += "{\"bssid\":\"" + qp_mac_str(pr.bssid) + "\"";
    s += ",\"ssid\":\"" + String(pr.ssid) + "\"";
    s += ",\"ch\":" + String(pr.ch);
    s += ",\"wmm\":" + String(pr.wmm_valid ? 1 : 0);
    s += ",\"edca\":" + String(pr.edca_param_valid ? 1 : 0);
    s += ",\"edca_ver\":" + String(pr.edca_update_count);
    s += ",\"ac\":[";
    for (int j = 0; j < QP_AC_COUNT; j++) {
      if (j)
        s += ",";
      s += "{\"name\":\"" + String(QP_AC_NAMES[j]) + "\"";
      s += ",\"aifsn\":" + String(pr.ac[j].aifsn);
      s += ",\"cw_min\":" + String((1 << pr.ac[j].ecw_min) - 1);
      s += ",\"cw_max\":" + String((1 << pr.ac[j].ecw_max) - 1);
      s += ",\"txop_us\":" + String(pr.ac[j].txop * 32);
      s += ",\"acm\":" + String(pr.ac[j].acm ? 1 : 0) + "}";
    }
    s += "]}";
  }
  s += "]}";
  return s;
}

static void qp_routes() {
  extern WebServer server;
  server.on("/api/qos_profiler/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_qp.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/qos_profiler/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_qp.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/qos_profiler/all", HTTP_GET,
            []() { server.send(200, "application/json", qp_json_all()); });
  server.on("/api/qos_profiler/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_qp, 0, sizeof(g_qp));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
