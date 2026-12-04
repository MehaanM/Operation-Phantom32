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

// --- I2C HAL ---
class II2cHal {
 public:
  virtual ~II2cHal() = default;
  virtual bool init(uint8_t sdaPin, uint8_t sclPin, uint32_t freqHz) = 0;
  virtual void deinit() = 0;
  virtual bool write(uint8_t addr, const uint8_t *data, size_t len) = 0;
  virtual bool read(uint8_t addr, uint8_t *data, size_t len) = 0;
  virtual bool writeRegister(uint8_t addr, uint8_t reg, uint8_t value) = 0;
  virtual bool readRegister(uint8_t addr, uint8_t reg, uint8_t *value) = 0;
  virtual size_t scan(uint8_t *foundAddrs, size_t maxAddrs) = 0;
  virtual bool isInitialized() const = 0;
};

// --- SPI HAL ---
class ISpiHal {
 public:
  virtual ~ISpiHal() = default;
  virtual bool init(uint8_t mosiPin, uint8_t misoPin, uint8_t sckPin, uint32_t freqHz) = 0;
  virtual void deinit() = 0;
  virtual bool transfer(const uint8_t *txData, uint8_t *rxData, size_t len) = 0;
  virtual bool write(const uint8_t *data, size_t len) = 0;
  virtual bool read(uint8_t *data, size_t len) = 0;
  virtual bool selectDevice(uint8_t csPin) = 0;
  virtual void deselectDevice() = 0;
  virtual bool isInitialized() const = 0;
};

// --- UART HAL ---
class IUartHal {
 public:
  virtual ~IUartHal() = default;
  virtual bool init(uint8_t txPin, uint8_t rxPin, uint32_t baudRate) = 0;
  virtual void deinit() = 0;
  virtual size_t write(const uint8_t *data, size_t len) = 0;
  virtual size_t read(uint8_t *data, size_t maxLen) = 0;
  virtual size_t available() const = 0;
  virtual void flush() = 0;
  virtual bool isInitialized() const = 0;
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

class StubI2cHal : public II2cHal {
 public:
  bool init(uint8_t, uint8_t, uint32_t) override {
    initialized_ = !failInit_;
    return initialized_;
  }
  void deinit() override { initialized_ = false; }
  bool write(uint8_t addr, const uint8_t *data, size_t len) override {
    (void)data;
    lastAddr_ = addr;
    lastLen_ = len;
    return !failWrite_;
  }
  bool read(uint8_t addr, uint8_t *data, size_t len) override {
    lastAddr_ = addr;
    if (data && len > 0)
      memset(data, readByte_, len);
    return !failRead_;
  }
  bool writeRegister(uint8_t addr, uint8_t reg, uint8_t value) override {
    lastAddr_ = addr;
    lastReg_ = reg;
    lastRegValue_ = value;
    return !failWrite_;
  }
  bool readRegister(uint8_t addr, uint8_t reg, uint8_t *value) override {
    lastAddr_ = addr;
    lastReg_ = reg;
    if (value)
      *value = readByte_;
    return !failRead_;
  }
  size_t scan(uint8_t *foundAddrs, size_t maxAddrs) override {
    size_t n = 0;
    for (size_t i = 0; i < scanDeviceCount_ && n < maxAddrs; ++i)
      foundAddrs[n++] = scanDevices_[i];
    return n;
  }
  bool isInitialized() const override { return initialized_; }

  void setFailInit(bool f) { failInit_ = f; }
  void setFailWrite(bool f) { failWrite_ = f; }
  void setFailRead(bool f) { failRead_ = f; }
  void setReadByte(uint8_t b) { readByte_ = b; }
  void addScanDevice(uint8_t addr) {
    if (scanDeviceCount_ < 8)
      scanDevices_[scanDeviceCount_++] = addr;
  }
  uint8_t lastAddr() const { return lastAddr_; }
  uint8_t lastReg() const { return lastReg_; }
  uint8_t lastRegValue() const { return lastRegValue_; }
  size_t lastLen() const { return lastLen_; }

 private:
  bool initialized_ = false;
  bool failInit_ = false;
  bool failWrite_ = false;
  bool failRead_ = false;
  uint8_t readByte_ = 0;
  uint8_t lastAddr_ = 0;
  uint8_t lastReg_ = 0;
  uint8_t lastRegValue_ = 0;
  size_t lastLen_ = 0;
  uint8_t scanDevices_[8] = {};
  size_t scanDeviceCount_ = 0;
};

class StubSpiHal : public ISpiHal {
 public:
  bool init(uint8_t, uint8_t, uint8_t, uint32_t) override {
    initialized_ = !failInit_;
    return initialized_;
  }
  void deinit() override { initialized_ = false; }
  bool transfer(const uint8_t *txData, uint8_t *rxData, size_t len) override {
    (void)txData;
    if (rxData)
      memset(rxData, readByte_, len);
    transferCount_++;
    return !failTransfer_;
  }
  bool write(const uint8_t *data, size_t len) override {
    (void)data;
    lastWriteLen_ = len;
    return !failWrite_;
  }
  bool read(uint8_t *data, size_t len) override {
    if (data)
      memset(data, readByte_, len);
    return !failRead_;
  }
  bool selectDevice(uint8_t csPin) override {
    selectedCs_ = csPin;
    selected_ = true;
    return true;
  }
  void deselectDevice() override { selected_ = false; }
  bool isInitialized() const override { return initialized_; }

  void setFailInit(bool f) { failInit_ = f; }
  void setFailTransfer(bool f) { failTransfer_ = f; }
  void setFailWrite(bool f) { failWrite_ = f; }
  void setFailRead(bool f) { failRead_ = f; }
  void setReadByte(uint8_t b) { readByte_ = b; }
  uint32_t transferCount() const { return transferCount_; }
  size_t lastWriteLen() const { return lastWriteLen_; }
  bool isSelected() const { return selected_; }
  uint8_t selectedCs() const { return selectedCs_; }

 private:
  bool initialized_ = false;
  bool failInit_ = false;
  bool failTransfer_ = false;
  bool failWrite_ = false;
  bool failRead_ = false;
  uint8_t readByte_ = 0;
  uint32_t transferCount_ = 0;
  size_t lastWriteLen_ = 0;
  bool selected_ = false;
  uint8_t selectedCs_ = 0;
};

class StubUartHal : public IUartHal {
 public:
  bool init(uint8_t, uint8_t, uint32_t) override {
    initialized_ = !failInit_;
    return initialized_;
  }
  void deinit() override { initialized_ = false; }
  size_t write(const uint8_t *data, size_t len) override {
    size_t written = 0;
    for (size_t i = 0; i < len && txCount_ < sizeof(txBuf_); ++i) {
      txBuf_[txCount_++] = data[i];
      ++written;
    }
    return written;
  }
  size_t read(uint8_t *data, size_t maxLen) override {
    size_t toRead = rxCount_ < maxLen ? rxCount_ : maxLen;
    if (data)
      memcpy(data, rxBuf_, toRead);
    size_t remaining = rxCount_ - toRead;
    if (remaining > 0)
      memmove(rxBuf_, rxBuf_ + toRead, remaining);
    rxCount_ = remaining;
    return toRead;
  }
  size_t available() const override { return rxCount_; }
  void flush() override { txCount_ = 0; }
  bool isInitialized() const override { return initialized_; }

  void setFailInit(bool f) { failInit_ = f; }
  void injectRx(const uint8_t *data, size_t len) {
    for (size_t i = 0; i < len && rxCount_ < sizeof(rxBuf_); ++i)
      rxBuf_[rxCount_++] = data[i];
  }
  size_t txCount() const { return txCount_; }
  const uint8_t *txBuf() const { return txBuf_; }

 private:
  bool initialized_ = false;
  bool failInit_ = false;
  uint8_t txBuf_[256] = {};
  size_t txCount_ = 0;
  uint8_t rxBuf_[256] = {};
  size_t rxCount_ = 0;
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
