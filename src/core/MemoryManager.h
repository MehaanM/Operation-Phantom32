#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// MemoryManager — heap tracking, fragmentation detection, and memory-pressure
// alerts for ESP32 firmware.
//
// Tracks allocation statistics, detects fragmentation by comparing free heap
// to largest free block, and fires pressure callbacks when thresholds are crossed.
// On native test builds, values are set manually for deterministic testing.

#ifndef PHANTOM32_NATIVE_TEST
#include <esp_heap_caps.h>
#include <esp_system.h>
#endif

static constexpr size_t MM_MAX_CALLBACKS = 4;
static constexpr size_t MM_HISTORY_SIZE = 16;

enum class MemoryPressure : uint8_t { NORMAL, LOW, CRITICAL };

struct MemorySnapshot {
  uint32_t freeHeap;
  uint32_t totalHeap;
  uint32_t largestBlock;
  uint32_t minFreeEver;
  float fragmentationPct;
  MemoryPressure pressure;
  uint64_t timestampMs;
  bool valid;
};

using MemoryPressureCb = void (*)(MemoryPressure level, uint32_t freeBytes, void *ctx);

class MemoryManager {
 public:
  void setThresholds(uint32_t lowBytes, uint32_t criticalBytes) {
    lowThreshold_ = lowBytes;
    criticalThreshold_ = criticalBytes;
  }

  bool addCallback(MemoryPressureCb cb, void *ctx = nullptr) {
    if (!cb || cbCount_ >= MM_MAX_CALLBACKS)
      return false;
    cbs_[cbCount_] = cb;
    cbCtx_[cbCount_] = ctx;
    ++cbCount_;
    return true;
  }

  // Sample heap state.  On native builds, call setManual() first.
  void sample(uint64_t nowMs) {
#ifndef PHANTOM32_NATIVE_TEST
    current_.freeHeap = esp_get_free_heap_size();
    current_.totalHeap = (uint32_t)heap_caps_get_total_size(MALLOC_CAP_DEFAULT);
    current_.largestBlock = (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT);
    current_.minFreeEver = esp_get_minimum_free_heap_size();
#endif
    current_.timestampMs = nowMs;
    current_.valid = true;

    if (current_.freeHeap > 0 && current_.totalHeap > 0) {
      float used = (float)(current_.totalHeap - current_.freeHeap);
      float fragFree = current_.largestBlock > 0 ? (float)current_.largestBlock : 1.0f;
      current_.fragmentationPct = 100.0f * (1.0f - fragFree / (float)current_.freeHeap);
      if (current_.fragmentationPct < 0.0f)
        current_.fragmentationPct = 0.0f;
      (void)used;
    }

    MemoryPressure prev = current_.pressure;
    if (current_.freeHeap <= criticalThreshold_)
      current_.pressure = MemoryPressure::CRITICAL;
    else if (current_.freeHeap <= lowThreshold_)
      current_.pressure = MemoryPressure::LOW;
    else
      current_.pressure = MemoryPressure::NORMAL;

    // Record history
    history_[histHead_] = current_;
    histHead_ = (histHead_ + 1) % MM_HISTORY_SIZE;
    if (histCount_ < MM_HISTORY_SIZE)
      ++histCount_;
    ++sampleCount_;

    if (current_.pressure != prev) {
      for (size_t i = 0; i < cbCount_; ++i)
        cbs_[i](current_.pressure, current_.freeHeap, cbCtx_[i]);
    }
  }

  // Manual values for native testing.
  void setManual(uint32_t free, uint32_t total, uint32_t largest, uint32_t minEver) {
    current_.freeHeap = free;
    current_.totalHeap = total;
    current_.largestBlock = largest;
    current_.minFreeEver = minEver;
  }

  const MemorySnapshot &current() const { return current_; }
  MemoryPressure pressure() const { return current_.pressure; }
  uint32_t freeHeap() const { return current_.freeHeap; }
  uint32_t totalHeap() const { return current_.totalHeap; }
  float fragmentationPct() const { return current_.fragmentationPct; }

  // Leak detection: returns true if free heap decreased by more than
  // `thresholdBytes` over the last `windowSamples` samples.
  bool detectLeak(uint32_t thresholdBytes, size_t windowSamples) const {
    if (histCount_ < 2 || windowSamples < 2)
      return false;
    size_t w = windowSamples < histCount_ ? windowSamples : histCount_;
    size_t oldest = (histHead_ + MM_HISTORY_SIZE - w) % MM_HISTORY_SIZE;
    if (!history_[oldest].valid)
      return false;
    int32_t delta = (int32_t)history_[oldest].freeHeap - (int32_t)current_.freeHeap;
    return delta > (int32_t)thresholdBytes;
  }

  size_t sampleCount() const { return sampleCount_; }
  size_t historyCount() const { return histCount_; }

  const MemorySnapshot *historyAt(size_t i) const {
    if (i >= histCount_)
      return nullptr;
    size_t idx = (histHead_ + MM_HISTORY_SIZE - histCount_ + i) % MM_HISTORY_SIZE;
    return &history_[idx];
  }

 private:
  MemorySnapshot current_ = {};
  MemorySnapshot history_[MM_HISTORY_SIZE] = {};
  size_t histHead_ = 0;
  size_t histCount_ = 0;
  size_t sampleCount_ = 0;
  uint32_t lowThreshold_ = 32768;
  uint32_t criticalThreshold_ = 8192;
  MemoryPressureCb cbs_[MM_MAX_CALLBACKS] = {};
  void *cbCtx_[MM_MAX_CALLBACKS] = {};
  size_t cbCount_ = 0;
};
