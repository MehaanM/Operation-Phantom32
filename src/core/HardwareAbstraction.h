#pragma once
#include <stddef.h>
#include <stdint.h>

// HardwareAbstraction — interfaces for portable hardware access.
//
// Each hardware capability is an abstract interface.  Firmware provides
// real implementations; tests and the simulator provide stubs.  Modules
// program against the interface, never against ESP32 SDK calls directly.
//
// Support tiers:
//   Tier 1 — Physically validated (real hardware tests passed)
//   Tier 2 — Build validated (compiles for target, no hardware test)
//   Tier 3 — Experimental (partial support, known limitations)
//   Unsupported — no compatibility guarantee

enum class HardwareTier : uint8_t { TIER_1, TIER_2, TIER_3, UNSUPPORTED };

struct BoardInfo {
  char model[32];
  char chipId[24];
  uint32_t flashSizeKb;
  uint32_t psramSizeKb;
  uint32_t cpuFreqMhz;
  uint8_t cpuCores;
  HardwareTier tier;
  bool hasBle;
  bool hasPsram;
  bool hasDisplay;
};

// --- WiFi HAL ---
class IWifiHal {
 public:
  virtual ~IWifiHal() = default;
  virtual bool startAp(const char *ssid, const char *password, uint8_t channel) = 0;
  virtual bool stopAp() = 0;
  virtual bool setChannel(uint8_t channel) = 0;
  virtual uint8_t currentChannel() const = 0;
  virtual bool enablePromiscuous(bool enable) = 0;
  virtual bool isPromiscuousEnabled() const = 0;
  virtual int8_t rssi() const = 0;
  virtual bool isConnected() const = 0;
};

// --- BLE HAL ---
class IBleHal {
 public:
  virtual ~IBleHal() = default;
  virtual bool init(const char *deviceName) = 0;
  virtual bool startScan(uint32_t durationMs) = 0;
  virtual bool stopScan() = 0;
  virtual bool isScanning() const = 0;
  virtual size_t deviceCount() const = 0;
  virtual void deinit() = 0;
};

// --- NVS HAL ---
class INvsHal {
 public:
  virtual ~INvsHal() = default;
  virtual bool open(const char *ns, bool readOnly) = 0;
  virtual void close() = 0;
  virtual bool getString(const char *key, char *out, size_t outLen) = 0;
  virtual bool putString(const char *key, const char *value) = 0;
  virtual bool remove(const char *key) = 0;
  virtual bool clear() = 0;
};

// --- GPIO HAL ---
class IGpioHal {
 public:
  virtual ~IGpioHal() = default;
  virtual bool pinMode(uint8_t pin, uint8_t mode) = 0;
  virtual bool digitalWrite(uint8_t pin, uint8_t value) = 0;
  virtual int digitalRead(uint8_t pin) = 0;
  virtual int analogRead(uint8_t pin) = 0;
};

// --- Timer HAL ---
class ITimerHal {
 public:
  virtual ~ITimerHal() = default;
  virtual uint64_t milliseconds() const = 0;
  virtual uint64_t microseconds() const = 0;
  virtual void delayMs(uint32_t ms) = 0;
};

// --- Display HAL ---
class IDisplayHal {
 public:
  virtual ~IDisplayHal() = default;
  virtual bool init(uint16_t width, uint16_t height) = 0;
  virtual void clear() = 0;
  virtual void drawText(uint16_t x, uint16_t y, const char *text) = 0;
  virtual void drawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h) = 0;
  virtual void flush() = 0;
  virtual uint16_t width() const = 0;
  virtual uint16_t height() const = 0;
  virtual bool isAvailable() const = 0;
};

// --- Memory HAL ---
class IMemoryHal {
 public:
  virtual ~IMemoryHal() = default;
  virtual uint32_t freeHeap() const = 0;
  virtual uint32_t totalHeap() const = 0;
  virtual uint32_t largestFreeBlock() const = 0;
  virtual uint32_t minFreeHeapEver() const = 0;
  virtual void *allocate(size_t bytes) = 0;
  virtual void free(void *ptr) = 0;
};

// --- Stub implementations for native testing ---

#ifdef PHANTOM32_NATIVE_TEST

class StubTimerHal : public ITimerHal {
 public:
  uint64_t milliseconds() const override { return ms_; }
  uint64_t microseconds() const override { return ms_ * 1000; }
  void delayMs(uint32_t ms) override { ms_ += ms; }
  void setMs(uint64_t ms) { ms_ = ms; }
  void advance(uint64_t delta) { ms_ += delta; }

 private:
  uint64_t ms_ = 0;
};

class StubNvsHal : public INvsHal {
 public:
  bool open(const char *, bool) override {
    open_ = true;
    return !failOpen_;
  }
  void close() override { open_ = false; }
  bool getString(const char *key, char *out, size_t outLen) override {
    (void)key;
    (void)out;
    (void)outLen;
    return false;
  }
  bool putString(const char *key, const char *value) override {
    (void)key;
    (void)value;
    return !failWrite_;
  }
  bool remove(const char *) override { return true; }
  bool clear() override { return true; }
  void setFailOpen(bool f) { failOpen_ = f; }
  void setFailWrite(bool f) { failWrite_ = f; }

 private:
  bool open_ = false;
  bool failOpen_ = false;
  bool failWrite_ = false;
};

class StubMemoryHal : public IMemoryHal {
 public:
  uint32_t freeHeap() const override { return free_; }
  uint32_t totalHeap() const override { return total_; }
  uint32_t largestFreeBlock() const override { return largest_; }
  uint32_t minFreeHeapEver() const override { return minEver_; }
  void *allocate(size_t bytes) override {
    (void)bytes;
    return nullptr;
  }
  void free(void *) override {}
  void set(uint32_t free, uint32_t total, uint32_t largest, uint32_t minEver) {
    free_ = free;
    total_ = total;
    largest_ = largest;
    minEver_ = minEver;
  }

 private:
  uint32_t free_ = 200000;
  uint32_t total_ = 320000;
  uint32_t largest_ = 180000;
  uint32_t minEver_ = 150000;
};

#endif  // PHANTOM32_NATIVE_TEST
