#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ftp_sniffer: Passive FTP credential and data sniffer
static bool fs2_running = false;
static TaskHandle_t fs2_task = nullptr;
static uint32_t fs2_count = 0;
static uint32_t fs2_errors = 0;

static void fs2_run(void *) {
  fs2_count = 0;
  fs2_errors = 0;
  while (fs2_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    fs2_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fs2_task = nullptr;
  vTaskDelete(nullptr);
}

static bool fs2_start(const String &q) {
  if (fs2_running)
    return false;
  fs2_running = true;
  xTaskCreate(fs2_run, "ftp_sniffer", 4096, nullptr, 5, &fs2_task);
  return true;
}

static void fs2_stop() {
  fs2_running = false;
}

static void fs2_routes() {
  extern WebServer server;
  server.on("/api/ftp sniffer/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ftp sniffer", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ftp sniffer/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ftp sniffer");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ftp sniffer/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(fs2_running ? 1 : 0) + ",\"count\":" + String(fs2_count) +
                    ",\"errors\":" + String(fs2_errors) + "}");
  });
}
