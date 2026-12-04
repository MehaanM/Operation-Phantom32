#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// software_ap_detect: Detect software-defined AP implementations
static bool sad_running = false;
static TaskHandle_t sad_task = nullptr;
static uint32_t sad_count = 0;
static uint32_t sad_errors = 0;

static void sad_run(void *) {
  sad_count = 0;
  sad_errors = 0;
  while (sad_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    sad_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  sad_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sad_start(const String &q) {
  if (sad_running)
    return false;
  sad_running = true;
  xTaskCreate(sad_run, "software_ap_detect", 4096, nullptr, 5, &sad_task);
  return true;
}

static void sad_stop() {
  sad_running = false;
}

static void sad_routes() {
  extern WebServer server;
  server.on("/api/software ap detect/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("software ap detect", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/software ap detect/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("software ap detect");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/software ap detect/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sad_running ? 1 : 0) + ",\"count\":" + String(sad_count) +
                    ",\"errors\":" + String(sad_errors) + "}");
  });
}
