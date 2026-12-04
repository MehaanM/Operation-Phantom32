# Maintenance Program — Phantom32

**Last updated:** 2026-12-04

---

## Routine Tasks

### Weekly

- [ ] Review CI pipeline health — check for flaky tests or timeout increases
- [ ] Review dependency vulnerability scan results (pip-audit artifacts)
- [ ] Check GitHub Issues for security-related reports

### Monthly

- [ ] Update PlatformIO core and platform packages
- [ ] Review and update NimBLE-Arduino if new patch releases available
- [ ] Run full 13-board build locally to catch environment-specific regressions
- [ ] Review memory budget trends — check RAM/Flash usage deltas
- [ ] Audit NVS key usage — ensure no namespace collisions from new modules

### Quarterly

- [ ] Review and update SBOM (CycloneDX)
- [ ] Review Architecture Decision Records — close or supersede stale ADRs
- [ ] Run gitleaks on full history (beyond CI's incremental scan)
- [ ] Review and update docs/dependency-inventory.md
- [ ] Test firmware upgrade path from N-2 version
- [ ] Review credential version migration path

### Annually

- [ ] Review PBKDF2 iteration count against current hardware capabilities
- [ ] Review session TTL and lockout parameters
- [ ] Full security architecture review
- [ ] Update hardware compatibility matrix with new ESP32 variants

---

## Dependency Update Procedure

1. Create a feature branch
2. Update the dependency in `platformio.ini`
3. Build all 13 environments locally
4. Run native test suite with sanitizers
5. Review changelog for breaking changes
6. Test BLE functionality if NimBLE updated
7. Update `docs/dependency-inventory.md`
8. Push and verify full CI pipeline passes

---

## Credential Version Bump Procedure

When changing the credential scheme (hash algorithm, iteration count, key derivation):

1. Increment `AM_CRED_VER` in `src/security/auth_manager.h`
2. Update `am_load_or_generate_creds()` for the new scheme
3. Ensure backward compatibility — old NVS data triggers regeneration, not crash
4. Update `docs/security/AUTHENTICATION.md`
5. Update `docs/decisions/` with a new ADR explaining the change
6. Test: flash new firmware over old firmware, verify credentials regenerate
7. Update the engineering spec version number

---

## Incident Response

### Security Vulnerability

1. Assess severity (CVSS if applicable)
2. Develop fix on a private branch
3. Test fix across all 13 build environments
4. Push fix, verify CI passes
5. Tag a patch release
6. Update `docs/security/audit-report.md`
7. Notify users via GitHub release notes

### Build Failure

1. Check CI logs for the failing job
2. Determine if failure is in source, test, or infrastructure
3. For infrastructure failures (runner issues, CDN outages), re-run
4. For source/test failures, fix on a branch and verify before merging

### Memory Budget Exceeded

1. Identify the commit that pushed usage over budget
2. Profile with `pio run -e <env>` memory report
3. Options: move data to PROGMEM, reduce buffer sizes, make feature conditional
4. If Flash > 96% on PSRAM builds, consider moving modules to PHANTOM32_LITE exclusion

---

## Release Checklist

See `docs/release-checklist.md` for the full pre-release procedure.

Key gates:

- All 13 board builds pass
- Coverage ≥ 85% line / 80% branch
- No gitleaks findings
- No cppcheck errors
- All markdown links resolve
- Route inventory matches source
- Memory budgets within limits
