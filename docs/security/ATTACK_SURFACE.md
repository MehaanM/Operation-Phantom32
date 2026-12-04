# Attack Surface Inventory — Phantom32

**Version:** 2.0.0
**Date:** 2026-12-04

## Network Interfaces

| Interface | Protocol | Port | Encryption | Authentication |
|-----------|----------|------|------------|----------------|
| WiFi AP | WPA2-PSK | - | AES-CCMP | Per-device random password |
| HTTP Dashboard | HTTP/1.1 | 80 | **None (plaintext)** | Session token / API key |
| BLE GATT | BLE 4.2+ | - | None | Read-only status (no control) |

### Transport Encryption Gap

**The HTTP dashboard does NOT use TLS.** All dashboard traffic (including session tokens, passwords during login, and API keys) is transmitted in plaintext over WiFi. This is a known limitation:

- **Mitigated by:** WPA2 encryption on the AP link (attacker must know AP password)
- **Risk:** Any device connected to the same AP can sniff dashboard traffic
- **Recommendation:** Use Phantom32 on its own isolated AP, never on a shared network

## HTTP Endpoints (24 routes)

### Public (no authentication)

| Path | Method | Rate Limited | Notes |
|------|--------|-------------|-------|
| `/` | GET | No | Redirect only |
| `/login` | GET | No | Login page |
| `/login` | POST | Yes (5/IP/5min) | Password auth |
| `/health` | GET | No | Health check |
| Captive portal routes | GET | No | 8 routes for OS detection |

### Authenticated (session or API key required)

| Path | Method | CSRF | Rate Limited | State Changes |
|------|--------|------|-------------|---------------|
| `/dashboard` | GET | No | No | None |
| `/api/sys` | GET | No | No | None |
| `/api/hop` | GET | No | No | None |
| `/api/hop` | POST | Yes | No | Channel change |
| `/api/reset/stats` | POST | Yes | No | Clears counters |
| `/api/reboot` | POST | Yes | No | Device reboot |
| `/api/fs/info` | GET | No | No | None |
| `/api/fs/format` | POST | Yes | No | Erases filesystem |
| `/api/wifi/channel` | GET | No | No | None |
| `/api/wifi/channel` | POST | Yes | No | Channel change |
| `/api/promisc` | POST | Yes | No | Monitor mode toggle |
| `/api/ext/toggle` | POST | Yes | No | Module toggle |
| `/api/modules` | GET | No | No | None |
| `/api/scan` | GET | No | No | None |
| `/api/phantom-doctor` | GET | No | No | Runs diagnostics |
| `/api/resource-profile` | GET | No | No | None |
| `/api/auth/status` | GET | No | No | None |
| `/api/auth/change-password` | POST | Yes | No | Credential change |
| `/api/auth/change-wifi-password` | POST | Yes | No | WiFi password change |
| `/api/auth/reset-creds` | POST | Yes | No | Factory reset creds |

## Credential Lifecycle

### Dashboard Password
1. **Generation:** 12-char alphanumeric, `esp_random()`, on first boot
2. **Storage:** PBKDF2-HMAC-SHA256 (100K iterations, random 128-bit salt) in NVS
3. **Display:** Shown once on serial at boot, never stored in plaintext
4. **Change:** Via `/api/auth/change-password` with CSRF token
5. **Reset:** Via `/api/auth/reset-creds` (generates new random password)

### WiFi AP Password
1. **Generation:** 12-char alphanumeric, `esp_random()`, on first boot
2. **Storage:** Plaintext in NVS (required by ESP-IDF for AP config)
3. **Change:** Via `/api/auth/change-wifi-password` with CSRF token
4. **Reset:** Via `/api/auth/reset-creds`

### Session Token
1. **Generation:** 32 random bytes from `esp_random()`, hex-encoded (64 chars)
2. **Storage:** RAM only (cleared on reboot)
3. **Delivery:** `Set-Cookie: phantom32_token=<token>; HttpOnly; SameSite=Strict`
4. **Validation:** Constant-time comparison, 30-minute sliding expiry
5. **Revocation:** Explicit logout, credential change invalidates all sessions

### API Key
1. **Generation:** 32 random bytes, hex-encoded
2. **Storage:** NVS
3. **Delivery:** `X-Phantom32-Key` header only (never query param)
4. **Revocation:** Credential reset regenerates

## BLE Interface

- **Protocol:** NimBLE GATT server
- **Capabilities:** Read-only device status (name, version, uptime)
- **No control:** Cannot trigger attacks, change settings, or authenticate
- **Device name:** Configurable (default: `Phantom32`)

## Physical Attack Surface

| Vector | Risk | Mitigation |
|--------|------|------------|
| Serial/UART | Full access | Physical access required |
| JTAG | Debug access | Disabled in production builds |
| Flash dump | NVS extraction | NVS encryption available (see sdkconfig) |
| Power analysis | Side-channel | Out of scope for firmware |

## Reliability Infrastructure

| Component | Failure Mode | Recovery |
|-----------|-------------|----------|
| NVS writes | Partial write on power loss | TransactionalNvs with rollback |
| Brownout | Config corruption | BrownoutGuard backup/restore |
| Module crash | Subsystem hang | WatchdogManager with callbacks |
| Boot failure | Missing subsystem | SafeStartup phase gating |
| Memory leak | Heap exhaustion | MemoryManager pressure alerts |
| Session flood | Table exhaustion | Per-IP limits (3 max) |
