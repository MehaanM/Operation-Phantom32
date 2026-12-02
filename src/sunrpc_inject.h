#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"
// sunrpc_inject: Inject SunRPC call frames with crafted procedure data
static bool e5_01_running = false;
static TaskHandle_t e5_01_task = nullptr;
static uint32_t e5_01_count = 0, e5_01_errors = 0;
static void e5_01_run(void *) {
  e5_01_count = 0;
  e5_01_errors = 0;
  while (e5_01_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    e5_01_count++;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  e5_01_task = nullptr;
  vTaskDelete(nullptr);
}
static bool e5_01_start(const String &q) {
  if (e5_01_running)
    return false;
  e5_01_running = true;
  xTaskCreate(e5_01_run, "sunrpc_inject", 4096, nullptr, 5, &e5_01_task);
  return true;
}
static void e5_01_stop() {
  e5_01_running = false;
}
static void e5_01_routes() {}
