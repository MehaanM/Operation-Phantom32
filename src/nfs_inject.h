#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"
// nfs_inject: Inject NFS RPC frames to test file server handling
static bool d4_02_running = false;
static TaskHandle_t d4_02_task = nullptr;
static uint32_t d4_02_count = 0, d4_02_errors = 0;
static void d4_02_run(void *) {
  d4_02_count = 0;
  d4_02_errors = 0;
  while (d4_02_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    d4_02_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  d4_02_task = nullptr;
  vTaskDelete(nullptr);
}
static bool d4_02_start(const String &q) {
  if (d4_02_running)
    return false;
  d4_02_running = true;
  xTaskCreate(d4_02_run, "nfs_inject", 4096, nullptr, 5, &d4_02_task);
  return true;
}
static void d4_02_stop() {
  d4_02_running = false;
}
static void d4_02_routes() {}
