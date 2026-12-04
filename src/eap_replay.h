#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// eap_replay: Replay captured enterprise EAP authentication exchanges
static bool er_running = false;
static TaskHandle_t er_task = nullptr;
static uint32_t er_count = 0;
static uint32_t er_errors = 0;

static void er_run(void *) {
  er_count = 0;
  er_errors = 0;
  while (er_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    er_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  er_task = nullptr;
  vTaskDelete(nullptr);
}

static bool er_start(const String &q) {
  if (er_running)
    return false;
  er_running = true;
  xTaskCreate(er_run, "eap_replay", 4096, nullptr, 5, &er_task);
  return true;
}

static void er_stop() {
  er_running = false;
}

static void er_routes() {
  extern WebServer server;
  server.on("/api/eap replay/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("eap replay", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/eap replay/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("eap replay");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/eap replay/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(er_running ? 1 : 0) + ",\"count\":" + String(er_count) +
                    ",\"errors\":" + String(er_errors) + "}");
  });
}
