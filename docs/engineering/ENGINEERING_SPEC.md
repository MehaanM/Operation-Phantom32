# Engineering Specification — Phantom32

**Version:** 3.2.0
**Last updated:** 2026-12-04

---

## 1. System Requirements

### 1.1 Hardware

| Parameter | Minimum | Recommended |
|-----------|---------|-------------|
| MCU | ESP32 (Xtensa LX6, dual-core) | ESP32-S3 (Xtensa LX7) |
| Flash | 4 MB | 8 MB |
| PSRAM | None (LITE mode) | 2-8 MB (full analytics) |
| WiFi | 802.11 b/g/n (2.4 GHz) | Same |
| BLE | BLE 4.2 (NimBLE stack) | BLE 5.0 (ESP32-S3) |

### 1.2 Software

| Component | Version | Purpose |
|-----------|---------|---------|
| Arduino-ESP32 | 2.x | HAL and WiFi drivers |
| NimBLE-Arduino | 1.4.1 | BLE stack |
| PlatformIO | 6.2.0 | Build system |
| Unity | latest | Native test framework |

---

## 2. Resource Budgets

### 2.1 Memory

| Resource | Budget | Enforcement |
|----------|--------|-------------|
| Static RAM (DRAM) | ≤ 85% | CI gate on every build |
| Flash | ≤ 90% (LITE) / ≤ 96% (PSRAM) | CI gate on every build |
| Free heap at runtime | ≥ 16 KB | Safety watchdog auto-stops tools |
| FreeRTOS task stack | 4-8 KB per module | Per-module xTaskCreate |

### 2.2 Performance

| Metric | Target |
|--------|--------|
| Boot to AP ready | < 3 seconds |
| Login PBKDF2 latency | ~1 second (100K iterations @ 240 MHz) |
| HTTP response (authenticated) | < 50 ms |
| Module start/stop | < 100 ms |

---

## 3. Security Requirements

### 3.1 Authentication

- PBKDF2-HMAC-SHA256, 100,000 iterations, 128-bit random salt
- 32-byte session tokens from hardware RNG
- 30-minute idle TTL, max 8 concurrent sessions
- IP lockout after 5 failures (5-minute ban, 16 IPs tracked)
- CSRF tokens on credential-change endpoints
- API key authentication for scripted access

### 3.2 Credential Management

- Random 12-character credentials generated at first boot
- Dashboard password stored as PBKDF2 hash only (no plaintext in NVS)
- WiFi password stored cleartext in NVS (WiFi stack requirement)
- Credential version migration forces regeneration on firmware update
- All sessions invalidated on password change

### 3.3 Transport

- HTTP only (no TLS) — WPA2-PSK provides transport encryption
- SameSite=Strict, HttpOnly cookies
- No query-parameter token acceptance (prevents log leakage)
- Constant-time comparison for all credential checks

---

## 4. Build Matrix

16 board environments across 4 chip families:

| Chip | Boards | Mode |
|------|--------|------|
| ESP32 (Xtensa LX6) | WROOM-32D, NodeMCU-32S, M5Stack Basic/Core2, TTGO T-Display/T-Call, Heltec WiFi Kit 32, ESP-WROVER-KIT | LITE (7) + PSRAM (1) |
| ESP32-S3 (Xtensa LX7) | XIAO ESP32-S3, T-Display S3, M5Stack CoreS3, S3 DevKitC-1 | PSRAM (3) + LITE (1) |
| ESP32-C3 (RISC-V) | C3 DevKit | LITE (1) |
| ESP32-S2 (Xtensa LX7, WiFi-only) | S2 Saola-1, Wemos S2 Mini, Feather S2 | LITE (3) |

---

## 5. Quality Gates (CI)

All gates must pass before merge:

1. **Unit tests** — 55+ test suites on native platform
2. **Sanitizers** — AddressSanitizer + UndefinedBehaviorSanitizer
3. **Coverage** — ≥ 85% line, ≥ 80% branch (src/ files only)
4. **Static analysis** — cppcheck (warning, style, performance, portability)
5. **Format** — clang-format compliance on all src/ files
6. **Secret scan** — gitleaks on full history
7. **Dependency audit** — pip-audit on CI tooling (gating), full tree (informational)
8. **Auth audit** — verify auth_check() on all 16 sensitive routes
9. **Route inventory** — cross-check docs/route-inventory.json against source
10. **Markdown lint** — markdownlint-cli2 on all .md files
11. **Doc links** — markdown-link-check on relative links
12. **Build matrix** — all 16 board environments compile
13. **Memory budget** — RAM ≤ 85%, Flash within per-tier limits
14. **SBOM** — CycloneDX generation for supply chain tracking

---

## 6. Module Contract

Every module header file follows this pattern:

```cpp
#pragma once
#include <Arduino.h>
#include "module.h"
#include "safety.h"

static bool xx_running = false;
static TaskHandle_t xx_task = nullptr;

static void xx_run(void *) {
  while (xx_running) {
    if (!safety_rate_ok(1)) { vTaskDelay(pdMS_TO_TICKS(50)); continue; }
    // ... module work ...
  }
  xx_task = nullptr;
  vTaskDelete(nullptr);
}

static bool xx_start(const String &q) { /* ... */ }
static void xx_stop() { xx_running = false; }

static void xx_routes() {
  extern WebServer server;
  server.on("/api/<name>/start", HTTP_POST, []() {
    if (!auth_check()) { auth_reject(); return; }
    // ...
  });
  server.on("/api/<name>/stop", HTTP_POST, []() {
    if (!auth_check()) { auth_reject(); return; }
    // ...
  });
  server.on("/api/<name>/status", HTTP_GET, []() {
    if (!auth_check()) { auth_reject(); return; }
    // ...
  });
}
```

**Invariants:**

- Every route handler calls `auth_check()` before processing
- Every task loop checks `safety_rate_ok()` before transmitting
- Stack size: 4096-8192 bytes per task
- Prefix all static symbols with a unique 2-3 letter module prefix

---

## 7. Directory Layout

```
src/
├── main.cpp                  Entry point
├── core/                     Shared infrastructure
├── security/                 Auth, rate limiting, input validation
├── web/                      Web UI assets and CLI
├── modules/
│   ├── wifi/                 WiFi modules
│   ├── ble/                  BLE modules
│   ├── recon/                Reconnaissance modules
│   ├── hardware/             Bus sniffers
│   └── system/               System services
test/                         55+ native test suites
docs/                         Architecture, security, API docs
docs/decisions/               Architecture Decision Records
.github/workflows/            CI/CD pipelines
scripts/                      Build and audit scripts
website/                      GitHub Pages web flasher
```
