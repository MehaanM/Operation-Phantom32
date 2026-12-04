# Backward Compatibility — Phantom32

**Last updated:** 2026-12-04

---

## Include Path Changes (v3.2.0)

The v3.2.0 architecture reorganization moved headers from a flat `src/` directory into categorized subdirectories. To maintain backward compatibility:

### PlatformIO Build Flags

The following `-I` flags are added to `build_flags` in `platformio.ini` so that existing `#include "module.h"` directives in unmoved files still resolve:

```ini
-Isrc/core
-Isrc/security
-Isrc/web
-Isrc/modules/wifi
-Isrc/modules/ble
-Isrc/modules/recon
-Isrc/modules/hardware
-Isrc/modules/system
```

### Migration Guide

If you have custom modules that include Phantom32 headers:

| Old include | New include |
|------------|-------------|
| `#include "module.h"` | `#include "core/module.h"` (or unchanged with `-I` flags) |
| `#include "safety.h"` | `#include "core/safety.h"` |
| `#include "auth_manager.h"` | `#include "security/auth_manager.h"` |
| `#include "input_validator.h"` | `#include "security/input_validator.h"` |
| `#include "rate_limiter_adv.h"` | `#include "security/rate_limiter_adv.h"` |

The `-I` flags ensure both old and new include paths work during the transition period.

---

## Credential Version Migration (v3.2.0)

`AM_CRED_VER` was bumped from "2" to "3". On first boot after updating from v3.1.x:

1. The firmware detects the version mismatch in NVS
2. All credentials are regenerated (new random password, WiFi password, API key)
3. New credentials are printed to serial once
4. Old sessions are invalidated

**Users must have serial access on first boot after upgrade to retrieve new credentials.**

---

## API Compatibility

All API endpoints remain at the same paths. No breaking changes to the HTTP API:

- `/api/<module>/start` (POST) — unchanged
- `/api/<module>/stop` (POST) — unchanged
- `/api/<module>/status` (GET) — unchanged
- `/api/auth/*` — unchanged, CSRF token now required for credential changes

### New Requirement: CSRF Token

Credential-change endpoints now require a CSRF token:

```bash
# 1. Get CSRF token
TOKEN=$(curl -s -b cookies.txt http://192.168.4.1/api/auth/status | jq -r .csrf_token)

# 2. Use it in credential change
curl -X POST -b cookies.txt \
  -H "X-CSRF-Token: $TOKEN" \
  -H "Content-Type: application/json" \
  -d '{"old_password":"...","new_password":"..."}' \
  http://192.168.4.1/api/auth/change-password
```
