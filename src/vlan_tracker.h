#pragma once
// vlan_tracker.h — 802.1q VLAN tag tracker.
// Passively identifies VLAN tags inside captured 802.11 data frames
// to map network segmentation in enterprise environments.
// Prefix: vt_

#include <Arduino.h>

#define VT_MAX_VLANS 32
#define VT_ETH_8021Q 0x8100

struct VlanRecord {
  bool active;
  uint16_t vlan_id;  // 12-bit VID
  uint8_t priority;  // 3-bit PCP
  bool dei;          // Drop Eligible Indicator
  uint32_t frames;
  uint32_t last_seen;
  uint8_t sample_src[6];  // source MAC of a frame on this VLAN
};

static struct {
  VlanRecord vlans[VT_MAX_VLANS];
  uint8_t count;
  uint32_t frames_scanned;
  uint32_t tagged_frames;
  bool running;
} g_vt = {};

static VlanRecord *vt_find(uint16_t vid) {
  for (int i = 0; i < VT_MAX_VLANS; i++)
    if (g_vt.vlans[i].active && g_vt.vlans[i].vlan_id == vid)
      return &g_vt.vlans[i];
  return nullptr;
}

static VlanRecord *vt_alloc(uint16_t vid) {
  for (int i = 0; i < VT_MAX_VLANS; i++) {
    if (!g_vt.vlans[i].active) {
      memset(&g_vt.vlans[i], 0, sizeof(g_vt.vlans[i]));
      g_vt.vlans[i].active = true;
      g_vt.vlans[i].vlan_id = vid;
      g_vt.count++;
      return &g_vt.vlans[i];
    }
  }
  return nullptr;  // table full
}

// frame: 802.11 data frame payload (after LLC/SNAP stripping)
// LLC/SNAP header: AA AA 03 00 00 00 [EtherType(2)]
// If EtherType == 0x8100, next 2 bytes = TCI (priority+DEI+VID), then inner EtherType
void vt_ingest_data(const uint8_t *llc_payload, int len, const uint8_t *src_mac) {
  if (!g_vt.running || len < 8)
    return;
  g_vt.frames_scanned++;

  // Check LLC/SNAP: AA AA 03 + OUI(3)
  if (llc_payload[0] != 0xaa || llc_payload[1] != 0xaa || llc_payload[2] != 0x03)
    return;

  // EtherType at offset 6
  uint16_t ethertype = (uint16_t)((llc_payload[6] << 8) | llc_payload[7]);
  if (ethertype != VT_ETH_8021Q || len < 12)
    return;

  // TCI: 3-bit PCP + 1-bit DEI + 12-bit VID
  uint16_t tci = (uint16_t)((llc_payload[8] << 8) | llc_payload[9]);
  uint8_t pcp = (tci >> 13) & 0x07;
  bool dei = (tci >> 12) & 0x01;
  uint16_t vid = tci & 0x0fff;

  g_vt.tagged_frames++;

  VlanRecord *r = vt_find(vid);
  if (!r)
    r = vt_alloc(vid);
  if (!r)
    return;

  r->frames++;
  r->priority = pcp;
  r->dei = dei;
  r->last_seen = millis() / 1000;
  if (src_mac)
    memcpy(r->sample_src, src_mac, 6);
}

static String vt_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static String vt_json_all() {
  String s = "{\"vlan_count\":" + String(g_vt.count);
  s += ",\"frames_scanned\":" + String(g_vt.frames_scanned);
  s += ",\"tagged\":" + String(g_vt.tagged_frames);
  s += ",\"vlans\":[";
  bool first = true;
  for (int i = 0; i < VT_MAX_VLANS; i++) {
    VlanRecord &r = g_vt.vlans[i];
    if (!r.active)
      continue;
    if (!first)
      s += ",";
    first = false;
    s += "{\"vid\":" + String(r.vlan_id);
    s += ",\"priority\":" + String(r.priority);
    s += ",\"dei\":" + String(r.dei ? 1 : 0);
    s += ",\"frames\":" + String(r.frames);
    s += ",\"last_seen\":" + String(r.last_seen);
    s += ",\"sample_src\":\"" + vt_mac_str(r.sample_src) + "\"}";
  }
  s += "]}";
  return s;
}

static void vt_routes() {
  extern WebServer server;
  server.on("/api/vlan_tracker/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_vt.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vlan_tracker/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_vt.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/vlan_tracker/all", HTTP_GET,
            []() { server.send(200, "application/json", vt_json_all()); });
  server.on("/api/vlan_tracker/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_vt, 0, sizeof(g_vt));
    g_vt.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
