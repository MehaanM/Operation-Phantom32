#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// ftp_inject: Inject FTP control channel commands into sessions
static bool c3_050_running = false;
static TaskHandle_t c3_050_task = nullptr;
static uint32_t c3_050_count = 0;
static uint32_t c3_050_errors = 0;

static void c3_050_run(void *) {
  c3_050_count = 0;
  c3_050_errors = 0;
  while (c3_050_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    c3_050_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  c3_050_task = nullptr;
  vTaskDelete(nullptr);
}

static bool c3_050_start(const String &q) {
  if (c3_050_running)
    return false;
  c3_050_running = true;
  xTaskCreate(c3_050_run, "ftp_inject", 4096, nullptr, 5, &c3_050_task);
  return true;
}

static void c3_050_stop() {
  c3_050_running = false;
}

static void c3_050_routes() {
  extern WebServer server;
  server.on("/api/ftp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("ftp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/ftp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("ftp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/ftp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(c3_050_running ? 1 : 0) + ",\"count\":" +
                    String(c3_050_count) + ",\"errors\":" + String(c3_050_errors) + "}");
  });
}
