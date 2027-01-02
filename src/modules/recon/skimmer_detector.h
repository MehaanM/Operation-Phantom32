#pragma once
#include <Arduino.h>
#include <NimBLEDevice.h>
#include "../ble/ble_compat.h"  // NimBLE 1.x/2.x shim (C6 builds NimBLE 2.x)
#include "../ble/ble_guard.h"   // bleInitSafe — skip BLE when internal RAM is too low
#include "module.h"
#include "safety.h"

// skimmer_detector: Detect Bluetooth card skimmers at ATMs and gas pumps
// Flags suspicious BLE devices by name pattern, signal strength, and service UUIDs
// Known skimmer modules: HC-05, HC-06, CC2541, nRF51822 knock-offs
// Prefix: "sd_"

#define SD_MAX_SUSPECTS 32
#define SD_SKIMMER_RSSI_MIN -55

enum SdThreatLevel : uint8_t {
  SD_SAFE = 0,
  SD_LOW = 1,
  SD_MEDIUM = 2,
  SD_HIGH = 3,
  SD_CRITICAL = 4,
};

struct SdSuspect {
  uint8_t addr[6];
  char name[32];
  int8_t rssi;
  SdThreatLevel threat;
  uint8_t indicators;
  uint32_t first_seen_ms;
  uint32_t last_seen_ms;
  char reason[64];
};

static bool sd_running = false;
static TaskHandle_t sd_task = nullptr;
static SdSuspect sd_suspects[SD_MAX_SUSPECTS];
static uint8_t sd_count = 0;
static uint32_t sd_scans = 0;
static uint32_t sd_errors = 0;
static SemaphoreHandle_t sd_mutex = nullptr;

static const char *SD_SKIMMER_NAMES[] = {"HC-05",  "HC-06", "HC-08", "BT-HC05", "RNBT",
                                         "linvor", "JDY-",  "SPP",   "MLT-BT",  "DSD TECH",
                                         "CC254",  "BLE-",  "HM-10", "HM-11",   "AT-09"};
#define SD_NAME_COUNT (sizeof(SD_SKIMMER_NAMES) / sizeof(SD_SKIMMER_NAMES[0]))

static const char *SD_SPP_UUID = "00001101-0000-1000-8000-00805f9b34fb";

static SdThreatLevel sd_analyze(PH_ADV_CONST NimBLEAdvertisedDevice *dev, char *reason,
                                size_t rlen) {
  uint8_t score = 0;
  reason[0] = '\0';

  std::string devName = dev->getName();
  for (size_t i = 0; i < SD_NAME_COUNT; i++) {
    if (devName.find(SD_SKIMMER_NAMES[i]) != std::string::npos) {
      score += 3;
      snprintf(reason, rlen, "Known skimmer module name: %s", SD_SKIMMER_NAMES[i]);
      break;
    }
  }

  if (dev->getRSSI() > SD_SKIMMER_RSSI_MIN) {
    score += 2;
    if (reason[0] == '\0')
      snprintf(reason, rlen, "Very close proximity (RSSI %d)", dev->getRSSI());
  }

  if (dev->haveServiceUUID() && dev->isAdvertisingService(NimBLEUUID(SD_SPP_UUID))) {
    score += 3;
    if (reason[0] == '\0')
      snprintf(reason, rlen, "SPP serial profile (data exfiltration)");
  }

  if (devName.empty() && dev->getRSSI() > -60) {
    score += 1;
    if (reason[0] == '\0')
      snprintf(reason, rlen, "Unnamed device in close proximity");
  }

  if (dev->haveManufacturerData()) {
    const std::string &mfr = dev->getManufacturerData();
    if (mfr.size() >= 2) {
      uint16_t company = (uint8_t)mfr[0] | ((uint8_t)mfr[1] << 8);
      if (company == 0x000D || company == 0x0059) {
        score += 2;
        if (reason[0] == '\0')
          snprintf(reason, rlen, "Texas Instruments chipset (common in skimmers)");
      }
    }
  }

  if (score >= 5)
    return SD_CRITICAL;
  if (score >= 4)
    return SD_HIGH;
  if (score >= 3)
    return SD_MEDIUM;
  if (score >= 1)
    return SD_LOW;
  return SD_SAFE;
}

class SdScanCallbacks : public PH_SCAN_CB_BASE {
  void onResult(PH_ADV_CONST NimBLEAdvertisedDevice *dev) override {
    char reason[64];
    SdThreatLevel threat = sd_analyze(dev, reason, sizeof(reason));
    if (threat == SD_SAFE)
      return;

    const uint8_t *addr = phBleAddrBytes(dev->getAddress());
    if (xSemaphoreTake(sd_mutex, pdMS_TO_TICKS(50)) != pdTRUE)
      return;

    for (uint8_t i = 0; i < sd_count; i++) {
      if (memcmp(sd_suspects[i].addr, addr, 6) == 0) {
        sd_suspects[i].rssi = dev->getRSSI();
        sd_suspects[i].last_seen_ms = millis();
        if (threat > sd_suspects[i].threat) {
          sd_suspects[i].threat = threat;
          strncpy(sd_suspects[i].reason, reason, 63);
        }
        xSemaphoreGive(sd_mutex);
        return;
      }
    }

    if (sd_count < SD_MAX_SUSPECTS) {
      SdSuspect &s = sd_suspects[sd_count++];
      memcpy(s.addr, addr, 6);
      std::string n = dev->getName();
      strncpy(s.name, n.c_str(), 31);
      s.name[31] = '\0';
      s.rssi = dev->getRSSI();
      s.threat = threat;
      s.first_seen_ms = millis();
      s.last_seen_ms = millis();
      strncpy(s.reason, reason, 63);
      s.reason[63] = '\0';
    }
    xSemaphoreGive(sd_mutex);
  }
};

static SdScanCallbacks sd_scan_cb;

static void sd_run(void *) {
  if (!bleInitSafe("phantom32")) {  // low internal RAM: end the task instead of aborting
    sd_running = false;
    sd_task = nullptr;
    vTaskDelete(nullptr);
    return;
  }
  NimBLEScan *scan = NimBLEDevice::getScan();
  phBleSetScanCallbacks(scan, &sd_scan_cb);
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);

  while (sd_running) {
    if (!safety_rate_ok(1)) {
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    phBleScanFor(scan, 8);
    sd_scans++;
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
  scan->stop();
  sd_task = nullptr;
  vTaskDelete(nullptr);
}

static bool sd_start(const String &q) {
  if (sd_running)
    return false;
  if (!sd_mutex)
    sd_mutex = xSemaphoreCreateMutex();
  sd_count = 0;
  sd_scans = 0;
  sd_errors = 0;
  sd_running = true;
  xTaskCreate(sd_run, "skimmer_det", 8192, nullptr, 5, &sd_task);
  return true;
}

static void sd_stop() {
  sd_running = false;
}

static const char *sd_threat_str(SdThreatLevel t) {
  switch (t) {
    case SD_LOW:
      return "LOW";
    case SD_MEDIUM:
      return "MEDIUM";
    case SD_HIGH:
      return "HIGH";
    case SD_CRITICAL:
      return "CRITICAL";
    default:
      return "SAFE";
  }
}

static void sd_routes() {
  extern WebServer server;
  server.on("/api/skimmer_detector/start", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    bool ok = sd_start("");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
  });
  server.on("/api/skimmer_detector/stop", HTTP_POST, []() {
    if (!auth_check_post())
      return;
    sd_stop();
    server.send(200, "application/json", "{\"ok\":1}");
  });
  server.on("/api/skimmer_detector/status", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    server.send(200, "application/json",
                "{\"running\":" + String(sd_running ? 1 : 0) + ",\"suspects\":" + String(sd_count) +
                    ",\"scans\":" + String(sd_scans) + "}");
  });
  server.on("/api/skimmer_detector/list", HTTP_GET, []() {
    if (!auth_check()) {
      auth_reject();
      return;
    }
    String j = "[";
    if (sd_mutex && xSemaphoreTake(sd_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      for (uint8_t i = 0; i < sd_count; i++) {
        if (i)
          j += ",";
        char mac[18];
        snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X", sd_suspects[i].addr[0],
                 sd_suspects[i].addr[1], sd_suspects[i].addr[2], sd_suspects[i].addr[3],
                 sd_suspects[i].addr[4], sd_suspects[i].addr[5]);
        j += "{\"mac\":\"" + String(mac) +
             "\","
             "\"name\":\"" +
             String(sd_suspects[i].name) +
             "\","
             "\"rssi\":" +
             String(sd_suspects[i].rssi) +
             ","
             "\"threat\":\"" +
             String(sd_threat_str(sd_suspects[i].threat)) +
             "\","
             "\"reason\":\"" +
             String(sd_suspects[i].reason) + "\"}";
      }
      xSemaphoreGive(sd_mutex);
    }
    j += "]";
    server.send(200, "application/json", j);
  });
}
