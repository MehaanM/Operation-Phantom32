#pragma once
// sa_query_tester.h — SA Query (Security Association Query) procedure tester.
// Sends SA Query Request frames to MFP-capable APs/clients to probe whether
// the SA Query response mechanism is implemented correctly.
// Prefix: saq_

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "frames.h"
#include "module.h"
#include "safety.h"

#define SAQ_MAX_RECORDS 16
#define SAQ_TIMEOUT_MS 500

struct SaqRecord {
  bool active;
  uint8_t bssid[6];
  uint8_t transaction_id[2];
  uint32_t sent_at;
  bool response_received;
  uint32_t rtt_ms;  // round-trip time if response received
};

static bool saq_running = false;
static TaskHandle_t saq_task = nullptr;
static volatile uint32_t saq_errors = 0;
static uint8_t saq_target[6];
static uint8_t saq_src[6];
static uint8_t saq_ch = 0;
static uint32_t saq_sent = 0;
static uint32_t saq_responded = 0;
static SaqRecord saq_records[SAQ_MAX_RECORDS];
static uint8_t saq_next_record = 0;
static uint8_t saq_tid = 0;

static String saq_get(const String &q, const char *k) {
  int i = q.indexOf(String(k) + "=");
  if (i < 0)
    return "";
  i += strlen(k) + 1;
  int e = q.indexOf('&', i);
  return q.substring(i, e < 0 ? q.length() : e);
}

// SA Query Request: category=8 (SA Query), action=0 (Request)
static size_t saq_build_request(uint8_t *buf, const uint8_t *dst, const uint8_t *src,
                                uint8_t tid_lo, uint8_t tid_hi) {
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

  *p++ = 0x08;  // category: SA Query
  *p++ = 0x00;  // action: SA Query Request
  *p++ = tid_lo;
  *p++ = tid_hi;

  return (size_t)(p - buf);
}

void saq_on_response(const uint8_t *src_mac, uint8_t tid_lo, uint8_t tid_hi) {
  for (int i = 0; i < SAQ_MAX_RECORDS; i++) {
    SaqRecord &r = saq_records[i];
    if (!r.active)
      continue;
    if (!memcmp(r.bssid, src_mac, 6) && r.transaction_id[0] == tid_lo &&
        r.transaction_id[1] == tid_hi) {
      if (!r.response_received) {
        r.response_received = true;
        r.rtt_ms = millis() - r.sent_at;
        saq_responded++;
      }
      return;
    }
  }
}

static void saq_run(void *) {
  uint8_t frame[32];
  saq_errors = 0;
  memset(saq_records, 0, sizeof(saq_records));

  while (saq_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }

    uint8_t tid_lo = saq_tid++;
    uint8_t tid_hi = saq_tid++;

    // Store record
    SaqRecord &r = saq_records[saq_next_record % SAQ_MAX_RECORDS];
    r.active = true;
    memcpy(r.bssid, saq_target, 6);
    r.transaction_id[0] = tid_lo;
    r.transaction_id[1] = tid_hi;
    r.sent_at = millis();
    r.response_received = false;
    r.rtt_ms = 0;
    saq_next_record++;

    size_t n = saq_build_request(frame, saq_target, saq_src, tid_lo, tid_hi);
    esp_err_t err = esp_wifi_80211_tx(WIFI_IF_AP, frame, n, false);
    if (err != ESP_OK)
      err = esp_wifi_80211_tx(WIFI_IF_STA, frame, n, false);

    if (err == ESP_OK)
      saq_sent++;
    else if (++saq_errors == 1)
      Serial.printf("[sa_query] TX: %s\n", esp_err_to_name(err));

    vTaskDelay(pdMS_TO_TICKS(200));
  }
  saq_task = nullptr;
  vTaskDelete(nullptr);
}

static bool saq_start(const String &q) {
  String tgt = saq_get(q, "target");
  if (tgt.length() != 17)
    return false;
  unsigned _t[6] = {0};
  if (sscanf(tgt.c_str(), "%x:%x:%x:%x:%x:%x", &_t[0], &_t[1], &_t[2], &_t[3], &_t[4], &_t[5]) != 6)
    return false;
  for (int i = 0; i < 6; i++)
    saq_target[i] = (uint8_t)_t[i];

  String src = saq_get(q, "src");
  if (src.length() == 17) {
    unsigned _s[6] = {0};
    sscanf(src.c_str(), "%x:%x:%x:%x:%x:%x", &_s[0], &_s[1], &_s[2], &_s[3], &_s[4], &_s[5]);
    for (int i = 0; i < 6; i++)
      saq_src[i] = (uint8_t)_s[i];
  } else {
    esp_fill_random(saq_src, 6);
    saq_src[0] = (saq_src[0] & 0xfe) | 0x02;
  }

  String ch = saq_get(q, "ch");
  if (ch.length())
    saq_ch = ch.toInt();
  if (saq_ch)
    esp_wifi_set_channel(saq_ch, WIFI_SECOND_CHAN_NONE);

  saq_sent = 0;
  saq_responded = 0;
  saq_errors = 0;
  saq_tid = 0;
  saq_running = true;
  xTaskCreate(saq_run, "sa_query", 4096, nullptr, 5, &saq_task);
  return true;
}

static void saq_stop() {
  saq_running = false;
}

static void saq_routes() {
  extern WebServer server;
  server.on("/api/sa_query/start", HTTP_POST, []() {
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
    bool ok = tool_start("sa_query_tester", q);
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0,\"err\":\"busy\"}");
  });
  server.on("/api/sa_query/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sa_query_tester");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sa_query/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    uint32_t avg_rtt = 0, rtt_count = 0;
    for (int i = 0; i < SAQ_MAX_RECORDS; i++)
      if (saq_records[i].active && saq_records[i].response_received) {
        avg_rtt += saq_records[i].rtt_ms;
        rtt_count++;
      }
    if (rtt_count)
      avg_rtt /= rtt_count;
    server.send(200, "application/json",
                "{\"running\":" + String(saq_running ? 1 : 0) + ",\"sent\":" + String(saq_sent) +
                    ",\"responded\":" + String(saq_responded) + ",\"avg_rtt_ms\":" +
                    String(avg_rtt) + ",\"errors\":" + String(saq_errors) + "}");
  });
}
