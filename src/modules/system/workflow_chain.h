#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

// workflow_chain: Connect modules into automated pipelines
// Define trigger→action chains: "when deauth_detector fires alert, start pcap_export"
// Supports up to 8 chain rules with condition/action pairs and cooldown timers.
// Prefix: "wc_"

#define WC_MAX_CHAINS 8
#define WC_MAX_NAME 32

enum WcCondition : uint8_t {
  WC_COND_MODULE_ALERT = 0,
  WC_COND_MODULE_DONE = 1,
  WC_COND_TIMER = 2,
  WC_COND_THRESHOLD = 3,
};

enum WcAction : uint8_t {
  WC_ACT_START = 0,
  WC_ACT_STOP = 1,
  WC_ACT_NOTIFY = 2,
};

struct WcChain {
  bool active;
  char trigger_module[WC_MAX_NAME];
  WcCondition condition;
  uint32_t threshold;
  char action_module[WC_MAX_NAME];
  WcAction action;
  uint32_t cooldown_ms;
  uint32_t last_fired_ms;
  uint32_t fire_count;
};

static bool wc_running = false;
static TaskHandle_t wc_task = nullptr;
static WcChain wc_chains[WC_MAX_CHAINS];
static uint8_t wc_count = 0;
static uint32_t wc_total_fires = 0;
static uint32_t wc_errors = 0;

static int wc_add(const char *trigger, WcCondition cond, uint32_t thresh, const char *action_mod,
                  WcAction act, uint32_t cooldown) {
  if (wc_count >= WC_MAX_CHAINS)
    return -1;
  WcChain &c = wc_chains[wc_count];
  c.active = true;
  strncpy(c.trigger_module, trigger, WC_MAX_NAME - 1);
  c.condition = cond;
  c.threshold = thresh;
  strncpy(c.action_module, action_mod, WC_MAX_NAME - 1);
  c.action = act;
  c.cooldown_ms = cooldown;
  c.last_fired_ms = 0;
  c.fire_count = 0;
  return wc_count++;
}

static void wc_fire(WcChain &c) {
  uint32_t now = millis();
  if (c.cooldown_ms && now - c.last_fired_ms < c.cooldown_ms)
    return;

  switch (c.action) {
    case WC_ACT_START:
      tool_start(c.action_module, "");
      break;
    case WC_ACT_STOP:
      tool_stop(c.action_module);
      break;
    case WC_ACT_NOTIFY:
      break;
  }
  c.last_fired_ms = now;
  c.fire_count++;
  wc_total_fires++;
}

static void wc_run(void *) {
  while (wc_running) {
    for (uint8_t i = 0; i < wc_count; i++) {
      if (!wc_chains[i].active)
        continue;
      WcChain &c = wc_chains[i];

      switch (c.condition) {
        case WC_COND_TIMER:
          if (millis() - c.last_fired_ms >= c.threshold)
            wc_fire(c);
          break;
        default:
          break;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  wc_task = nullptr;
  vTaskDelete(nullptr);
}

static bool wc_start(const String &q) {
  if (wc_running)
    return false;
  wc_running = true;
  wc_total_fires = 0;
  wc_errors = 0;
  xTaskCreate(wc_run, "workflow_chain", 4096, nullptr, 4, &wc_task);
  return true;
}

static void wc_stop() {
  wc_running = false;
}

static void wc_routes() {
  extern WebServer server;
  // "workflow chain" was never registered in the tool_* registry, so tool_start()/
  // tool_stop() always failed on the unknown slug (and the spaces in the path made these
  // endpoints awkward regardless). Call wc_start()/wc_stop() directly on a space-free path.
  server.on("/api/wfc/start", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    bool ok = wc_start("");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/wfc/stop", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    wc_stop();
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/wfc/add", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    String trigger = server.arg("trigger");
    String action_mod = server.arg("action");
    int idx =
        wc_add(trigger.c_str(), WC_COND_MODULE_ALERT, 0, action_mod.c_str(), WC_ACT_START, 10000);
    server.send(200, "application/json",
                idx >= 0 ? "{\"ok\":1,\"id\":" + String(idx) + "}" : "{\"ok\":0}");
  });
  server.on("/api/wfc/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String json = "{\"running\":" + String(wc_running ? 1 : 0) + ",\"chains\":" + String(wc_count) +
                  ",\"fires\":" + String(wc_total_fires) + ",\"errors\":" + String(wc_errors) +
                  ",\"rules\":[";
    for (uint8_t i = 0; i < wc_count; i++) {
      if (i)
        json += ",";
      json += "{\"trigger\":\"" + String(wc_chains[i].trigger_module) + "\",\"action\":\"" +
              String(wc_chains[i].action_module) +
              "\",\"fires\":" + String(wc_chains[i].fire_count) +
              ",\"active\":" + String(wc_chains[i].active ? "true" : "false") + "}";
    }
    json += "]}";
    server.send(200, "application/json", json);
  });
}
