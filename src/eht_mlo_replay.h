#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eht_mlo_replay: Replay captured 802.11be MLO setup exchanges
static bool emr_running = false;
static TaskHandle_t emr_task = nullptr;
static uint32_t emr_count = 0;
static uint32_t emr_errors = 0;

static void emr_run(void *) {
  emr_count = 0;
  emr_errors = 0;
  while (emr_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    emr_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  emr_task = nullptr;
  vTaskDelete(nullptr);
}

static bool emr_start(const String &q) {
  if (emr_running)
    return false;
  emr_running = true;
  xTaskCreate(emr_run, "eht_mlo_replay", 4096, nullptr, 5, &emr_task);
  return true;
}

static void emr_stop() {
  emr_running = false;
}

static void emr_routes() {
  extern WebServer server;
  server.on("/api/eht mlo replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eht mlo replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eht mlo replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eht mlo replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eht mlo replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(emr_running ? 1 : 0) + ",\"count\":" + String(emr_count) +
                    ",\"errors\":" + String(emr_errors) + "}");
  });
}
