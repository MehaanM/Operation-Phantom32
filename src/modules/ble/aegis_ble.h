#pragma once
#include <NimBLEDevice.h>
#include "ble_compat.h"         // NimBLE 1.x/2.x shim (C6 builds NimBLE 2.x)
#include "ble_guard.h"          // bleInitSafe — skip BLE when internal RAM is too low
#include "../recon/drone_id.h"  // di_ble_ingest — Open Drone ID over BLE

/*
 * Aegis BLE module (passive): inventories nearby Bluetooth-LE devices, detects
 * BLE advertising floods (pairing-popup spam), and flags Find My / AirTag-style
 * unwanted trackers. Listen-only. Uses NimBLE for light WiFi/BLE coexistence.
 */

struct BleDev {
  char addr[18];
  char name[24];
  int rssi;
  bool tracker;
  unsigned long last;
  bool used;
};
const int MAXBLE = 32;
BleDev bdev[MAXBLE];
volatile uint32_t bleAdvCount = 0;
uint32_t bleRate = 0, lastBleAdv = 0;
bool bleSpam = false;
int bleTrackerCount = 0, bleCount = 0;
bool bleAvailable = false;  // false when BLE was skipped for lack of internal RAM

BleDev *bleFind(const char *a) {
  int fi = -1;
  for (int i = 0; i < MAXBLE; i++) {
    if (bdev[i].used && strcmp(bdev[i].addr, a) == 0)
      return &bdev[i];
    if (!bdev[i].used && fi < 0)
      fi = i;
  }
  if (fi < 0) {
    unsigned long o = ~0UL;
    for (int i = 0; i < MAXBLE; i++)
      if (bdev[i].last < o) {
        o = bdev[i].last;
        fi = i;
      }
  }
  BleDev *d = &bdev[fi];
  memset(d, 0, sizeof(BleDev));
  strncpy(d->addr, a, 17);
  d->used = true;
  return d;
}

class AegisBleCB : public PH_SCAN_CB_BASE {
  void onResult(PH_ADV_CONST NimBLEAdvertisedDevice *ad) override {
    bleAdvCount++;
    std::string as = ad->getAddress().toString();
    BleDev *d = bleFind(as.c_str());
    d->rssi = ad->getRSSI();
    d->last = millis();
    std::string nm = ad->getName();
    if (!nm.empty())
      strncpy(d->name, nm.c_str(), 23);
    // Find My / AirTag unwanted-tracker detection (Apple company 0x004C, offline-finding
    // type 0x12). Only a tracker SEPARATED from its owner is a stalking risk, and those
    // advertise the full 25-byte offline-finding payload (length byte 0x19). An owner-present
    // device, including your own phone, sends the short "nearby" form (length 0x02), so it is
    // ignored here and no longer inflates the tracker count.
    std::string md = ad->getManufacturerData();
    if (md.size() >= 29 && (uint8_t)md[0] == 0x4C && (uint8_t)md[1] == 0x00 &&
        (uint8_t)md[2] == 0x12 && (uint8_t)md[3] == 0x19)
      d->tracker = true;
    // Open Drone ID (ASTM F3411) over BLE: service data under UUID 0xFFFA.
    std::string dsd = ad->getServiceData(NimBLEUUID((uint16_t)0xFFFA));
    if (!dsd.empty())
      di_ble_ingest((const uint8_t *)dsd.data(), (uint16_t)dsd.size(), ad->getRSSI(), as.c_str());
  }
};
AegisBleCB bleCB;

void bleSetup() {
  for (int i = 0; i < MAXBLE; i++)
    bdev[i].used = false;
  if (!bleInitSafe("")) {
    bleAvailable = false;  // not enough internal DRAM — skip BLE, keep WiFi/device up
    return;
  }
  bleAvailable = true;
  NimBLEScan *s = NimBLEDevice::getScan();
  phBleSetScanCallbacks(s, &bleCB);
  s->setActiveScan(false);  // passive scan — lighter, better WiFi coexistence
  s->setInterval(1000);
  s->setWindow(50);     // low duty cycle — keep the radio free for WiFi/AP
  phBleScanForever(s);  // continuous
}

void bleTick() {  // call ~once a second
  if (!bleAvailable)
    return;
  bleRate = bleAdvCount - lastBleAdv;
  lastBleAdv = bleAdvCount;
  bleSpam = (bleRate > 400);  // very high advertising rate = BLE/pairing spam
  int tc = 0, c = 0;
  unsigned long now = millis();
  for (int i = 0; i < MAXBLE; i++)
    if (bdev[i].used && (now - bdev[i].last) / 1000 <= 60) {
      c++;
      if (bdev[i].tracker)
        tc++;
    }
  bleTrackerCount = tc;
  bleCount = c;
}

void handleBle() {
  String j = "[";
  bool f = true;
  unsigned long now = millis();
  for (int i = 0; i < MAXBLE; i++) {
    if (!bdev[i].used)
      continue;
    unsigned long ago = (now - bdev[i].last) / 1000;
    if (ago > 60)
      continue;
    if (!f)
      j += ",";
    f = false;
    j += "{\"addr\":\"" + String(bdev[i].addr) + "\",\"name\":\"" + String(bdev[i].name) +
         "\",\"rssi\":" + String(bdev[i].rssi) + ",\"tracker\":" + String(bdev[i].tracker ? 1 : 0) +
         ",\"ago\":" + String(ago) + "}";
  }
  j += "]";
  server.send(200, "application/json", j);
}

String bleStats() {
  return "\"ble\":" + String(bleCount) + ",\"bleRate\":" + String(bleRate) +
         ",\"bleSpam\":" + String(bleSpam ? 1 : 0) + ",\"bleTrackers\":" + String(bleTrackerCount);
}
