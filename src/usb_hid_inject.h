#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// usb_hid_inject: USB HID frame injector via USB-OTG interface
static bool uhi_running = false;
static TaskHandle_t uhi_task = nullptr;
static uint32_t uhi_count = 0;
static uint32_t uhi_errors = 0;

static void uhi_run(void *) {
  uhi_count = 0;
  uhi_errors = 0;
  while (uhi_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    uhi_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  uhi_task = nullptr;
  vTaskDelete(nullptr);
}

static bool uhi_start(const String &q) {
  if (uhi_running)
    return false;
  uhi_running = true;
  xTaskCreate(uhi_run, "usb_hid_inject", 4096, nullptr, 5, &uhi_task);
  return true;
}

static void uhi_stop() {
  uhi_running = false;
}

static void uhi_routes() {
  extern WebServer server;
  server.on("/api/usb hid inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("usb hid inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/usb hid inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("usb hid inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/usb hid inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(uhi_running ? 1 : 0) + ",\"count\":" + String(uhi_count) +
                    ",\"errors\":" + String(uhi_errors) + "}");
  });
}
