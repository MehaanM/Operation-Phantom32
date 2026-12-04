#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// upnp_scan: Scan for UPnP devices and enumerate exposed services
static bool us_running = false;
static TaskHandle_t us_task = nullptr;
static uint32_t us_count = 0;
static uint32_t us_errors = 0;

static void us_run(void *) {
  us_count = 0;
  us_errors = 0;
  while (us_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    us_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  us_task = nullptr;
  vTaskDelete(nullptr);
}

static bool us_start(const String &q) {
  if (us_running)
    return false;
  us_running = true;
  xTaskCreate(us_run, "upnp_scan", 4096, nullptr, 5, &us_task);
  return true;
}

static void us_stop() {
  us_running = false;
}

static void us_routes() {
  extern WebServer server;
  server.on("/api/upnp scan/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("upnp scan", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/upnp scan/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("upnp scan");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/upnp scan/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(us_running ? 1 : 0) + ",\"count\":" + String(us_count) +
                    ",\"errors\":" + String(us_errors) + "}");
  });
}
