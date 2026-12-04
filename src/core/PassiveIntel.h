#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// PassiveIntel — passive wireless environment intelligence.
//
// Collects and analyzes WiFi and BLE environment data without active
// probing.  Builds an inventory of access points, tracks signal history,
// detects channel congestion, and identifies anomalies (rogue APs,
// deauth floods, channel-hop storms).
//
// All data structures are fixed-capacity, no heap allocation.

static constexpr size_t PI_MAX_APS = 32;
static constexpr size_t PI_MAX_BLE_DEVICES = 32;
static constexpr size_t PI_SIGNAL_HISTORY = 16;
static constexpr size_t PI_MAX_ANOMALIES = 16;

enum class ApSecurity : uint8_t { OPEN, WEP, WPA, WPA2, WPA3, UNKNOWN };

struct ApRecord {
  char ssid[33];
  uint8_t bssid[6];
  int8_t rssi;
  uint8_t channel;
  ApSecurity security;
  uint64_t firstSeenMs;
  uint64_t lastSeenMs;
  uint32_t beaconCount;
  int8_t signalHistory[PI_SIGNAL_HISTORY];
  size_t signalHistoryCount;
  bool hidden;
  bool valid;
};

struct BleDeviceRecord {
  char name[32];
  uint8_t addr[6];
  int8_t rssi;
  uint64_t firstSeenMs;
  uint64_t lastSeenMs;
  uint32_t advCount;
  bool valid;
};

enum class AnomalyType : uint8_t {
  ROGUE_AP,
  DEAUTH_FLOOD,
  EVIL_TWIN,
  CHANNEL_HOP,
  SIGNAL_ANOMALY,
  NEW_DEVICE
};

struct Anomaly {
  AnomalyType type;
  char description[64];
  uint64_t detectedMs;
  uint8_t channel;
  int8_t rssi;
  bool valid;
};

struct ChannelStats {
  uint8_t apCount;
  int8_t avgRssi;
  int8_t maxRssi;
  uint32_t totalBeacons;
};

class PassiveIntel {
 public:
  // Record an AP sighting from a beacon/probe response.
  bool recordAp(const char *ssid, const uint8_t *bssid, int8_t rssi, uint8_t channel,
                ApSecurity security, uint64_t nowMs, bool hidden = false) {
    if (!bssid)
      return false;

    // Update existing
    for (size_t i = 0; i < apCount_; ++i) {
      if (memcmp(aps_[i].bssid, bssid, 6) == 0) {
        aps_[i].rssi = rssi;
        aps_[i].lastSeenMs = nowMs;
        aps_[i].channel = channel;
        ++aps_[i].beaconCount;
        addSignalSample(aps_[i], rssi);
        return true;
      }
    }

    if (apCount_ >= PI_MAX_APS)
      return false;

    ApRecord &ap = aps_[apCount_++];
    memset(&ap, 0, sizeof(ap));
    if (ssid)
      strncpy(ap.ssid, ssid, 32);
    memcpy(ap.bssid, bssid, 6);
    ap.rssi = rssi;
    ap.channel = channel;
    ap.security = security;
    ap.firstSeenMs = nowMs;
    ap.lastSeenMs = nowMs;
    ap.beaconCount = 1;
    ap.hidden = hidden;
    ap.valid = true;
    addSignalSample(ap, rssi);
    return true;
  }

  // Record a BLE device advertisement.
  bool recordBleDevice(const char *name, const uint8_t *addr, int8_t rssi, uint64_t nowMs) {
    if (!addr)
      return false;

    for (size_t i = 0; i < bleCount_; ++i) {
      if (memcmp(bleDevices_[i].addr, addr, 6) == 0) {
        bleDevices_[i].rssi = rssi;
        bleDevices_[i].lastSeenMs = nowMs;
        ++bleDevices_[i].advCount;
        if (name && name[0] && !bleDevices_[i].name[0])
          strncpy(bleDevices_[i].name, name, 31);
        return true;
      }
    }

    if (bleCount_ >= PI_MAX_BLE_DEVICES)
      return false;

    BleDeviceRecord &d = bleDevices_[bleCount_++];
    memset(&d, 0, sizeof(d));
    if (name)
      strncpy(d.name, name, 31);
    memcpy(d.addr, addr, 6);
    d.rssi = rssi;
    d.firstSeenMs = nowMs;
    d.lastSeenMs = nowMs;
    d.advCount = 1;
    d.valid = true;
    return true;
  }

  // Record an anomaly.
  bool recordAnomaly(AnomalyType type, const char *desc, uint64_t nowMs, uint8_t channel = 0,
                     int8_t rssi = 0) {
    if (anomalyCount_ >= PI_MAX_ANOMALIES)
      return false;
    Anomaly &a = anomalies_[anomalyCount_++];
    memset(&a, 0, sizeof(a));
    a.type = type;
    if (desc)
      strncpy(a.description, desc, 63);
    a.detectedMs = nowMs;
    a.channel = channel;
    a.rssi = rssi;
    a.valid = true;
    return true;
  }

  // Channel analysis: compute stats for a given channel.
  ChannelStats channelStats(uint8_t channel) const {
    ChannelStats cs = {};
    int32_t rssiSum = 0;
    cs.maxRssi = -128;
    for (size_t i = 0; i < apCount_; ++i) {
      if (!aps_[i].valid || aps_[i].channel != channel)
        continue;
      ++cs.apCount;
      rssiSum += aps_[i].rssi;
      if (aps_[i].rssi > cs.maxRssi)
        cs.maxRssi = aps_[i].rssi;
      cs.totalBeacons += aps_[i].beaconCount;
    }
    if (cs.apCount > 0)
      cs.avgRssi = (int8_t)(rssiSum / cs.apCount);
    else
      cs.maxRssi = 0;
    return cs;
  }

  // Find the least congested channel (1-13).
  uint8_t bestChannel() const {
    uint8_t best = 1;
    uint8_t bestCount = 255;
    for (uint8_t ch = 1; ch <= 13; ++ch) {
      ChannelStats cs = channelStats(ch);
      if (cs.apCount < bestCount) {
        bestCount = cs.apCount;
        best = ch;
      }
    }
    return best;
  }

  // Detect evil twin: same SSID, different BSSID.
  size_t detectEvilTwins(const ApRecord **out, size_t maxOut) const {
    size_t n = 0;
    for (size_t i = 0; i < apCount_ && n < maxOut; ++i) {
      if (!aps_[i].valid || aps_[i].hidden)
        continue;
      for (size_t j = i + 1; j < apCount_ && n < maxOut; ++j) {
        if (!aps_[j].valid || aps_[j].hidden)
          continue;
        if (strncmp(aps_[i].ssid, aps_[j].ssid, 32) == 0 &&
            memcmp(aps_[i].bssid, aps_[j].bssid, 6) != 0) {
          out[n++] = &aps_[j];
        }
      }
    }
    return n;
  }

  // Find open (unencrypted) APs.
  size_t findOpenAps(const ApRecord **out, size_t maxOut) const {
    size_t n = 0;
    for (size_t i = 0; i < apCount_ && n < maxOut; ++i) {
      if (aps_[i].valid && aps_[i].security == ApSecurity::OPEN)
        out[n++] = &aps_[i];
    }
    return n;
  }

  // AP stale check: APs not seen for the given duration.
  size_t staleAps(uint64_t nowMs, uint64_t staleThresholdMs, const ApRecord **out,
                  size_t maxOut) const {
    size_t n = 0;
    for (size_t i = 0; i < apCount_ && n < maxOut; ++i) {
      if (aps_[i].valid && (nowMs - aps_[i].lastSeenMs) > staleThresholdMs)
        out[n++] = &aps_[i];
    }
    return n;
  }

  size_t apCount() const { return apCount_; }
  size_t bleDeviceCount() const { return bleCount_; }
  size_t anomalyCount() const { return anomalyCount_; }

  const ApRecord *apAt(size_t i) const {
    return (i < apCount_ && aps_[i].valid) ? &aps_[i] : nullptr;
  }

  const BleDeviceRecord *bleDeviceAt(size_t i) const {
    return (i < bleCount_ && bleDevices_[i].valid) ? &bleDevices_[i] : nullptr;
  }

  const Anomaly *anomalyAt(size_t i) const {
    return (i < anomalyCount_ && anomalies_[i].valid) ? &anomalies_[i] : nullptr;
  }

  void clearAps() {
    memset(aps_, 0, sizeof(aps_));
    apCount_ = 0;
  }

  void clearBleDevices() {
    memset(bleDevices_, 0, sizeof(bleDevices_));
    bleCount_ = 0;
  }

  void clearAnomalies() {
    memset(anomalies_, 0, sizeof(anomalies_));
    anomalyCount_ = 0;
  }

 private:
  ApRecord aps_[PI_MAX_APS] = {};
  size_t apCount_ = 0;
  BleDeviceRecord bleDevices_[PI_MAX_BLE_DEVICES] = {};
  size_t bleCount_ = 0;
  Anomaly anomalies_[PI_MAX_ANOMALIES] = {};
  size_t anomalyCount_ = 0;

  static void addSignalSample(ApRecord &ap, int8_t rssi) {
    if (ap.signalHistoryCount < PI_SIGNAL_HISTORY) {
      ap.signalHistory[ap.signalHistoryCount++] = rssi;
    } else {
      for (size_t i = 1; i < PI_SIGNAL_HISTORY; ++i)
        ap.signalHistory[i - 1] = ap.signalHistory[i];
      ap.signalHistory[PI_SIGNAL_HISTORY - 1] = rssi;
    }
  }
};
