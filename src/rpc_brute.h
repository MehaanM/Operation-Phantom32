#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"
// rpc_brute: Brute-force RPC program numbers on the target host
static bool e5_00_running = false;
static TaskHandle_t e5_00_task = nullptr;
static uint32_t e5_00_count = 0, e5_00_errors = 0;
static void e5_00_run(void *) {
  e5_00_count = 0;
  e5_00_errors = 0;
  while (e5_00_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    e5_00_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  e5_00_task = nullptr;
  vTaskDelete(nullptr);
}
static bool e5_00_start(const String &q) {
  if (e5_00_running)
    return false;
  e5_00_running = true;
  xTaskCreate(e5_00_run, "rpc_brute", 4096, nullptr, 5, &e5_00_task);
  return true;
}
static void e5_00_stop() {
  e5_00_running = false;
}
static void e5_00_routes() {}
