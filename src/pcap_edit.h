#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// pcap_edit: Edit specific fields in PCAP frames before replay
static bool m0667_running = false;
static TaskHandle_t m0667_task = nullptr;
static uint32_t m0667_count = 0;
static uint32_t m0667_errors = 0;

static void m0667_run(void *) {
  m0667_count = 0;
  m0667_errors = 0;
  while (m0667_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    m0667_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  m0667_task = nullptr;
  vTaskDelete(nullptr);
}

static bool m0667_start(const String &q) {
  if (m0667_running)
    return false;
  m0667_running = true;
  xTaskCreate(m0667_run, "pcap_edit", 4096, nullptr, 5, &m0667_task);
  return true;
}

static void m0667_stop() {
  m0667_running = false;
}

static void m0667_routes() {
  extern WebServer server;
  server.on("/api/pcap edit/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = tool_start("pcap edit", "");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap edit/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    tool_stop("pcap edit");
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap edit/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(m0667_running ? 1 : 0) + ",\"count\":" +
                    String(m0667_count) + ",\"errors\":" + String(m0667_errors) + "}");
  });
}
