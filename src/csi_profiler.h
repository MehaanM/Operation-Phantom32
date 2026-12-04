#pragma once
// csi_profiler.h — Channel State Information (CSI) profile extractor.
// Collects per-frame RSSI, noise floor, and estimated SNR to build
// per-link CSI profiles useful for localization and anomaly detection.
// Prefix: csi_

#include <Arduino.h>

#define CSI_MAX_LINKS 32
#define CSI_WINDOW 16  // sliding window of measurements

struct CsiLink {
  bool active;
  uint8_t src[6];
  uint8_t dst[6];
  uint8_t ch;

  // Rolling measurements
  int8_t rssi[CSI_WINDOW];
  int8_t noise[CSI_WINDOW];
  uint8_t head;
  uint8_t count;

  // Computed stats
  int16_t rssi_mean;  // scaled ×10
  int16_t rssi_std;   // scaled ×10
  int8_t snr_mean;
  uint32_t frames;
  uint32_t last_seen;
};

static struct {
  CsiLink links[CSI_MAX_LINKS];
  uint8_t count;
  uint32_t total_frames;
  bool running;
} g_csi = {};

static bool csi_mac_eq(const uint8_t *a, const uint8_t *b) {
  return memcmp(a, b, 6) == 0;
}

static CsiLink *csi_find(const uint8_t *src, const uint8_t *dst) {
  for (int i = 0; i < CSI_MAX_LINKS; i++)
    if (g_csi.links[i].active && csi_mac_eq(g_csi.links[i].src, src) &&
        csi_mac_eq(g_csi.links[i].dst, dst))
      return &g_csi.links[i];
  return nullptr;
}

static CsiLink *csi_alloc(const uint8_t *src, const uint8_t *dst, uint8_t ch) {
  for (int i = 0; i < CSI_MAX_LINKS; i++) {
    if (!g_csi.links[i].active) {
      memset(&g_csi.links[i], 0, sizeof(g_csi.links[i]));
      g_csi.links[i].active = true;
      memcpy(g_csi.links[i].src, src, 6);
      memcpy(g_csi.links[i].dst, dst, 6);
      g_csi.links[i].ch = ch;
      g_csi.count++;
      return &g_csi.links[i];
    }
  }
  uint32_t oldest = UINT32_MAX;
  int idx = 0;
  for (int i = 0; i < CSI_MAX_LINKS; i++)
    if (g_csi.links[i].last_seen < oldest) {
      oldest = g_csi.links[i].last_seen;
      idx = i;
    }
  memset(&g_csi.links[idx], 0, sizeof(g_csi.links[0]));
  g_csi.links[idx].active = true;
  memcpy(g_csi.links[idx].src, src, 6);
  memcpy(g_csi.links[idx].dst, dst, 6);
  g_csi.links[idx].ch = ch;
  return &g_csi.links[idx];
}

static void csi_update_stats(CsiLink *lnk) {
  if (lnk->count == 0)
    return;
  int32_t sum = 0;
  for (int i = 0; i < lnk->count; i++)
    sum += lnk->rssi[i];
  lnk->rssi_mean = (int16_t)(sum * 10 / lnk->count);

  int32_t var = 0;
  int32_t mean_i = sum / lnk->count;
  for (int i = 0; i < lnk->count; i++) {
    int32_t d = lnk->rssi[i] - mean_i;
    var += d * d;
  }
  lnk->rssi_std = (int16_t)((int32_t)(var * 10 / lnk->count));  // variance ×10

  // SNR estimate: rssi - noise
  int32_t noise_sum = 0;
  for (int i = 0; i < lnk->count; i++)
    noise_sum += lnk->noise[i];
  int8_t noise_mean = (int8_t)(noise_sum / lnk->count);
  lnk->snr_mean = (int8_t)(mean_i - noise_mean);
}

void csi_ingest(const uint8_t *src, const uint8_t *dst, int8_t rssi, int8_t noise, uint8_t ch) {
  if (!g_csi.running)
    return;
  if (!src || !dst)
    return;
  g_csi.total_frames++;

  CsiLink *lnk = csi_find(src, dst);
  if (!lnk)
    lnk = csi_alloc(src, dst, ch);
  if (!lnk)
    return;

  // Insert into rolling window
  uint8_t pos = lnk->head;
  lnk->rssi[pos] = rssi;
  lnk->noise[pos] = noise;
  lnk->head = (lnk->head + 1) % CSI_WINDOW;
  if (lnk->count < CSI_WINDOW)
    lnk->count++;
  lnk->frames++;
  lnk->last_seen = millis() / 1000;

  // Update stats every 4 frames
  if (lnk->frames % 4 == 0)
    csi_update_stats(lnk);
}

static String csi_mac_str(const uint8_t *m) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static void csi_routes() {
  extern WebServer server;
  server.on("/api/csi/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_csi.running = true;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/csi/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    g_csi.running = false;
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/csi/all", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String s = "{\"links\":" + String(g_csi.count) + ",\"records\":[";
    bool first = true;
    for (int i = 0; i < CSI_MAX_LINKS; i++) {
      CsiLink &l = g_csi.links[i];
      if (!l.active)
        continue;
      if (!first)
        s += ",";
      first = false;
      s += "{\"src\":\"" + csi_mac_str(l.src) + "\"";
      s += ",\"dst\":\"" + csi_mac_str(l.dst) + "\"";
      s += ",\"ch\":" + String(l.ch);
      s += ",\"rssi_mean\":" + String(l.rssi_mean / 10);
      s += ",\"snr_mean\":" + String(l.snr_mean);
      s += ",\"frames\":" + String(l.frames) + "}";
    }
    s += "]}";
    server.send(200, "application/json", s);
  });
  server.on("/api/csi/clear", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    memset(&g_csi, 0, sizeof(g_csi));
    server.send(200, "application/json", "{\"ok\":1}");
  });
}
