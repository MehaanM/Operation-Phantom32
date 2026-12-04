#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// power_constraint_inject: Inject Power Constraint IE with crafted local power limits
static bool pci_running = false;
static TaskHandle_t pci_task = nullptr;
static uint32_t pci_count = 0;
static uint32_t pci_errors = 0;

static void pci_run(void *) {
  pci_count = 0;
  pci_errors = 0;
  while (pci_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    pci_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  pci_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pci_start(const String &q) {
  if (pci_running)
    return false;
  pci_running = true;
  xTaskCreate(pci_run, "power_constraint_inject", 4096, nullptr, 5, &pci_task);
  return true;
}

static void pci_stop() {
  pci_running = false;
}

static void pci_routes() {
  extern WebServer server;
  server.on("/api/power constraint inject/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("power constraint inject", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/power constraint inject/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("power constraint inject");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/power constraint inject/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(pci_running ? 1 : 0) + ",\"count\":" + String(pci_count) +
                    ",\"errors\":" + String(pci_errors) + "}");
  });
}
