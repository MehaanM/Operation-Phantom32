#pragma once
#include <WiFi.h>
#include <esp_wifi.h>
#include "frames.h"
#include "module.h"
#include "safety.h"

// rickroll: Beacon-spam Rick Astley lyrics as WiFi SSIDs
// Cycles through 16 lines of "Never Gonna Give You Up" on channels 1-13.
// Each line appears as a separate visible WiFi network.
// Prefix: "rr_"

static bool rr_running = false;
static TaskHandle_t rr_task = nullptr;
static uint32_t rr_sent = 0;
static uint32_t rr_errors = 0;

static const char *RR_LYRICS[] = {
    "01 Never gonna give you up",      "02 Never gonna let you down",
    "03 Never gonna run around",       "04 and desert you",
    "05 Never gonna make you cry",     "06 Never gonna say goodbye",
    "07 Never gonna tell a lie",       "08 and hurt you",
    "09 We've known each other",       "10 for so long",
    "11 Your heart's been aching but", "12 you're too shy to say it",
    "13 Inside we both know",          "14 what's been going on",
    "15 We know the game and",         "16 we're gonna play it",
};
#define RR_LINE_COUNT 16

static void rr_run(void *) {
  uint8_t frame[128];
  uint8_t bssid[6];

  while (rr_running) {
    for (uint8_t ch = 1; ch <= 13 && rr_running; ch++) {
      esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
      for (int i = 0; i < RR_LINE_COUNT && rr_running; i++) {
        // unique BSSID per lyric line so each shows as separate network
        bssid[0] = 0x02;
        bssid[1] = 0x52;
        bssid[2] = 0x49;
        bssid[3] = 0x43;
        bssid[4] = 0x4B;
        bssid[5] = (uint8_t)i;

        if (!safety_rate_ok(2)) {
          vTaskDelay(pdMS_TO_TICKS(20));
          i--;
          continue;
        }
        size_t n = f_beacon(frame, bssid, RR_LYRICS[i], ch, false, 0);
        if (esp_wifi_80211_tx(WIFI_IF_AP, frame, n, false) == ESP_OK)
          rr_sent++;
        else
          rr_errors++;
        vTaskDelay(pdMS_TO_TICKS(2));
      }
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  rr_running = false;
  g_active = nullptr;
  if (tool_wifi_resume)
    tool_wifi_resume();
  rr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool rr_start(const String &q) {
  if (rr_running)
    return false;
  rr_running = true;
  rr_sent = 0;
  rr_errors = 0;
  xTaskCreate(rr_run, "rickroll", 4096, nullptr, 5, &rr_task);
  return true;
}

static void rr_stop() {
  rr_running = false;
}

static void rr_routes() {
  extern WebServer server;
  server.on("/api/rickroll/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("rickroll", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/rickroll/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("rickroll");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/rickroll/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(rr_running ? 1 : 0) + ",\"sent\":" + String(rr_sent) +
                    ",\"errors\":" + String(rr_errors) + "}");
  });
}
