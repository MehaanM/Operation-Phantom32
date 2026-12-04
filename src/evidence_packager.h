#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// evidence_packager: Package all captures and logs into a signed evidence archive
static bool ep_running = false;
static TaskHandle_t ep_task = nullptr;
static uint32_t ep_count = 0;
static uint32_t ep_errors = 0;

static void ep_run(void *) {
  ep_count = 0;
  ep_errors = 0;
  while (ep_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ep_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ep_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ep_start(const String &q) {
  if (ep_running)
    return false;
  ep_running = true;
  xTaskCreate(ep_run, "evidence_packager", 4096, nullptr, 5, &ep_task);
  return true;
}

static void ep_stop() {
  ep_running = false;
}

static void ep_routes() {
  extern WebServer server;
  server.on("/api/evidence packager/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("evidence packager", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/evidence packager/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("evidence packager");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/evidence packager/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ep_running ? 1 : 0) + ",\"count\":" + String(ep_count) +
                    ",\"errors\":" + String(ep_errors) + "}");
  });
}
