# ADR-006: Modular Directory Structure

**Status:** Accepted
**Date:** 2026-12-04

## Context

All 60+ header files lived in a flat `src/` directory, making it difficult to understand module boundaries, enforce layering, or navigate the codebase. New contributors had to read file prefixes to guess categories.

## Decision

Reorganize `src/` into a categorized subdirectory structure:

- `src/core/` — shared infrastructure (board, safety, types, frames, capture, diagnostics)
- `src/security/` — authentication, rate limiting, input validation
- `src/web/` — CLI, dashboard, web UI assets
- `src/modules/wifi/` — WiFi attack and defense modules
- `src/modules/ble/` — BLE scanning and advertising modules
- `src/modules/recon/` — passive reconnaissance (tracker scanner, skimmer detector, etc.)
- `src/modules/hardware/` — hardware bus sniffers (I2C, SPI, UART)
- `src/modules/system/` — system services (OTA, PCAP, honeypot, workflows)

Modules that remain tightly coupled to `main.cpp` (aegis, aegis_cli) stay in `src/` root.

## Consequences

- Include paths updated in `platformio.ini` via `-I` flags so existing `#include "module.h"` directives in unmoved files still resolve.
- CI, documentation, and route-inventory references updated to new paths.
- Future modules are created in the appropriate subdirectory by convention.
