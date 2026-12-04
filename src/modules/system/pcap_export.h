#pragma once
#include <Arduino.h>
#include <esp_wifi.h>
#include "module.h"
#include "safety.h"

// pcap_export: Capture WiFi packets and serve as downloadable .pcap file
// Global PCAP header + per-packet records, served via HTTP endpoint
// Prefix: "pe_"

#define PE_MAX_PACKETS 512
#define PE_MAX_PKT_LEN 256
#define PE_PCAP_MAGIC 0xa1b2c3d4
#define PE_PCAP_VERSION_MAJOR 2
#define PE_PCAP_VERSION_MINOR 4
#define PE_LINKTYPE_IEEE802_11 105

struct __attribute__((packed)) PePcapHeader {
  uint32_t magic;
  uint16_t ver_major;
  uint16_t ver_minor;
  int32_t thiszone;
  uint32_t sigfigs;
  uint32_t snaplen;
  uint32_t network;
};

struct __attribute__((packed)) PePktHeader {
  uint32_t ts_sec;
  uint32_t ts_usec;
  uint32_t incl_len;
  uint32_t orig_len;
};

struct PePacket {
  uint32_t ts_ms;
  uint16_t len;
  uint8_t data[PE_MAX_PKT_LEN];
};

static bool pe_running = false;
static TaskHandle_t pe_task = nullptr;
static PePacket *pe_packets = nullptr;
static uint16_t pe_pkt_count = 0;
static uint32_t pe_total_captured = 0;
static uint32_t pe_errors = 0;
static uint32_t pe_start_time = 0;
static SemaphoreHandle_t pe_mutex = nullptr;

static void pe_prom_cb(void *buf, wifi_promiscuous_pkt_type_t type) {
  if (!pe_running || !pe_packets)
    return;
  wifi_promiscuous_pkt_t *pkt = (wifi_promiscuous_pkt_t *)buf;
  uint16_t len = pkt->rx_ctrl.sig_len;
  if (len > PE_MAX_PKT_LEN)
    len = PE_MAX_PKT_LEN;

  if (xSemaphoreTake(pe_mutex, pdMS_TO_TICKS(5)) != pdTRUE)
    return;
  if (pe_pkt_count < PE_MAX_PACKETS) {
    PePacket &p = pe_packets[pe_pkt_count];
    p.ts_ms = millis() - pe_start_time;
    p.len = len;
    memcpy(p.data, pkt->payload, len);
    pe_pkt_count++;
  }
  pe_total_captured++;
  xSemaphoreGive(pe_mutex);
}

static void pe_run(void *) {
  esp_wifi_set_promiscuous(true);
  wifi_promiscuous_filter_t filt = {.filter_mask = WIFI_PROMIS_FILTER_MASK_ALL};
  esp_wifi_set_promiscuous_filter(&filt);
  esp_wifi_set_promiscuous_rx_cb(pe_prom_cb);

  while (pe_running) {
    vTaskDelay(pdMS_TO_TICKS(500));
  }

  esp_wifi_set_promiscuous(false);
  pe_task = nullptr;
  vTaskDelete(nullptr);
}

static bool pe_start(const String &q) {
  if (pe_running)
    return false;
  if (!pe_mutex)
    pe_mutex = xSemaphoreCreateMutex();
  if (!pe_packets)
    pe_packets = (PePacket *)malloc(sizeof(PePacket) * PE_MAX_PACKETS);
  if (!pe_packets)
    return false;
  pe_pkt_count = 0;
  pe_total_captured = 0;
  pe_errors = 0;
  pe_start_time = millis();
  pe_running = true;
  xTaskCreate(pe_run, "pcap_export", 4096, nullptr, 5, &pe_task);
  return true;
}

static void pe_stop() {
  pe_running = false;
}

static void pe_serve_pcap() {
  extern WebServer server;
  if (!pe_packets || pe_pkt_count == 0) {
    server.send(204, "text/plain", "No packets captured");
    return;
  }

  size_t total = sizeof(PePcapHeader);
  if (xSemaphoreTake(pe_mutex, pdMS_TO_TICKS(200)) != pdTRUE) {
    server.send(503, "text/plain", "Busy");
    return;
  }
  uint16_t count = pe_pkt_count;
  for (uint16_t i = 0; i < count; i++)
    total += sizeof(PePktHeader) + pe_packets[i].len;

  server.setContentLength(total);
  server.send(200, "application/vnd.tcpdump.pcap", "");

  PePcapHeader gh = {PE_PCAP_MAGIC,  PE_PCAP_VERSION_MAJOR, PE_PCAP_VERSION_MINOR, 0, 0,
                     PE_MAX_PKT_LEN, PE_LINKTYPE_IEEE802_11};
  server.sendContent(String((const char *)&gh, sizeof(gh)));

  for (uint16_t i = 0; i < count; i++) {
    PePktHeader ph;
    ph.ts_sec = pe_packets[i].ts_ms / 1000;
    ph.ts_usec = (pe_packets[i].ts_ms % 1000) * 1000;
    ph.incl_len = pe_packets[i].len;
    ph.orig_len = pe_packets[i].len;
    server.sendContent(String((const char *)&ph, sizeof(ph)));
    server.sendContent(String((const char *)pe_packets[i].data, pe_packets[i].len));
  }
  xSemaphoreGive(pe_mutex);
}

static void pe_routes() {
  extern WebServer server;
  server.on("/api/pcap/start", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    bool ok = pe_start("");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/pcap/stop", HTTP_POST, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    pe_stop();
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/pcap/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(
        200, "application/json",
        "{\"running\":" + String(pe_running ? 1 : 0) + ",\"packets\":" + String(pe_pkt_count) +
            ",\"total\":" + String(pe_total_captured) + ",\"errors\":" + String(pe_errors) + "}");
  });
  server.on("/api/pcap/download", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    pe_serve_pcap();
  });
}
