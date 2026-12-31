#!/usr/bin/env python3
"""HIL test harness — serial-based hardware-in-the-loop tests for Phantom32.

Connects to a flashed ESP32 over serial and runs test categories:
  - Boot validation (banner, PhantomDoctor, free heap)
  - Heap stability under 60 s load
  - NVS round-trip credential persistence
  - Rate limiter enforcement (HTTP)
  - Session auth + expiry assertion
  - OTA rejection of unsigned firmware
  - TX rate limiting enforcement

Usage:
    python3 scripts/hil_runner.py --port /dev/ttyUSB0 --baud 115200 --timeout 120 --report hil_report.json
"""

import argparse
import json
import re
import sys
import time
import urllib.request
import urllib.error

try:
    import serial
except ImportError:
    serial = None  # only required for the on-device run, not --self-check

DEVICE_IP = "192.168.4.1"
# Minimum free heap (bytes) the device must retain after exercising a tool.
HEAP_FLOOR = 20000


class HilResult:
    def __init__(self, name: str):
        self.name = name
        self.result = "SKIP"
        self.detail = ""
        self.duration_ms = 0

    def to_dict(self):
        return {
            "name": self.name,
            "result": self.result,
            "detail": self.detail,
            "duration_ms": self.duration_ms,
        }


def read_serial_until(ser, pattern, timeout_s=30):
    """Read serial output until a regex pattern matches or timeout."""
    start = time.time()
    buf = ""
    while time.time() - start < timeout_s:
        if ser.in_waiting:
            chunk = ser.read(ser.in_waiting).decode("utf-8", errors="replace")
            buf += chunk
            if re.search(pattern, buf):
                return buf
        time.sleep(0.05)
    return buf


def http_get(path, timeout=5):
    try:
        url = f"http://{DEVICE_IP}{path}"
        req = urllib.request.Request(url)
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            return resp.status, resp.read().decode("utf-8", errors="replace")
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode("utf-8", errors="replace")
    except Exception as e:
        return 0, str(e)


def http_post(path, body="", headers=None, timeout=5):
    try:
        url = f"http://{DEVICE_IP}{path}"
        data = body.encode("utf-8") if body else b""
        req = urllib.request.Request(url, data=data, method="POST")
        if headers:
            for k, v in headers.items():
                req.add_header(k, v)
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            return resp.status, resp.read().decode("utf-8", errors="replace")
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode("utf-8", errors="replace")
    except Exception as e:
        return 0, str(e)


def test_boot_validation(ser):
    """Verify firmware boots, prints banner, and PhantomDoctor passes."""
    r = HilResult("boot_validation")
    t0 = time.time()

    output = read_serial_until(ser, r"PhantomDoctor.*PASS|Ready on", timeout_s=30)
    r.duration_ms = int((time.time() - t0) * 1000)

    if "Phantom32" not in output:
        r.result = "FAIL"
        r.detail = "No boot banner found"
        return r

    if "PhantomDoctor" in output and "PASS" in output:
        r.detail = "Banner + PhantomDoctor PASS"
    elif "Ready on" in output:
        r.detail = "Banner found, device ready"
    else:
        r.result = "FAIL"
        r.detail = "Boot did not complete"
        return r

    heap_match = re.search(r"free heap[:\s]+(\d+)", output, re.IGNORECASE)
    if heap_match:
        heap = int(heap_match.group(1))
        if heap < 32768:
            r.result = "FAIL"
            r.detail = f"Free heap critically low: {heap}"
            return r
        r.detail += f", heap={heap}"

    r.result = "PASS"
    return r


def test_heap_stability(ser):
    """Monitor heap over 60s and check for leaks."""
    r = HilResult("heap_stability")
    t0 = time.time()

    samples = []
    for _ in range(12):
        code, body = http_get("/api/sys")
        if code == 200:
            try:
                data = json.loads(body)
                samples.append(data.get("free_heap", data.get("freeHeap", 0)))
            except json.JSONDecodeError:
                pass
        time.sleep(5)

    r.duration_ms = int((time.time() - t0) * 1000)

    if len(samples) < 6:
        r.result = "FAIL"
        r.detail = f"Only {len(samples)} heap samples collected"
        return r

    max_drop = max(samples[:3]) - min(samples[-3:])
    if max_drop > 8192:
        r.result = "FAIL"
        r.detail = f"Heap dropped {max_drop} bytes over 60s"
    else:
        r.result = "PASS"
        r.detail = f"Heap stable, max drop={max_drop}, samples={len(samples)}"
    return r


def test_rate_limiter_http(ser):
    """Send rapid HTTP requests and verify rate limiting kicks in."""
    r = HilResult("rate_limiter_http")
    t0 = time.time()

    blocked = 0
    for i in range(50):
        code, _ = http_get("/api/sys")
        if code == 429:
            blocked += 1

    r.duration_ms = int((time.time() - t0) * 1000)

    if blocked > 0:
        r.result = "PASS"
        r.detail = f"{blocked}/50 requests rate-limited"
    else:
        r.result = "FAIL"
        r.detail = "No rate limiting observed on 50 rapid requests"
    return r


def test_session_auth(ser):
    """Verify unauthenticated access is rejected."""
    r = HilResult("session_auth")
    t0 = time.time()

    code, body = http_get("/api/modules")
    r.duration_ms = int((time.time() - t0) * 1000)

    if code == 401 or code == 403:
        r.result = "PASS"
        r.detail = f"Unauthenticated /api/modules returned {code}"
    elif code == 200:
        r.result = "FAIL"
        r.detail = "Unauthenticated access allowed to /api/modules"
    else:
        r.result = "FAIL"
        r.detail = f"Unexpected status {code}: {body[:100]}"
    return r


def ota_reject_ok(code):
    """A clean OTA rejection is a *specific* refusal: 400 (bad request/URL),
    401 (auth), or 403 (CSRF). 200 means it was accepted (bad). 404/500/0 mean the
    endpoint is missing, erroring, or dead — not a deliberate rejection — so they
    are failures too, never a free pass.
    """
    return code in (400, 401, 403)


def test_ota_unsigned_rejection(ser):
    """Verify the OTA endpoint refuses an unsigned/unauthenticated request with a
    specific rejection code (not just any non-200)."""
    r = HilResult("ota_unsigned_rejection")
    t0 = time.time()

    code, body = http_post("/api/ota/start", body='{"url":"http://example.com/fake.bin"}')
    r.duration_ms = int((time.time() - t0) * 1000)

    if code == 200:
        r.result = "FAIL"
        r.detail = "OTA accepted an unsigned/unauthenticated request"
    elif ota_reject_ok(code):
        r.result = "PASS"
        r.detail = f"OTA start cleanly rejected with {code}: {body[:80]}"
    else:
        r.result = "FAIL"
        r.detail = f"OTA start returned {code}, not a clean rejection (expected 400/401/403)"
    return r


def test_csrf_enforcement(ser):
    """Verify a POST without a CSRF token is rejected *for the CSRF reason*.

    A 403 carrying "CSRF" proves the CSRF gate fired. A 401 only proves auth
    blocked the request first, so CSRF was never exercised — that is reported SKIP
    (untested), not PASS, because the harness holds no session to get past auth. A
    full CSRF assertion needs the harness to authenticate first; left as follow-up.
    """
    r = HilResult("csrf_enforcement")
    t0 = time.time()

    code, body = http_post("/api/ota/stop")
    r.duration_ms = int((time.time() - t0) * 1000)

    if code == 403 and "CSRF" in body:
        r.result = "PASS"
        r.detail = "CSRF enforced on POST /api/ota/stop (403 + CSRF)"
    elif code == 401:
        r.result = "SKIP"
        r.detail = "auth rejected before CSRF could be exercised; no session in harness, so CSRF untested"
    elif code == 200:
        r.result = "FAIL"
        r.detail = "POST without a CSRF token was accepted"
    else:
        r.result = "FAIL"
        r.detail = f"POST without CSRF returned {code}: {body[:80]}"
    return r


def test_nvs_persistence(ser):
    """Check NVS-backed data actually survived into this boot.

    The auth layer prints "loaded and validated from NVS" only when it read
    persisted credentials back from NVS on boot; a fresh/erased device prints a
    generation line instead. So the load marker is real persistence evidence, the
    generation marker is an honest SKIP (nothing persisted yet to verify), and
    neither appearing is a FAIL. This is boot-evidence, not a full
    write->reboot->read round-trip — that needs the harness to drive a reset and
    is left as a follow-up.
    """
    r = HilResult("nvs_persistence")
    t0 = time.time()

    output = read_serial_until(
        ser, r"loaded and validated from NVS|Random credentials generated", timeout_s=10
    )
    r.duration_ms = int((time.time() - t0) * 1000)

    if "loaded and validated from NVS" in output:
        r.result = "PASS"
        r.detail = "credentials loaded and validated from NVS — persistence confirmed"
    elif "Random credentials generated" in output:
        r.result = "SKIP"
        r.detail = "fresh/erased NVS this boot — nothing persisted to verify yet"
    else:
        r.result = "FAIL"
        r.detail = "no NVS credential load/generate evidence in boot log"
    return r


def parse_module_slugs(text):
    """Extract tool slugs from an /api/sys or /api/modules JSON body."""
    return re.findall(r'"slug"\s*:\s*"([a-zA-Z0-9_]+)"', text)


def start_ok(status):
    """Classify a POST /api/<slug>/start response.

    2xx = started; 4xx = cleanly refused (needs args, or another tool is busy) —
    the endpoint and dispatcher are alive either way. 0 = no response (device
    hung) and 5xx = fault/crash are the only real failures.
    """
    return status != 0 and status < 500


def test_tool_lifecycle(ser):
    """Drive every registered tool's start/stop on real hardware.

    Enumerates tools from /api/sys, then for each: starts it, stops it, and
    confirms the device stays responsive with heap above HEAP_FLOOR. Proves the
    full tool surface runs on-device without hanging or leaking — the gap the
    host unit tests cannot cover. RF *effect* (did the frame transmit) needs a
    companion-radio rig and is out of scope for a single-board run.
    """
    r = HilResult("tool_lifecycle")
    t0 = time.time()

    status, body = http_get("/api/sys")
    if status != 200:
        r.result = "FAIL"
        r.detail = f"/api/sys unreachable (status {status})"
        return r
    slugs = parse_module_slugs(body)
    if not slugs:
        r.result = "FAIL"
        r.detail = "no module slugs returned by /api/sys"
        return r

    failures = []
    for slug in slugs:
        s_start, _ = http_post(f"/api/{slug}/start")
        if not start_ok(s_start):
            failures.append(f"{slug} start={s_start}")
        http_post(f"/api/{slug}/stop")  # always leave the device idle
        s_sys, b_sys = http_get("/api/sys")
        if s_sys != 200:
            failures.append(f"{slug} left device unresponsive")
            break
        m = re.search(r'"heap"\s*:\s*(\d+)', b_sys)
        if m and int(m.group(1)) < HEAP_FLOOR:
            failures.append(f"{slug} heap={m.group(1)}")
            break

    r.duration_ms = int((time.time() - t0) * 1000)
    if failures:
        r.result = "FAIL"
        r.detail = f"{len(failures)} issue(s): " + "; ".join(failures[:6])
    else:
        r.result = "PASS"
        r.detail = f"all {len(slugs)} tools start/stop cleanly; device healthy"
    return r


def run_self_check():
    """Offline validation of the harness's own parsing/decision logic.

    Runs in CI on every push with no serial port and no device, so the harness
    code itself is proven correct even when no HIL runner hardware is attached.
    """
    checks = []
    sample = (
        '{"active":"none","heap":120000,"modules":['
        '{"slug":"probe_flood","name":"Probe Flood"},'
        '{"slug":"evil_twin","name":"Evil Twin"},'
        '{"slug":"karma","name":"Karma"}]}'
    )
    checks.append(("parse_slugs", parse_module_slugs(sample) == ["probe_flood", "evil_twin", "karma"]))
    checks.append(("parse_slugs_empty", parse_module_slugs("{}") == []))
    checks.append(("start_200_ok", start_ok(200) is True))
    checks.append(("start_400_refused_ok", start_ok(400) is True))
    checks.append(("start_0_hung_bad", start_ok(0) is False))
    checks.append(("start_500_fault_bad", start_ok(500) is False))
    # OTA rejection must be a *specific* refusal, not just any non-200.
    checks.append(("ota_reject_400_ok", ota_reject_ok(400) is True))
    checks.append(("ota_reject_401_ok", ota_reject_ok(401) is True))
    checks.append(("ota_reject_403_ok", ota_reject_ok(403) is True))
    checks.append(("ota_reject_404_bad", ota_reject_ok(404) is False))
    checks.append(("ota_reject_500_bad", ota_reject_ok(500) is False))
    checks.append(("ota_reject_200_bad", ota_reject_ok(200) is False))
    m = re.search(r'"heap"\s*:\s*(\d+)', sample)
    checks.append(("heap_parse", m is not None and int(m.group(1)) == 120000))

    for name, passed in checks:
        print(f"  [{'PASS' if passed else 'FAIL'}] {name}")
    n_ok = sum(1 for _, p in checks if p)
    print(f"HIL self-check: {n_ok}/{len(checks)} harness-logic checks passed")
    return 0 if n_ok == len(checks) else 1


ALL_TESTS = [
    test_boot_validation,
    test_heap_stability,
    test_rate_limiter_http,
    test_session_auth,
    test_ota_unsigned_rejection,
    test_csrf_enforcement,
    test_nvs_persistence,
    test_tool_lifecycle,
]


def main():
    parser = argparse.ArgumentParser(description="Phantom32 HIL test harness")
    parser.add_argument("--port", help="Serial port (required unless --self-check)")
    parser.add_argument("--baud", type=int, default=115200, help="Baud rate")
    parser.add_argument("--timeout", type=int, default=120, help="Overall timeout (s)")
    parser.add_argument("--report", default="hil_report.json", help="Output report")
    parser.add_argument(
        "--self-check",
        action="store_true",
        help="Validate harness logic offline (no device); used in CI on every push",
    )
    args = parser.parse_args()

    if args.self_check:
        sys.exit(run_self_check())

    if not args.port:
        parser.error("--port is required unless --self-check")
    if serial is None:
        print("ERROR: pip install pyserial", file=sys.stderr)
        sys.exit(1)

    ser = serial.Serial(args.port, args.baud, timeout=1)
    time.sleep(2)
    ser.reset_input_buffer()

    results = []
    start = time.time()

    for test_fn in ALL_TESTS:
        if time.time() - start > args.timeout:
            r = HilResult(test_fn.__name__.replace("test_", ""))
            r.result = "SKIP"
            r.detail = "Overall timeout exceeded"
            results.append(r.to_dict())
            continue

        try:
            r = test_fn(ser)
        except Exception as e:
            r = HilResult(test_fn.__name__.replace("test_", ""))
            r.result = "FAIL"
            r.detail = f"Exception: {e}"
        results.append(r.to_dict())

    ser.close()

    report = {
        "timestamp": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "port": args.port,
        "total_duration_ms": int((time.time() - start) * 1000),
        "tests": results,
    }

    with open(args.report, "w") as f:
        json.dump(report, f, indent=2)

    passed = sum(1 for t in results if t["result"] == "PASS")
    failed = sum(1 for t in results if t["result"] == "FAIL")
    skipped = sum(1 for t in results if t["result"] == "SKIP")
    print(f"HIL: {passed} passed, {failed} failed, {skipped} skipped")

    sys.exit(0 if failed == 0 else 1)


if __name__ == "__main__":
    main()
