// ir_blaster.cpp — Infrared TX / learn tool (ADR-009 translation unit). Blasts
// TV power-off codes through an IR LED using a 38 kHz LEDC carrier, and learns a
// remote's raw timing from an IR receiver for exact replay. Protocol encoding
// lives in ir_proto.h; this file owns the carrier, the GPIO transport, the
// capture buffer and the HTTP API.
#include "ir_blaster.h"
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "auth_manager.h"  // auth_check, auth_check_post, auth_reject
#include "ir_proto.h"
#include "module.h"  // tool_start, tool_stop, WebServer

extern WebServer server;

#define IR_LEDC_CH 4
#define IR_CARRIER_HZ 38000
#define IR_RAW_MAX 256

static bool ir_running = false;
static TaskHandle_t ir_taskh = nullptr;
static int ir_tx_pin = 4;
static int ir_rx_pin = 15;
static char ir_mode[8] = "tvoff";
static uint32_t ir_tx_count = 0;
static char ir_status[48] = "idle";

// Learned raw timing (microseconds, mark/space alternating from index 0).
static volatile uint16_t ir_raw[IR_RAW_MAX];
static volatile int ir_raw_len = 0;
static volatile uint32_t ir_last_us = 0;
static volatile bool ir_capturing = false;
static int ir_learned_len = 0;

// ── Carrier TX ───────────────────────────────────────────────────────────────
// Arduino core 3.x (ESP32-C6 / IDF5) replaced the channel-based LEDC API with a
// pin-based one (ledcAttach / ledcWrite(pin,...) / ledcDetach). Wrap both styles
// so the carrier code below reads the same on every core version.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
static inline void ir_ledc_begin() {
  ledcAttach(ir_tx_pin, IR_CARRIER_HZ, 8);
}
static inline void ir_ledc_write(uint32_t duty) {
  ledcWrite(ir_tx_pin, duty);
}
static inline void ir_ledc_end() {
  ledcDetach(ir_tx_pin);
}
#else
static inline void ir_ledc_begin() {
  ledcSetup(IR_LEDC_CH, IR_CARRIER_HZ, 8);
  ledcAttachPin(ir_tx_pin, IR_LEDC_CH);
}
static inline void ir_ledc_write(uint32_t duty) {
  ledcWrite(IR_LEDC_CH, duty);
}
static inline void ir_ledc_end() {
  ledcDetachPin(ir_tx_pin);
}
#endif

static void ir_carrier_begin() {
  ir_ledc_begin();
  ir_ledc_write(0);
}

static void ir_carrier_end() {
  ir_ledc_write(0);
  ir_ledc_end();
}

// Send a mark/space timing array (index 0 is a mark). A mark gates the 38 kHz
// carrier on at 50 % duty; a space turns it off.
static void ir_send_raw(const uint16_t *t, int n) {
  for (int i = 0; i < n; i++) {
    ir_ledc_write((i & 1) ? 0 : 128);
    delayMicroseconds(t[i]);
  }
  ir_ledc_write(0);
  ir_tx_count++;
}

static void ir_blast_tv() {
  ir_carrier_begin();
  uint16_t buf[80];
  for (int i = 0; i < IR_TV_POWER_COUNT; i++) {
    int n = ir_encode_entry(&IR_TV_POWER[i], buf, 80);
    if (n <= 0)
      continue;
    ir_send_raw(buf, n);  // send each code twice for reliability
    delay(40);
    ir_send_raw(buf, n);
    delay(60);
  }
  ir_carrier_end();
  snprintf(ir_status, sizeof(ir_status), "blasted %d codes", IR_TV_POWER_COUNT);
}

static void ir_replay_learned() {
  if (ir_learned_len <= 0) {
    snprintf(ir_status, sizeof(ir_status), "nothing learned");
    return;
  }
  ir_carrier_begin();
  uint16_t buf[IR_RAW_MAX];
  int n = ir_learned_len < IR_RAW_MAX ? ir_learned_len : IR_RAW_MAX;
  for (int i = 0; i < n; i++)
    buf[i] = ir_raw[i];
  ir_send_raw(buf, n);
  ir_carrier_end();
  snprintf(ir_status, sizeof(ir_status), "replayed %d edges", n);
}

// ── Learn (RX capture) ───────────────────────────────────────────────────────
static void IRAM_ATTR ir_rx_isr() {
  uint32_t now = micros();
  uint32_t d = now - ir_last_us;
  ir_last_us = now;
  if (ir_capturing && ir_raw_len < IR_RAW_MAX) {
    if (d > 65535)
      d = 65535;
    ir_raw[ir_raw_len] = (uint16_t)d;
    ir_raw_len++;
  }
}

static void ir_learn() {
  pinMode(ir_rx_pin, INPUT);
  ir_raw_len = 0;
  ir_last_us = micros();
  ir_capturing = true;
  attachInterrupt(digitalPinToInterrupt(ir_rx_pin), ir_rx_isr, CHANGE);
  snprintf(ir_status, sizeof(ir_status), "waiting for remote...");

  uint32_t t0 = millis();
  // Capture until a long idle gap follows some edges, or a 15 s timeout.
  while (ir_running && millis() - t0 < 15000) {
    if (ir_raw_len > 4 && (micros() - ir_last_us) > 150000UL)
      break;
    delay(5);
  }
  ir_capturing = false;
  detachInterrupt(digitalPinToInterrupt(ir_rx_pin));

  // Drop the leading idle gap (first recorded delta) so replay starts on a mark.
  if (ir_raw_len > 1) {
    for (int i = 1; i < ir_raw_len; i++)
      ir_raw[i - 1] = ir_raw[i];
    ir_learned_len = ir_raw_len - 1;
  } else {
    ir_learned_len = 0;
  }
  snprintf(ir_status, sizeof(ir_status), "learned %d edges", ir_learned_len);
}

static void ir_run(void *) {
  if (strcmp(ir_mode, "learn") == 0)
    ir_learn();
  else if (strcmp(ir_mode, "replay") == 0)
    ir_replay_learned();
  else
    ir_blast_tv();

  while (ir_running)
    vTaskDelay(pdMS_TO_TICKS(200));
  ir_taskh = nullptr;
  vTaskDelete(nullptr);
}

bool ir_start(const String &q) {
  if (ir_running)
    return false;
  int i;
  if ((i = q.indexOf("tx=")) >= 0)
    ir_tx_pin = q.substring(i + 3).toInt();
  if ((i = q.indexOf("rx=")) >= 0)
    ir_rx_pin = q.substring(i + 3).toInt();
  strcpy(ir_mode, "tvoff");
  if ((i = q.indexOf("mode=")) >= 0) {
    String m = q.substring(i + 5);
    if (m.startsWith("learn"))
      strcpy(ir_mode, "learn");
    else if (m.startsWith("replay"))
      strcpy(ir_mode, "replay");
  }
  ir_running = true;
  xTaskCreate(ir_run, "ir", 4096, nullptr, 5, &ir_taskh);
  return true;
}

void ir_stop() {
  ir_running = false;
}

void ir_routes() {
  server.on("/api/ir/start", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    String q = server.hasArg("plain") ? server.arg("plain") : "";
    bool ok = tool_start("ir", q);
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });

  server.on("/api/ir/stop", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    tool_stop("ir");
    server.send(200, "application/json", "{\"ok\":1}");
  });

  server.on("/api/ir/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    char j[160];
    snprintf(j, sizeof(j),
             "{\"running\":%d,\"mode\":\"%s\",\"tx_count\":%lu,\"codes\":%d,\"learned\":%d,"
             "\"status\":\"%s\"}",
             ir_running ? 1 : 0, ir_mode, (unsigned long)ir_tx_count, IR_TV_POWER_COUNT,
             ir_learned_len, ir_status);
    server.send(200, "application/json", j);
  });
}
