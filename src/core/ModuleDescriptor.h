#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// ModuleDescriptor — rich metadata for the Module SDK.
//
// Every module can optionally provide a descriptor declaring:
//   - Hardware requirements (WiFi, BLE, GPIO, flash, RAM)
//   - Memory budget (stack, heap)
//   - Permissions (network, storage, GPIO, BLE, display)
//   - Config schema (typed fields with defaults and ranges)
//   - Error codes (module-specific error domain)
//
// Descriptors are declarative and introspectable: the framework reads them
// at registration time for validation, the dashboard exposes them, and the
// simulator uses them to fake hardware capabilities.

static constexpr size_t MD_MAX_GPIO_PINS = 8;
static constexpr size_t MD_MAX_CONFIG_FIELDS = 12;
static constexpr size_t MD_MAX_ERROR_CODES = 16;
static constexpr size_t MD_NAME_LEN = 32;
static constexpr size_t MD_DESC_LEN = 64;

// --- Permissions ---

enum class ModulePermission : uint8_t {
  NETWORK = 0,
  STORAGE = 1,
  GPIO = 2,
  BLE = 3,
  DISPLAY = 4,
  I2C = 5,
  SPI = 6,
  UART = 7,
};

static constexpr size_t MD_MAX_PERMISSIONS = 8;

struct PermissionSet {
  uint8_t bits = 0;

  void grant(ModulePermission p) { bits |= (1u << static_cast<uint8_t>(p)); }
  void revoke(ModulePermission p) { bits &= ~(1u << static_cast<uint8_t>(p)); }
  bool has(ModulePermission p) const { return (bits >> static_cast<uint8_t>(p)) & 1u; }
  size_t count() const {
    size_t n = 0;
    uint8_t b = bits;
    while (b) {
      n += b & 1u;
      b >>= 1;
    }
    return n;
  }
  bool empty() const { return bits == 0; }
};

// --- Hardware requirements ---

struct HardwareRequirements {
  bool requiresWifi = false;
  bool requiresBle = false;
  bool requiresDisplay = false;
  bool requiresPsram = false;
  uint32_t minFlashKb = 0;
  uint32_t minRamKb = 0;
  uint32_t minCpuMhz = 0;
  uint8_t gpioPins[MD_MAX_GPIO_PINS] = {};
  size_t gpioPinCount = 0;

  bool addGpioPin(uint8_t pin) {
    if (gpioPinCount >= MD_MAX_GPIO_PINS)
      return false;
    gpioPins[gpioPinCount++] = pin;
    return true;
  }
};

// --- Memory budget ---

struct MemoryBudget {
  uint32_t stackBytes = 4096;
  uint32_t maxHeapBytes = 0;
  uint32_t maxNvsBytes = 0;

  bool isWithinBudget(uint32_t currentHeap) const {
    return maxHeapBytes == 0 || currentHeap <= maxHeapBytes;
  }
};

// --- Config schema ---

enum class ConfigFieldType : uint8_t { INT, FLOAT, BOOL, STRING };

struct ConfigField {
  char name[MD_NAME_LEN];
  char description[MD_DESC_LEN];
  ConfigFieldType type;
  int32_t intDefault;
  int32_t intMin;
  int32_t intMax;
  bool boolDefault;
  bool valid;
};

struct ConfigSchema {
  ConfigField fields[MD_MAX_CONFIG_FIELDS] = {};
  size_t count = 0;

  bool addInt(const char *name, const char *desc, int32_t def, int32_t min, int32_t max) {
    if (!name || count >= MD_MAX_CONFIG_FIELDS)
      return false;
    ConfigField &f = fields[count++];
    memset(&f, 0, sizeof(f));
    strncpy(f.name, name, MD_NAME_LEN - 1);
    if (desc)
      strncpy(f.description, desc, MD_DESC_LEN - 1);
    f.type = ConfigFieldType::INT;
    f.intDefault = def;
    f.intMin = min;
    f.intMax = max;
    f.valid = true;
    return true;
  }

  bool addBool(const char *name, const char *desc, bool def) {
    if (!name || count >= MD_MAX_CONFIG_FIELDS)
      return false;
    ConfigField &f = fields[count++];
    memset(&f, 0, sizeof(f));
    strncpy(f.name, name, MD_NAME_LEN - 1);
    if (desc)
      strncpy(f.description, desc, MD_DESC_LEN - 1);
    f.type = ConfigFieldType::BOOL;
    f.boolDefault = def;
    f.valid = true;
    return true;
  }

  const ConfigField *find(const char *name) const {
    if (!name)
      return nullptr;
    for (size_t i = 0; i < count; ++i)
      if (strncmp(fields[i].name, name, MD_NAME_LEN - 1) == 0)
        return &fields[i];
    return nullptr;
  }

  bool validateInt(const char *name, int32_t value) const {
    const ConfigField *f = find(name);
    if (!f || f->type != ConfigFieldType::INT)
      return false;
    return value >= f->intMin && value <= f->intMax;
  }
};

// --- Error codes ---

struct ErrorCodeEntry {
  uint16_t code;
  char name[MD_NAME_LEN];
  char message[MD_DESC_LEN];
  bool valid;
};

struct ErrorDomain {
  char domain[MD_NAME_LEN] = {};
  ErrorCodeEntry codes[MD_MAX_ERROR_CODES] = {};
  size_t count = 0;

  bool addCode(uint16_t code, const char *name, const char *message) {
    if (!name || count >= MD_MAX_ERROR_CODES)
      return false;
    for (size_t i = 0; i < count; ++i)
      if (codes[i].code == code)
        return false;
    ErrorCodeEntry &e = codes[count++];
    memset(&e, 0, sizeof(e));
    e.code = code;
    strncpy(e.name, name, MD_NAME_LEN - 1);
    if (message)
      strncpy(e.message, message, MD_DESC_LEN - 1);
    e.valid = true;
    return true;
  }

  const ErrorCodeEntry *lookup(uint16_t code) const {
    for (size_t i = 0; i < count; ++i)
      if (codes[i].code == code && codes[i].valid)
        return &codes[i];
    return nullptr;
  }
};

// --- Module Descriptor ---

struct ModuleDescriptor {
  char name[MD_NAME_LEN] = {};
  char author[MD_NAME_LEN] = {};
  char category[MD_NAME_LEN] = {};
  uint8_t versionMajor = 0;
  uint8_t versionMinor = 0;
  uint8_t versionPatch = 0;
  HardwareRequirements hardware;
  MemoryBudget memory;
  PermissionSet permissions;
  ConfigSchema config;
  ErrorDomain errors;

  size_t exportJson(char *buf, size_t bufLen) const {
    if (!buf || bufLen < 32)
      return 0;
    size_t pos = 0;
    auto append = [&](const char *s) {
      while (*s && pos + 1 < bufLen)
        buf[pos++] = *s++;
    };
    append("{\"name\":\"");
    append(name);
    append("\",\"version\":\"");
    char ver[16];
    snprintf(ver, sizeof(ver), "%u.%u.%u", versionMajor, versionMinor, versionPatch);
    append(ver);
    append("\",\"permissions\":");
    char perm[8];
    snprintf(perm, sizeof(perm), "%u", permissions.bits);
    append(perm);
    append(",\"configFields\":");
    char cf[8];
    snprintf(cf, sizeof(cf), "%zu", config.count);
    append(cf);
    append(",\"errorCodes\":");
    char ec[8];
    snprintf(ec, sizeof(ec), "%zu", errors.count);
    append(ec);
    append(",\"hw\":{\"wifi\":");
    append(hardware.requiresWifi ? "true" : "false");
    append(",\"ble\":");
    append(hardware.requiresBle ? "true" : "false");
    append(",\"display\":");
    append(hardware.requiresDisplay ? "true" : "false");
    append("}}");
    buf[pos] = '\0';
    return pos;
  }
};

// --- Module Template ---
// Pre-configured descriptors for common module categories.

inline ModuleDescriptor makeNetworkModuleTemplate(const char *name) {
  ModuleDescriptor d;
  if (name)
    strncpy(d.name, name, MD_NAME_LEN - 1);
  d.hardware.requiresWifi = true;
  d.permissions.grant(ModulePermission::NETWORK);
  d.memory.stackBytes = 4096;
  d.memory.maxHeapBytes = 8192;
  return d;
}

inline ModuleDescriptor makeBleModuleTemplate(const char *name) {
  ModuleDescriptor d;
  if (name)
    strncpy(d.name, name, MD_NAME_LEN - 1);
  d.hardware.requiresBle = true;
  d.permissions.grant(ModulePermission::BLE);
  d.memory.stackBytes = 4096;
  d.memory.maxHeapBytes = 16384;
  return d;
}

inline ModuleDescriptor makeDisplayModuleTemplate(const char *name) {
  ModuleDescriptor d;
  if (name)
    strncpy(d.name, name, MD_NAME_LEN - 1);
  d.hardware.requiresDisplay = true;
  d.permissions.grant(ModulePermission::DISPLAY);
  d.memory.stackBytes = 8192;
  d.memory.maxHeapBytes = 32768;
  return d;
}
