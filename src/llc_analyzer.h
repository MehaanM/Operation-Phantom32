#pragma once
// llc_analyzer.h — LLC/SNAP header analyzer for 802.11 data frames.
// Decodes LLC/SNAP headers to identify upper-layer protocols in captured
// data frames, building a protocol distribution table per BSSID.
// Prefix: llc_

#include <Arduino.h>

#define LLC_MAX_PROTOCOLS 24

struct LlcProtoEntry {
  bool active;
  uint16_t ethertype;
  char name[16];
  uint32_t frames;
  uint32_t last_seen;
  uint8_t sample_bssid[6];
};

static struct {
  LlcProtoEntry protos[LLC_MAX_PROTOCOLS];
  uint8_t count;
  uint32_t frames_seen;
  uint32_t non_llc;  // frames without LLC/SNAP header
  bool running;
} g_llc = {};

static const struct {
  uint16_t et;
  const char *name;
} LLC_KNOWN[] = {{0x0800, "IPv4"},    {0x0806, "ARP"},   {0x86DD, "IPv6"}, {0x8100, "802.1Q"},
                 {0x8847, "MPLS"},    {0x888E, "EAPOL"}, {0x88CC, "LLDP"}, {0x88E5, "MACsec"},
                 {0x8902, "802.3ah"}, {0x0000, nullptr}};

static const char *llc_ethertype_name(uint16_t et) {
  for (int i = 0; LLC_KNOWN[i].name; i++)
    if (LLC_KNOWN[i].et == et)
      return LLC_KNOWN[i].name;
  return "?";
}

static LlcProtoEntry *llc_find(uint16_t et) {
  for (int i = 0; i < LLC_MAX_PROTOCOLS; i++)
    if (g_llc.protos[i].active && g_llc.protos[i].ethertype == et)
      return &g_llc.protos[i];
  return nullptr;
}

static LlcProtoEntry *llc_alloc(uint16_t et) {
  for (int i = 0; i < LLC_MAX_PROTOCOLS; i++) {
    if (!g_llc.protos[i].active) {
      memset(&g_llc.protos[i], 0, sizeof(g_llc.protos[i]));
      g_llc.protos[i].active = true;
      g_llc.protos[i].ethertype = et;
      strncpy(g_llc.protos[i].name, llc_ethertype_name(et), 15);
      g_llc.count++;
      return &g_llc.protos[i];
    }
  }
  return nullptr;
}

// frame: raw 802.11 data frame; offset past 802.11 header to LLC/SNAP payload
// LLC/SNAP: AA AA 03 + OUI(3) + EtherType(2) = 8 bytes
void llc_ingest(const uint8_t *llc_start, int len, const uint8_t *bssid) {
  if (!g_llc.running)
    return;
  g_llc.frames_seen++;

  if (len < 8 || llc_start[0] != 0xaa || llc_start[1] != 0xaa || llc_start[2] != 0x03) {
    g_llc.non_llc++;
    return;
  }

  uint16_t ethertype = (uint16_t)((llc_start[6] << 8) | llc_start[7]);
  LlcProtoEntry *e = llc_find(ethertype);
  if (!e)
    e = llc_alloc(ethertype);
  if (!e)
    return;

  e->frames++;
  e->last_seen = millis() / 1000;
  if (bssid)
    memcpy(e->sample_bssid, bssid, 6);
}

static String llc_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static void llc_routes() {
  extern WebServer server;
  server.on("/api/llc/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_llc.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/llc/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_llc.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/llc/all", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String s = "{\"protos\":" + String(g_llc.count);
    s += ",\"frames\":" + String(g_llc.frames_seen);
    s += ",\"non_llc\":" + String(g_llc.non_llc);
    s += ",\"records\":[";
    bool first = true;
    for (int i = 0; i < LLC_MAX_PROTOCOLS; i++) {
      LlcProtoEntry &e = g_llc.protos[i];
      if (!e.active)
        continue;
      if (!first)
        s += ",";
      first = false;
      char hex[7];
      snprintf(hex, sizeof(hex), "0x%04X", e.ethertype);
      s += "{\"et\":\"" + String(hex) + "\"";
      s += ",\"name\":\"" + String(e.name) + "\"";
      s += ",\"frames\":" + String(e.frames) + "}";
    }
    s += "]}";
    server.send(200, "application/json", s);
  });
  server.on("/api/llc/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_llc, 0, sizeof(g_llc));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
