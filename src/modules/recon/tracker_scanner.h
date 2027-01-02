#pragma once
#include <Arduino.h>
#include <NimBLEDevice.h>
#include "../ble/ble_compat.h"  // NimBLE 1.x/2.x shim (C6 builds NimBLE 2.x)
#include "../ble/ble_guard.h"   // bleInitSafe — skip BLE when internal RAM is too low
#include "module.h"
#include "safety.h"

// tracker_scanner: Detect nearby AirTags, SmartTags, Tiles and other BLE trackers
// Passive BLE scan, matches manufacturer-specific advertisement patterns
// Prefix: "ts_"

#define TS_MAX_TRACKERS 64
#define TS_APPLE_COMPANY 0x004C
#define TS_SAMSUNG_COMPANY 0x0075
#define TS_TILE_COMPANY 0x01E0

enum TsTrackerType : uint8_t {
  TS_AIRTAG = 0,
  TS_FINDMY = 1,
  TS_SMARTTAG = 2,
  TS_SMARTTAG2 = 3,
  TS_TILE_MATE = 4,
  TS_TILE_PRO = 5,
  TS_TILE_SLIM = 6,
  TS_CHIPOLO = 7,
  TS_UNKNOWN = 255,
};

struct TsTracker {
  uint8_t addr[6];
  TsTrackerType type;
  int8_t rssi;
  uint32_t first_seen_ms;
  uint32_t last_seen_ms;
  uint16_t seen_count;
  bool following;
};

static bool ts_running = false;
static TaskHandle_t ts_task = nullptr;
static TsTracker ts_trackers[TS_MAX_TRACKERS];
static uint8_t ts_count = 0;
static uint32_t ts_total_scans = 0;
static uint32_t ts_errors = 0;
static SemaphoreHandle_t ts_mutex = nullptr;

static const char *ts_type_name(TsTrackerType t) {
  switch (t) {
    case TS_AIRTAG:
      return "AirTag";
    case TS_FINDMY:
      return "FindMy Device";
    case TS_SMARTTAG:
      return "Samsung SmartTag";
    case TS_SMARTTAG2:
      return "Samsung SmartTag2";
    case TS_TILE_MATE:
      return "Tile Mate";
    case TS_TILE_PRO:
      return "Tile Pro";
    case TS_TILE_SLIM:
      return "Tile Slim";
    case TS_CHIPOLO:
      return "Chipolo";
    default:
      return "Unknown Tracker";
  }
}

static TsTrackerType ts_classify(uint16_t company, const uint8_t *data, uint8_t len) {
  if (company == TS_APPLE_COMPANY && len >= 3) {
    if (data[0] == 0x12 && data[1] == 0x19)
      return TS_AIRTAG;
    if (data[0] == 0x07)
      return TS_FINDMY;
  }
  if (company == TS_SAMSUNG_COMPANY && len >= 2) {
    if (data[0] == 0x01)
      return TS_SMARTTAG;
    if (data[0] == 0x02)
      return TS_SMARTTAG2;
  }
  if (company == TS_TILE_COMPANY) {
    if (len >= 2 && data[0] == 0x01)
      return TS_TILE_MATE;
    if (len >= 2 && data[0] == 0x02)
      return TS_TILE_PRO;
    if (len >= 2 && data[0] == 0x03)
      return TS_TILE_SLIM;
  }
  return TS_UNKNOWN;
}

static void ts_add_or_update(const uint8_t *addr, TsTrackerType type, int8_t rssi) {
  if (xSemaphoreTake(ts_mutex, pdMS_TO_TICKS(50)) != pdTRUE)
    return;
  uint32_t now = millis();
  for (uint8_t i = 0; i < ts_count; i++) {
    if (memcmp(ts_trackers[i].addr, addr, 6) == 0) {
      ts_trackers[i].rssi = rssi;
      ts_trackers[i].last_seen_ms = now;
      ts_trackers[i].seen_count++;
      if (ts_trackers[i].seen_count > 10 && (now - ts_trackers[i].first_seen_ms) > 300000)
        ts_trackers[i].following = true;
      xSemaphoreGive(ts_mutex);
      return;
    }
  }
  if (ts_count < TS_MAX_TRACKERS) {
    TsTracker &t = ts_trackers[ts_count++];
    memcpy(t.addr, addr, 6);
    t.type = type;
    t.rssi = rssi;
    t.first_seen_ms = now;
    t.last_seen_ms = now;
    t.seen_count = 1;
    t.following = false;
  }
  xSemaphoreGive(ts_mutex);
}

class TsScanCallbacks : public PH_SCAN_CB_BASE {
  void onResult(PH_ADV_CONST NimBLEAdvertisedDevice *dev) override {
    if (!dev->haveManufacturerData())
      return;
    std::string mfr = dev->getManufacturerData();
    if (mfr.size() < 4)
      return;
    uint16_t company = (uint8_t)mfr[0] | ((uint8_t)mfr[1] << 8);
    TsTrackerType type = ts_classify(company, (const uint8_t *)mfr.data() + 2, mfr.size() - 2);
    if (type == TS_UNKNOWN)
      return;
    const uint8_t *addr = phBleAddrBytes(dev->getAddress());
    ts_add_or_update(addr, type, dev->getRSSI());
  }
};

static TsScanCallbacks ts_scan_cb;

static void ts_run(void *) {
  if (!bleInitSafe("phantom32")) {  // low internal RAM: end the task instead of aborting
    ts_running = false;
    ts_task = nullptr;
    vTaskDelete(nullptr);
    return;
  }
  NimBLEScan *scan = NimBLEDevice::getScan();
  phBleSetScanCallbacks(scan, &ts_scan_cb);
  scan->setActiveScan(false);
  scan->setInterval(100);
  scan->setWindow(99);

  while (ts_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    phBleScanFor(scan, 5);
    ts_total_scans++;
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
  scan->stop();
  ts_task = nullptr;
  vTaskDelete(nullptr);
}

static bool ts_start(const String &q) {
  if (ts_running)
    return false;
  if (!ts_mutex)
    ts_mutex = xSemaphoreCreateMutex();
  ts_count = 0;
  ts_total_scans = 0;
  ts_errors = 0;
  ts_running = true;
  xTaskCreate(ts_run, "tracker_scanner", 8192, nullptr, 5, &ts_task);
  return true;
}

static void ts_stop() {
  ts_running = false;
}

static String ts_json_list() {
  String j = "[";
  if (ts_mutex && xSemaphoreTake(ts_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    for (uint8_t i = 0; i < ts_count; i++) {
      if (i)
        j += ",";
      char mac[18];
      snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X", ts_trackers[i].addr[0],
               ts_trackers[i].addr[1], ts_trackers[i].addr[2], ts_trackers[i].addr[3],
               ts_trackers[i].addr[4], ts_trackers[i].addr[5]);
      j += "{\"mac\":\"" + String(mac) +
           "\","
           "\"type\":\"" +
           String(ts_type_name(ts_trackers[i].type)) +
           "\","
           "\"rssi\":" +
           String(ts_trackers[i].rssi) +
           ","
           "\"seen\":" +
           String(ts_trackers[i].seen_count) +
           ","
           "\"following\":" +
           String(ts_trackers[i].following ? "true" : "false") +
           ","
           "\"age_s\":" +
           String((millis() - ts_trackers[i].first_seen_ms) / 1000) + "}";
    }
    xSemaphoreGive(ts_mutex);
  }
  j += "]";
  return j;
}

static void ts_routes() {
  extern WebServer server;
  server.on("/api/tracker_scanner/start", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    bool ok = ts_start("");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/tracker_scanner/stop", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    ts_stop();
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/tracker_scanner/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(ts_running ? 1 : 0) + ",\"trackers\":" + String(ts_count) +
                    ",\"scans\":" + String(ts_total_scans) + ",\"errors\":" + String(ts_errors) +
                    "}");
  });
  server.on("/api/tracker_scanner/list", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json", ts_json_list());
  });
}
