// test_memory_manager.cpp — Tests for MemoryManager.

#include "unity.h"
#include "core/MemoryManager.h"

void setUp() {}
void tearDown() {}

// ── sample / basics ───────────────────────────────────────────────────────────

static void test_initial_state() {
  MemoryManager mm;
  TEST_ASSERT_EQUAL(0, (int)mm.sampleCount());
  TEST_ASSERT_EQUAL(MemoryPressure::NORMAL, mm.pressure());
}

static void test_sample_records_snapshot() {
  MemoryManager mm;
  mm.setManual(200000, 320000, 180000, 150000);
  mm.sample(1000);
  TEST_ASSERT_EQUAL(1, (int)mm.sampleCount());
  TEST_ASSERT_EQUAL(200000, (int)mm.freeHeap());
  TEST_ASSERT_EQUAL(320000, (int)mm.totalHeap());
  TEST_ASSERT_TRUE(mm.current().valid);
}

static void test_multiple_samples_history() {
  MemoryManager mm;
  for (int i = 0; i < 5; ++i) {
    mm.setManual(200000 - i * 1000, 320000, 180000, 150000);
    mm.sample(i * 1000);
  }
  TEST_ASSERT_EQUAL(5, (int)mm.sampleCount());
  TEST_ASSERT_EQUAL(5, (int)mm.historyCount());
}

// ── pressure levels ───────────────────────────────────────────────────────────

static void test_normal_pressure() {
  MemoryManager mm;
  mm.setThresholds(32768, 8192);
  mm.setManual(100000, 320000, 90000, 80000);
  mm.sample(1000);
  TEST_ASSERT_EQUAL(MemoryPressure::NORMAL, mm.pressure());
}

static void test_low_pressure() {
  MemoryManager mm;
  mm.setThresholds(32768, 8192);
  mm.setManual(20000, 320000, 15000, 10000);
  mm.sample(1000);
  TEST_ASSERT_EQUAL(MemoryPressure::LOW, mm.pressure());
}

static void test_critical_pressure() {
  MemoryManager mm;
  mm.setThresholds(32768, 8192);
  mm.setManual(5000, 320000, 4000, 3000);
  mm.sample(1000);
  TEST_ASSERT_EQUAL(MemoryPressure::CRITICAL, mm.pressure());
}

// ── callbacks ─────────────────────────────────────────────────────────────────

static MemoryPressure g_cb_level;
static uint32_t g_cb_free;
static int g_cb_count;

static void pressureCb(MemoryPressure level, uint32_t freeBytes, void *ctx) {
  g_cb_level = level;
  g_cb_free = freeBytes;
  ++g_cb_count;
  (void)ctx;
}

static void test_callback_on_transition() {
  g_cb_count = 0;
  MemoryManager mm;
  mm.setThresholds(32768, 8192);
  mm.addCallback(pressureCb);

  mm.setManual(100000, 320000, 90000, 80000);
  mm.sample(1000);
  TEST_ASSERT_EQUAL(0, g_cb_count);  // NORMAL → NORMAL, no transition

  mm.setManual(5000, 320000, 4000, 3000);
  mm.sample(2000);
  TEST_ASSERT_EQUAL(1, g_cb_count);
  TEST_ASSERT_EQUAL(MemoryPressure::CRITICAL, g_cb_level);
  TEST_ASSERT_EQUAL(5000, (int)g_cb_free);
}

static void test_no_callback_without_transition() {
  g_cb_count = 0;
  MemoryManager mm;
  mm.setThresholds(32768, 8192);
  mm.addCallback(pressureCb);

  mm.setManual(5000, 320000, 4000, 3000);
  mm.sample(1000);  // NORMAL → CRITICAL = transition
  TEST_ASSERT_EQUAL(1, g_cb_count);

  mm.setManual(4000, 320000, 3000, 2000);
  mm.sample(2000);  // CRITICAL → CRITICAL = no transition
  TEST_ASSERT_EQUAL(1, g_cb_count);
}

static void test_max_callbacks() {
  MemoryManager mm;
  for (size_t i = 0; i < MM_MAX_CALLBACKS; ++i)
    TEST_ASSERT_TRUE(mm.addCallback(pressureCb));
  TEST_ASSERT_FALSE(mm.addCallback(pressureCb));
}

static void test_null_callback_rejected() {
  MemoryManager mm;
  TEST_ASSERT_FALSE(mm.addCallback(nullptr));
}

// ── fragmentation ─────────────────────────────────────────────────────────────

static void test_fragmentation_zero_when_contiguous() {
  MemoryManager mm;
  mm.setManual(100000, 320000, 100000, 80000);
  mm.sample(1000);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, mm.fragmentationPct());
}

static void test_fragmentation_high_when_fragmented() {
  MemoryManager mm;
  mm.setManual(100000, 320000, 10000, 80000);
  mm.sample(1000);
  TEST_ASSERT_TRUE(mm.fragmentationPct() > 50.0f);
}

// ── leak detection ────────────────────────────────────────────────────────────

static void test_detect_leak_true() {
  MemoryManager mm;
  mm.setManual(200000, 320000, 180000, 150000);
  mm.sample(1000);
  mm.setManual(180000, 320000, 160000, 150000);
  mm.sample(2000);
  mm.setManual(160000, 320000, 140000, 150000);
  mm.sample(3000);
  TEST_ASSERT_TRUE(mm.detectLeak(10000, 3));
}

static void test_detect_leak_false_stable() {
  MemoryManager mm;
  for (int i = 0; i < 5; ++i) {
    mm.setManual(200000, 320000, 180000, 150000);
    mm.sample(i * 1000);
  }
  TEST_ASSERT_FALSE(mm.detectLeak(10000, 5));
}

static void test_detect_leak_too_few_samples() {
  MemoryManager mm;
  mm.setManual(200000, 320000, 180000, 150000);
  mm.sample(1000);
  TEST_ASSERT_FALSE(mm.detectLeak(10000, 5));
}

// ── history ring ──────────────────────────────────────────────────────────────

static void test_history_wraps() {
  MemoryManager mm;
  for (size_t i = 0; i < MM_HISTORY_SIZE + 5; ++i) {
    mm.setManual(200000, 320000, 180000, 150000);
    mm.sample(i * 1000);
  }
  TEST_ASSERT_EQUAL(MM_HISTORY_SIZE, mm.historyCount());
  TEST_ASSERT_EQUAL(MM_HISTORY_SIZE + 5, mm.sampleCount());
}

static void test_history_at_valid() {
  MemoryManager mm;
  mm.setManual(123456, 320000, 100000, 80000);
  mm.sample(5000);
  const MemorySnapshot *snap = mm.historyAt(0);
  TEST_ASSERT_NOT_NULL(snap);
  TEST_ASSERT_EQUAL(123456, (int)snap->freeHeap);
}

static void test_history_at_out_of_range() {
  MemoryManager mm;
  TEST_ASSERT_NULL(mm.historyAt(0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_initial_state);
  RUN_TEST(test_sample_records_snapshot);
  RUN_TEST(test_multiple_samples_history);
  RUN_TEST(test_normal_pressure);
  RUN_TEST(test_low_pressure);
  RUN_TEST(test_critical_pressure);
  RUN_TEST(test_callback_on_transition);
  RUN_TEST(test_no_callback_without_transition);
  RUN_TEST(test_max_callbacks);
  RUN_TEST(test_null_callback_rejected);
  RUN_TEST(test_fragmentation_zero_when_contiguous);
  RUN_TEST(test_fragmentation_high_when_fragmented);
  RUN_TEST(test_detect_leak_true);
  RUN_TEST(test_detect_leak_false_stable);
  RUN_TEST(test_detect_leak_too_few_samples);
  RUN_TEST(test_history_wraps);
  RUN_TEST(test_history_at_valid);
  RUN_TEST(test_history_at_out_of_range);
  return UNITY_END();
}
