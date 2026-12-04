// test_hardware_abstraction.cpp — Tests for HardwareAbstraction HAL stubs.

#include <string.h>

#include "unity.h"
#include "core/HardwareAbstraction.h"

void setUp() {}
void tearDown() {}

// ── StubTimerHal ──────────────────────────────────────────────────────────────

static void test_timer_initial_zero() {
  StubTimerHal timer;
  TEST_ASSERT_EQUAL(0, (int)timer.milliseconds());
  TEST_ASSERT_EQUAL(0, (int)timer.microseconds());
}

static void test_timer_set_ms() {
  StubTimerHal timer;
  timer.setMs(5000);
  TEST_ASSERT_EQUAL(5000, (int)timer.milliseconds());
  TEST_ASSERT_EQUAL(5000000, (int)timer.microseconds());
}

static void test_timer_advance() {
  StubTimerHal timer;
  timer.setMs(1000);
  timer.advance(500);
  TEST_ASSERT_EQUAL(1500, (int)timer.milliseconds());
}

static void test_timer_delay_advances() {
  StubTimerHal timer;
  timer.delayMs(100);
  TEST_ASSERT_EQUAL(100, (int)timer.milliseconds());
}

// ── StubNvsHal ────────────────────────────────────────────────────────────────

static void test_nvs_open_close() {
  StubNvsHal nvs;
  TEST_ASSERT_TRUE(nvs.open("ns", false));
  nvs.close();
}

static void test_nvs_fail_open() {
  StubNvsHal nvs;
  nvs.setFailOpen(true);
  TEST_ASSERT_FALSE(nvs.open("ns", false));
}

static void test_nvs_put_string() {
  StubNvsHal nvs;
  nvs.open("ns", false);
  TEST_ASSERT_TRUE(nvs.putString("key", "val"));
}

static void test_nvs_fail_write() {
  StubNvsHal nvs;
  nvs.setFailWrite(true);
  nvs.open("ns", false);
  TEST_ASSERT_FALSE(nvs.putString("key", "val"));
}

static void test_nvs_get_string_returns_false() {
  StubNvsHal nvs;
  nvs.open("ns", false);
  char buf[32];
  TEST_ASSERT_FALSE(nvs.getString("key", buf, sizeof(buf)));
}

static void test_nvs_remove() {
  StubNvsHal nvs;
  nvs.open("ns", false);
  TEST_ASSERT_TRUE(nvs.remove("key"));
}

static void test_nvs_clear() {
  StubNvsHal nvs;
  nvs.open("ns", false);
  TEST_ASSERT_TRUE(nvs.clear());
}

// ── StubMemoryHal ─────────────────────────────────────────────────────────────

static void test_memory_defaults() {
  StubMemoryHal mem;
  TEST_ASSERT_EQUAL(200000, (int)mem.freeHeap());
  TEST_ASSERT_EQUAL(320000, (int)mem.totalHeap());
  TEST_ASSERT_EQUAL(180000, (int)mem.largestFreeBlock());
  TEST_ASSERT_EQUAL(150000, (int)mem.minFreeHeapEver());
}

static void test_memory_set_values() {
  StubMemoryHal mem;
  mem.set(50000, 100000, 40000, 30000);
  TEST_ASSERT_EQUAL(50000, (int)mem.freeHeap());
  TEST_ASSERT_EQUAL(100000, (int)mem.totalHeap());
  TEST_ASSERT_EQUAL(40000, (int)mem.largestFreeBlock());
  TEST_ASSERT_EQUAL(30000, (int)mem.minFreeHeapEver());
}

static void test_memory_allocate_returns_null() {
  StubMemoryHal mem;
  TEST_ASSERT_NULL(mem.allocate(1024));
}

// ── BoardInfo ─────────────────────────────────────────────────────────────────

static void test_board_info_struct() {
  BoardInfo info = {};
  strncpy(info.model, "ESP32-S3", sizeof(info.model) - 1);
  info.flashSizeKb = 4096;
  info.cpuFreqMhz = 240;
  info.cpuCores = 2;
  info.tier = HardwareTier::TIER_1;
  info.hasBle = true;
  info.hasPsram = true;
  TEST_ASSERT_EQUAL_STRING("ESP32-S3", info.model);
  TEST_ASSERT_EQUAL(HardwareTier::TIER_1, info.tier);
  TEST_ASSERT_TRUE(info.hasBle);
}

// ── HardwareTier enum ─────────────────────────────────────────────────────────

static void test_hardware_tier_values() {
  TEST_ASSERT_EQUAL(0, (int)HardwareTier::TIER_1);
  TEST_ASSERT_EQUAL(1, (int)HardwareTier::TIER_2);
  TEST_ASSERT_EQUAL(2, (int)HardwareTier::TIER_3);
  TEST_ASSERT_EQUAL(3, (int)HardwareTier::UNSUPPORTED);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_timer_initial_zero);
  RUN_TEST(test_timer_set_ms);
  RUN_TEST(test_timer_advance);
  RUN_TEST(test_timer_delay_advances);
  RUN_TEST(test_nvs_open_close);
  RUN_TEST(test_nvs_fail_open);
  RUN_TEST(test_nvs_put_string);
  RUN_TEST(test_nvs_fail_write);
  RUN_TEST(test_nvs_get_string_returns_false);
  RUN_TEST(test_nvs_remove);
  RUN_TEST(test_nvs_clear);
  RUN_TEST(test_memory_defaults);
  RUN_TEST(test_memory_set_values);
  RUN_TEST(test_memory_allocate_returns_null);
  RUN_TEST(test_board_info_struct);
  RUN_TEST(test_hardware_tier_values);
  return UNITY_END();
}
