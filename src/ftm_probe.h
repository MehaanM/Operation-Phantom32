#pragma once
// ftm_probe.h — 802.11mc Fine Timing Measurement (FTM) probe.
// Sends FTM Request frames to discover FTM-capable APs and measure
// their response latency as a ranging/location-awareness primitive.
// Prefix: ftm_

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "frames.h"
#include "module.h"
#include "safety.h"

#define FTM_MAX_RECORDS 16

struct FtmResult {
  bool active;
  uint8_t bssid[6];
  char ssid[33];
  uint8_t ch;
  bool ftm_capable;    // AP advertised FTM Responder
  bool ftm_responded;  // AP replied to FTM Request
  uint32_t rtt_ns;     // round-trip time in ns (from FTM Response T1-T4)
  int8_t rssi;
  uint32_t last_seen;
};

static struct {
  FtmResult records[FTM_MAX_RECORDS];
  uint8_t count;
  uint32_t requests_sent;
  uint32_t responses_rx;
  bool running;
} g_ftm = {};

static bool ftm_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static FtmResult *ftm_find(const uint8_t *bssid) {
  for (int i = 0; i < FTM_MAX_RECORDS; i++)
    if (g_ftm.records[i].active && ftm_mac_eq(g_ftm.records[i].bssid, bssid))
      return &g_ftm.records[i];
  return nullptr;
}

static FtmResult *ftm_alloc(const uint8_t *bssid) {
  for (int i = 0; i < FTM_MAX_RECORDS; i++) {
    if (!g_ftm.records[i].active) {
      memset(&g_ftm.records[i], 0, sizeof(g_ftm.records[i]));
      g_ftm.records[i].active = true;
      memcpy(g_ftm.records[i].bssid, bssid, 6);
      g_ftm.count++;
      return &g_ftm.records[i];
    }
  }
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < FTM_MAX_RECORDS; i++)
    if (g_ftm.records[i].last_seen < oldest) {
      oldest = g_ftm.records[i].last_seen;
      idx = i;
    }
  memset(&g_ftm.records[idx], 0, sizeof(g_ftm.records[0]));
  g_ftm.records[idx].active = true;
  memcpy(g_ftm.records[idx].bssid, bssid, 6);
  return &g_ftm.records[idx];
}

// Scan beacon to detect FTM Responder capability in Extended Capabilities element
void ftm_ingest_beacon(const uint8_t *payload, int len, const uint8_t *bssid, int8_t rssi,
                       uint8_t ch) {
  if (!g_ftm.running || len < 12)
    return;

  FtmResult *r = ftm_find(bssid);
  if (!r)
    r = ftm_alloc(bssid);
  if (!r)
    return;
  r->ch = ch;
  r->rssi = rssi;
  r->last_seen = millis() / 1000;

  int offset = 12;
  while (offset + 2 <= len) {
    uint8_t eid = payload[offset];
    uint8_t elen = payload[offset + 1];
    if (offset + 2 + elen > len)
      break;
    const uint8_t *ed = payload + offset + 2;

    if (eid == 0 && elen <= 32) {
      memcpy(r->ssid, ed, elen);
      r->ssid[elen] = 0;
    } else if (eid == 127 && elen >= 7) {
      // Extended Capabilities: FTM Responder is bit 70 (byte 8, bit 6)
      if (elen >= 9)
        r->ftm_capable = (ed[8] >> 6) & 1;
    }
    offset += 2 + elen;
  }
}

// FTM Request: Public Action (4), Fine Timing Measurement Request (32)
static size_t ftm_build_request(uint8_t *buf, const uint8_t *dst, const uint8_t *src,
                                uint8_t bursts, uint8_t burst_period) {
  uint8_t *p = buf;
  *p++ = 0xd4;
  *p++ = 0x00;
  *p++ = 0x3a;
  *p++ = 0x01;
  memcpy(p, dst, 6);
  p += 6;
  memcpy(p, src, 6);
  p += 6;
  memcpy(p, dst, 6);
  p += 6;
  *p++ = 0x00;
  *p++ = 0x00;

  *p++ = 0x04;  // Public Action
  *p++ = 0x20;  // Fine Timing Measurement Request (32)
  *p++ = 0x01;  // Trigger bit set

  // FTM Parameters element (ID=206, ext ID=9 in some drafts)
  // Simplified: LCI request = 0, LCR request = 0, Num bursts = bursts
  *p++ = 206;
  *p++ = 9;              // Element + length
  *p++ = 0x00;           // Status indication=0, value=0, reserved
  *p++ = bursts & 0x0f;  // Number of Burst Exponent
  *p++ = burst_period;   // Burst Duration
  *p++ = 0x0a;           // Min Delta FTM: 10 (100µs)
  *p++ = 0x01;           // FTMs per Burst: 1
  *p++ = 0x00;           // Reserved
  *p++ = 0x01;           // Format and Bandwidth
  *p++ = 0x00;           // Burst Period (fractional)
  *p++ = 0x00;           // Reserved

  return (size_t)(p - buf);
}

static bool ftm_running = false;
static TaskHandle_t ftm_task_h = nullptr;
static uint8_t ftm_target[6];
static uint8_t ftm_src[6];
static uint8_t ftm_ch = 0;

static void ftm_run(void *) {
  uint8_t frame[64];
  while (ftm_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    FtmResult *r = ftm_find(ftm_target);
    if (r && !r->ftm_capable) {
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    size_t n = ftm_build_request(frame, ftm_target, ftm_src, 4, 10);
    esp_err_t err = esp_wifi_80211_tx(WIFI_IF_AP, frame, n, false);
    if (err == ESP_OK)
      g_ftm.requests_sent++;
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
  ftm_task_h = nullptr;
  vTaskDelete(nullptr);
}

static void ftm_routes() {
  extern WebServer server;
  server.on("/api/ftm_probe/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_ftm.running = true;
    String tgt = server.arg("target");
    if (tgt.length() == 17) {
      unsigned _t[6] = {0};
      sscanf(tgt.c_str(), "%x:%x:%x:%x:%x:%x", &_t[0], &_t[1], &_t[2], &_t[3], &_t[4], &_t[5]);
      for (int i = 0; i < 6; i++)
        ftm_target[i] = (uint8_t)_t[i];
      esp_fill_random(ftm_src, 6);
      ftm_src[0] = (ftm_src[0] & 0xfe) | 0x02;
      if (!ftm_task_h)
        xTaskCreate(ftm_run, "ftm_probe", 4096, nullptr, 4, &ftm_task_h);
    }
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ftm_probe/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_ftm.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ftm_probe/all", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String s = "{\"count\":" + String(g_ftm.count);
    s += ",\"req_sent\":" + String(g_ftm.requests_sent);
    s += ",\"records\":[";
    bool first = true;
    for (int i = 0; i < FTM_MAX_RECORDS; i++) {
      FtmResult &r = g_ftm.records[i];
      if (!r.active)
        continue;
      if (!first)
        s += ",";
      first = false;
      char mac[18];
      snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X", r.bssid[0], r.bssid[1],
               r.bssid[2], r.bssid[3], r.bssid[4], r.bssid[5]);
      s += "{\"bssid\":\"" + String(mac) + "\"";
      s += ",\"ssid\":\"" + String(r.ssid) + "\"";
      s += ",\"ch\":" + String(r.ch);
      s += ",\"ftm_capable\":" + String(r.ftm_capable ? 1 : 0);
      s += ",\"rtt_ns\":" + String(r.rtt_ns) + "}";
    }
    s += "]}";
    server.send(200, "application/json", s);
  });
}
