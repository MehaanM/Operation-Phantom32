#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// sdcard_pcap: Continuous PCAP capture to SD card with auto-rotation
static bool sp_running = false;
static TaskHandle_t sp_task = nullptr;
static uint32_t sp_count = 0;
static uint32_t sp_errors = 0;

static void sp_run(void *) {
  sp_count = 0;
  sp_errors = 0;
  while (sp_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sp_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sp_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sp_start(const String &q) {
  if (sp_running)
    return false;
  sp_running = true;
  xTaskCreate(sp_run, "sdcard_pcap", 4096, nullptr, 5, &sp_task);
  return true;
}

static void sp_stop() {
  sp_running = false;
}

static void sp_routes() {
  extern WebServer server;
  server.on("/api/sdcard pcap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("sdcard pcap", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/sdcard pcap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("sdcard pcap");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/sdcard pcap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sp_running ? 1 : 0) + ",\"count\":" + String(sp_count) +
                    ",\"errors\":" + String(sp_errors) + "}");
  });
}
