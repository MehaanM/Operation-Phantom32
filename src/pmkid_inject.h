#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pmkid_inject: Inject EAPOL frames carrying forged PMKIDs
static bool pi1_running = false;
static TaskHandle_t pi1_task = nullptr;
static uint32_t pi1_count = 0;
static uint32_t pi1_errors = 0;

static void pi1_run(void *) {
  pi1_count = 0;
  pi1_errors = 0;
  while (pi1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pi1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pi1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pi1_start(const String &q) {
  if (pi1_running)
    return false;
  pi1_running = true;
  xTaskCreate(pi1_run, "pmkid_inject", 4096, nullptr, 5, &pi1_task);
  return true;
}

static void pi1_stop() {
  pi1_running = false;
}

static void pi1_routes() {
  extern WebServer server;
  server.on("/api/pmkid inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pmkid inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pmkid inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pmkid inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pmkid inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pi1_running ? 1 : 0) + ",\"count\":" + String(pi1_count) +
                    ",\"errors\":" + String(pi1_errors) + "}");
  });
}
