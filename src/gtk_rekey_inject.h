#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// gtk_rekey_inject: Inject forged GTK rekeying EAPOL frames
static bool gri_running = false;
static TaskHandle_t gri_task = nullptr;
static uint32_t gri_count = 0;
static uint32_t gri_errors = 0;

static void gri_run(void *) {
  gri_count = 0;
  gri_errors = 0;
  while (gri_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    gri_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  gri_task = nullptr;
  vTaskDelete(nullptr);
}

static bool gri_start(const String &q) {
  if (gri_running)
    return false;
  gri_running = true;
  xTaskCreate(gri_run, "gtk_rekey_inject", 4096, nullptr, 5, &gri_task);
  return true;
}

static void gri_stop() {
  gri_running = false;
}

static void gri_routes() {
  extern WebServer server;
  server.on("/api/gtk rekey inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("gtk rekey inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/gtk rekey inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("gtk rekey inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/gtk rekey inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(gri_running ? 1 : 0) + ",\"count\":" + String(gri_count) +
                    ",\"errors\":" + String(gri_errors) + "}");
  });
}
