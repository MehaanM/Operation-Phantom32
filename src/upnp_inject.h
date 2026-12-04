#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// upnp_inject: Inject UPnP SOAP requests to control IoT devices
static bool ui1_running = false;
static TaskHandle_t ui1_task = nullptr;
static uint32_t ui1_count = 0;
static uint32_t ui1_errors = 0;

static void ui1_run(void *) {
  ui1_count = 0;
  ui1_errors = 0;
  while (ui1_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    ui1_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ui1_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ui1_start(const String &q) {
  if (ui1_running)
    return false;
  ui1_running = true;
  xTaskCreate(ui1_run, "upnp_inject", 4096, nullptr, 5, &ui1_task);
  return true;
}

static void ui1_stop() {
  ui1_running = false;
}

static void ui1_routes() {
  extern WebServer server;
  server.on("/api/upnp inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("upnp inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/upnp inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("upnp inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/upnp inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ui1_running ? 1 : 0) + ",\"count\":" + String(ui1_count) +
                    ",\"errors\":" + String(ui1_errors) + "}");
  });
}
