#pragma once
// dpp_probe.h — 802.11 DPP (Device Provisioning Protocol / Wi-Fi Easy Connect) probe.
// Sends DPP Authentication Request frames to discover DPP-capable devices
// and probe for enrollee/configurator role vulnerabilities.
// Prefix: dpp_

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "frames.h"
#include "module.h"
#include "safety.h"

#define DPP_MAX_RECORDS 16

static bool dpp_running = false;
static TaskHandle_t dpp_task = nullptr;
static volatile uint32_t dpp_errors = 0;
static uint8_t dpp_target[6];
static uint8_t dpp_src[6];
static uint8_t dpp_ch = 6;
static uint32_t dpp_sent = 0;
static uint32_t dpp_responded = 0;

struct DppRecord {
  bool active;
  uint8_t mac[6];
  uint32_t last_seen;
  bool responded;    // Sent Auth Response back
  bool is_enrollee;  // Responded as Enrollee role
  bool is_configurator;
  uint8_t protocol_ver;  // DPP version (1=DPP R1, 2=DPP R2, 3=R3)
};

static DppRecord dpp_records[DPP_MAX_RECORDS];

static String dpp_get(const String &q, const char *k) {
  int i = q.indexOf(String(k) + "=");
  if (i < 0)
    return "";
  i += strlen(k) + 1;
  int e = q.indexOf('&', i);
  return q.substring(i, e < 0 ? q.length() : e);
}

// DPP Authentication Request: Public Action (4), DPP action (0x1A via Wi-Fi Alliance OUI)
static size_t dpp_build_auth_req(uint8_t *buf, const uint8_t *dst, const uint8_t *src,
                                 uint8_t dialog_token) {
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

  *p++ = 0x09;  // Public Action (Vendor-specific: 0x09)
  *p++ = 0x50;
  *p++ = 0x6f;
  *p++ = 0x9a;  // Wi-Fi Alliance OUI
  *p++ = 0x1a;  // DPP subtype
  *p++ = dialog_token;

  // DPP attributes: Status (attr 0x1004) + Initiator Bootstrapping Key Hash
  // Status = OK (0)
  *p++ = 0x04;
  *p++ = 0x10;  // Status attr type (LE16)
  *p++ = 0x01;
  *p++ = 0x00;  // Length 1
  *p++ = 0x00;  // Status: OK

  // Initiator Bootstrapping Key Hash (32 bytes, random)
  *p++ = 0x01;
  *p++ = 0x10;  // Initiator Bootstrapping Key Hash attr (LE16)
  *p++ = 0x20;
  *p++ = 0x00;  // Length 32
  esp_fill_random(p, 32);
  p += 32;

  // Responder Bootstrapping Key Hash (32 bytes, zeroed — we don't know it)
  *p++ = 0x02;
  *p++ = 0x10;
  *p++ = 0x20;
  *p++ = 0x00;
  memset(p, 0, 32);
  p += 32;

  // Protocol version
  *p++ = 0x08;
  *p++ = 0x10;
  *p++ = 0x01;
  *p++ = 0x00;
  *p++ = 0x02;  // DPP R2

  return (size_t)(p - buf);
}

static void dpp_run(void *) {
  uint8_t frame[128];
  uint8_t token = 1;
  dpp_errors = 0;

  while (dpp_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }

    size_t n = dpp_build_auth_req(frame, dpp_target, dpp_src, token++);
    if (token == 0)
      token = 1;

    esp_err_t err = esp_wifi_80211_tx(WIFI_IF_AP, frame, n, false);
    if (err == ESP_OK)
      dpp_sent++;
    else if (++dpp_errors == 1)
      Serial.printf("[dpp_probe] TX: %s\n", esp_err_to_name(err));

    vTaskDelay(pdMS_TO_TICKS(500));  // DPP probes are low-rate
  }
  dpp_task = nullptr;
  vTaskDelete(nullptr);
}

void dpp_on_response(const uint8_t *src_mac, bool is_enrollee, uint8_t ver) {
  dpp_responded++;
  for (int i = 0; i < DPP_MAX_RECORDS; i++) {
    if (!dpp_records[i].active) {
      dpp_records[i] = {};
      dpp_records[i].active = true;
      memcpy(dpp_records[i].mac, src_mac, 6);
      dpp_records[i].responded = true;
      dpp_records[i].is_enrollee = is_enrollee;
      dpp_records[i].is_configurator = !is_enrollee;
      dpp_records[i].protocol_ver = ver;
      dpp_records[i].last_seen = millis() / 1000;
      return;
    }
  }
}

static bool dpp_start(const String &q) {
  String tgt = dpp_get(q, "target");
  if (tgt.length() != 17)
    return false;
  unsigned _t[6] = {0};
  if (sscanf(tgt.c_str(), "%x:%x:%x:%x:%x:%x", &_t[0], &_t[1], &_t[2], &_t[3], &_t[4], &_t[5]) != 6)
    return false;
  for (int i = 0; i < 6; i++)
    dpp_target[i] = (uint8_t)_t[i];

  String ch = dpp_get(q, "ch");
  if (ch.length())
    dpp_ch = ch.toInt();
  if (dpp_ch)
    esp_wifi_set_channel(dpp_ch, WIFI_SECOND_CHAN_NONE);

  esp_fill_random(dpp_src, 6);
  dpp_src[0] = (dpp_src[0] & 0xfe) | 0x02;
  dpp_sent = 0;
  dpp_responded = 0;
  dpp_errors = 0;
  memset(dpp_records, 0, sizeof(dpp_records));
  dpp_running = true;
  xTaskCreate(dpp_run, "dpp_probe", 4096, nullptr, 5, &dpp_task);
  return true;
}

static void dpp_stop() {
  dpp_running = false;
}

static void dpp_routes() {
  extern WebServer server;
  server.on("/api/dpp_probe/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String q;
    for (int i = 0; i < server.args(); i++) {
      if (i)
        q += '&';
      q += server.argName(i) + '=' + server.arg(i);
    }
    bool ok = tool_start("dpp_probe", q);
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0,\"err\":\"busy\"}");
  });
  server.on("/api/dpp_probe/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("dpp_probe");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/dpp_probe/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(dpp_running ? 1 : 0) + ",\"sent\":" + String(dpp_sent) +
                    ",\"responded\":" + String(dpp_responded) +
                    ",\"errors\":" + String(dpp_errors) + "}");
  });
}
