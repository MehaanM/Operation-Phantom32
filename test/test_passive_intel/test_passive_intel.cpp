// test_passive_intel.cpp — Tests for PassiveIntel.

#include <string.h>

#include "unity.h"
#include "core/PassiveIntel.h"

void setUp() {}
void tearDown() {}

static const uint8_t bssid1[] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x01};
static const uint8_t bssid2[] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x02};
static const uint8_t bssid3[] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x03};
static const uint8_t bleAddr1[] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x01};
static const uint8_t bleAddr2[] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x02};

// ── AP recording ──────────────────────────────────────────────────────────────

static void test_record_ap() {
  PassiveIntel pi;
  TEST_ASSERT_TRUE(pi.recordAp("TestNet", bssid1, -50, 6, ApSecurity::WPA2, 1000));
  TEST_ASSERT_EQUAL(1, (int)pi.apCount());
}

static void test_record_ap_null_bssid_rejected() {
  PassiveIntel pi;
  TEST_ASSERT_FALSE(pi.recordAp("Test", nullptr, -50, 6, ApSecurity::WPA2, 1000));
}

static void test_record_ap_updates_existing() {
  PassiveIntel pi;
  pi.recordAp("TestNet", bssid1, -50, 6, ApSecurity::WPA2, 1000);
  pi.recordAp("TestNet", bssid1, -40, 6, ApSecurity::WPA2, 2000);
  TEST_ASSERT_EQUAL(1, (int)pi.apCount());
  const ApRecord *ap = pi.apAt(0);
  TEST_ASSERT_EQUAL(-40, ap->rssi);
  TEST_ASSERT_EQUAL(2000, (int)ap->lastSeenMs);
  TEST_ASSERT_EQUAL(2, (int)ap->beaconCount);
}

static void test_record_hidden_ap() {
  PassiveIntel pi;
  pi.recordAp(nullptr, bssid1, -60, 1, ApSecurity::WPA2, 1000, true);
  const ApRecord *ap = pi.apAt(0);
  TEST_ASSERT_TRUE(ap->hidden);
}

static void test_record_ap_max_capacity() {
  PassiveIntel pi;
  uint8_t bssid[6] = {0};
  for (size_t i = 0; i < PI_MAX_APS; ++i) {
    bssid[5] = (uint8_t)i;
    TEST_ASSERT_TRUE(pi.recordAp("net", bssid, -50, 1, ApSecurity::OPEN, 1000));
  }
  uint8_t overflow[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  TEST_ASSERT_FALSE(pi.recordAp("over", overflow, -50, 1, ApSecurity::OPEN, 1000));
}

// ── signal history ────────────────────────────────────────────────────────────

static void test_signal_history_recorded() {
  PassiveIntel pi;
  pi.recordAp("Test", bssid1, -50, 6, ApSecurity::WPA2, 1000);
  pi.recordAp("Test", bssid1, -45, 6, ApSecurity::WPA2, 2000);
  pi.recordAp("Test", bssid1, -55, 6, ApSecurity::WPA2, 3000);
  const ApRecord *ap = pi.apAt(0);
  TEST_ASSERT_EQUAL(3, (int)ap->signalHistoryCount);
  TEST_ASSERT_EQUAL(-50, ap->signalHistory[0]);
  TEST_ASSERT_EQUAL(-45, ap->signalHistory[1]);
  TEST_ASSERT_EQUAL(-55, ap->signalHistory[2]);
}

// ── BLE recording ─────────────────────────────────────────────────────────────

static void test_record_ble_device() {
  PassiveIntel pi;
  TEST_ASSERT_TRUE(pi.recordBleDevice("Speaker", bleAddr1, -60, 1000));
  TEST_ASSERT_EQUAL(1, (int)pi.bleDeviceCount());
}

static void test_record_ble_null_addr_rejected() {
  PassiveIntel pi;
  TEST_ASSERT_FALSE(pi.recordBleDevice("Test", nullptr, -60, 1000));
}

static void test_record_ble_updates_existing() {
  PassiveIntel pi;
  pi.recordBleDevice("Speaker", bleAddr1, -60, 1000);
  pi.recordBleDevice("Speaker", bleAddr1, -55, 2000);
  TEST_ASSERT_EQUAL(1, (int)pi.bleDeviceCount());
  const BleDeviceRecord *d = pi.bleDeviceAt(0);
  TEST_ASSERT_EQUAL(-55, d->rssi);
  TEST_ASSERT_EQUAL(2, (int)d->advCount);
}

static void test_record_ble_name_backfill() {
  PassiveIntel pi;
  pi.recordBleDevice(nullptr, bleAddr1, -60, 1000);
  pi.recordBleDevice("Speaker", bleAddr1, -55, 2000);
  const BleDeviceRecord *d = pi.bleDeviceAt(0);
  TEST_ASSERT_EQUAL_STRING("Speaker", d->name);
}

// ── anomalies ─────────────────────────────────────────────────────────────────

static void test_record_anomaly() {
  PassiveIntel pi;
  TEST_ASSERT_TRUE(
      pi.recordAnomaly(AnomalyType::DEAUTH_FLOOD, "deauth burst on ch6", 5000, 6, -30));
  TEST_ASSERT_EQUAL(1, (int)pi.anomalyCount());
  const Anomaly *a = pi.anomalyAt(0);
  TEST_ASSERT_EQUAL(AnomalyType::DEAUTH_FLOOD, a->type);
  TEST_ASSERT_EQUAL(6, a->channel);
}

// ── channel analysis ──────────────────────────────────────────────────────────

static void test_channel_stats() {
  PassiveIntel pi;
  pi.recordAp("Net1", bssid1, -50, 6, ApSecurity::WPA2, 1000);
  pi.recordAp("Net2", bssid2, -60, 6, ApSecurity::WPA2, 1000);
  pi.recordAp("Net3", bssid3, -40, 1, ApSecurity::WPA2, 1000);
  ChannelStats cs = pi.channelStats(6);
  TEST_ASSERT_EQUAL(2, cs.apCount);
  TEST_ASSERT_EQUAL(-50, cs.maxRssi);
}

static void test_best_channel() {
  PassiveIntel pi;
  pi.recordAp("Net1", bssid1, -50, 6, ApSecurity::WPA2, 1000);
  pi.recordAp("Net2", bssid2, -60, 6, ApSecurity::WPA2, 1000);
  pi.recordAp("Net3", bssid3, -40, 1, ApSecurity::WPA2, 1000);
  uint8_t best = pi.bestChannel();
  TEST_ASSERT_NOT_EQUAL(6, best);
}

// ── evil twin detection ───────────────────────────────────────────────────────

static void test_detect_evil_twin() {
  PassiveIntel pi;
  pi.recordAp("CorpNet", bssid1, -50, 6, ApSecurity::WPA2, 1000);
  pi.recordAp("CorpNet", bssid2, -45, 6, ApSecurity::WPA2, 2000);
  const ApRecord *twins[8];
  size_t n = pi.detectEvilTwins(twins, 8);
  TEST_ASSERT_EQUAL(1, (int)n);
}

static void test_no_evil_twin() {
  PassiveIntel pi;
  pi.recordAp("Net1", bssid1, -50, 6, ApSecurity::WPA2, 1000);
  pi.recordAp("Net2", bssid2, -45, 6, ApSecurity::WPA2, 2000);
  const ApRecord *twins[8];
  TEST_ASSERT_EQUAL(0, (int)pi.detectEvilTwins(twins, 8));
}

// ── open AP detection ─────────────────────────────────────────────────────────

static void test_find_open_aps() {
  PassiveIntel pi;
  pi.recordAp("OpenNet", bssid1, -50, 6, ApSecurity::OPEN, 1000);
  pi.recordAp("SecNet", bssid2, -45, 6, ApSecurity::WPA2, 1000);
  const ApRecord *open[8];
  TEST_ASSERT_EQUAL(1, (int)pi.findOpenAps(open, 8));
  TEST_ASSERT_EQUAL_STRING("OpenNet", open[0]->ssid);
}

// ── stale AP detection ────────────────────────────────────────────────────────

static void test_stale_aps() {
  PassiveIntel pi;
  pi.recordAp("Old", bssid1, -50, 6, ApSecurity::WPA2, 1000);
  pi.recordAp("Recent", bssid2, -45, 6, ApSecurity::WPA2, 50000);
  const ApRecord *stale[8];
  TEST_ASSERT_EQUAL(1, (int)pi.staleAps(60000, 30000, stale, 8));
  TEST_ASSERT_EQUAL_STRING("Old", stale[0]->ssid);
}

// ── clear ─────────────────────────────────────────────────────────────────────

static void test_clear_aps() {
  PassiveIntel pi;
  pi.recordAp("Test", bssid1, -50, 6, ApSecurity::WPA2, 1000);
  pi.clearAps();
  TEST_ASSERT_EQUAL(0, (int)pi.apCount());
}

static void test_clear_ble_devices() {
  PassiveIntel pi;
  pi.recordBleDevice("Dev", bleAddr1, -60, 1000);
  pi.clearBleDevices();
  TEST_ASSERT_EQUAL(0, (int)pi.bleDeviceCount());
}

static void test_clear_anomalies() {
  PassiveIntel pi;
  pi.recordAnomaly(AnomalyType::ROGUE_AP, "rogue", 1000);
  pi.clearAnomalies();
  TEST_ASSERT_EQUAL(0, (int)pi.anomalyCount());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_record_ap);
  RUN_TEST(test_record_ap_null_bssid_rejected);
  RUN_TEST(test_record_ap_updates_existing);
  RUN_TEST(test_record_hidden_ap);
  RUN_TEST(test_record_ap_max_capacity);
  RUN_TEST(test_signal_history_recorded);
  RUN_TEST(test_record_ble_device);
  RUN_TEST(test_record_ble_null_addr_rejected);
  RUN_TEST(test_record_ble_updates_existing);
  RUN_TEST(test_record_ble_name_backfill);
  RUN_TEST(test_record_anomaly);
  RUN_TEST(test_channel_stats);
  RUN_TEST(test_best_channel);
  RUN_TEST(test_detect_evil_twin);
  RUN_TEST(test_no_evil_twin);
  RUN_TEST(test_find_open_aps);
  RUN_TEST(test_stale_aps);
  RUN_TEST(test_clear_aps);
  RUN_TEST(test_clear_ble_devices);
  RUN_TEST(test_clear_anomalies);
  return UNITY_END();
}
