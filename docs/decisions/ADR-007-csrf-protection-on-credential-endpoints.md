# ADR-007: CSRF Protection on Credential Endpoints

**Status:** Accepted
**Date:** 2026-12-04

## Context

The ESP32 WebServer has no middleware support, so request validation happens inside each handler. State-changing credential endpoints (password change, WiFi password change, credential reset) were vulnerable to cross-site request forgery if a user's browser was tricked into submitting a forged request while authenticated.

## Decision

Add CSRF token validation to the three credential-management endpoints:

- `POST /api/auth/reset-creds`
- `POST /api/auth/change-password`
- `POST /api/auth/change-wifi-password`

Tokens are 32-byte hex strings generated from hardware RNG, rotated on each `GET /api/auth/status` request. Clients submit the token via `X-CSRF-Token` header or `csrf_token` JSON body field.

## Alternatives Considered

- **SameSite cookies alone:** Already set (`SameSite=Strict`), but defense-in-depth warranted a token layer since the device runs on a local network where DNS rebinding attacks are possible.
- **Double-submit cookie:** More complex; a dedicated token is simpler and equally effective for single-origin use.

## Consequences

- Web UI must fetch a CSRF token from `/api/auth/status` before calling credential endpoints.
- API key authentication bypasses CSRF (scripted access doesn't use browser cookies).
- Token rotation per status request limits replay windows.
