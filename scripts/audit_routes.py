#!/usr/bin/env python3
"""audit_routes.py — Cross-check docs/route-inventory.json against source.

For every route marked auth_required: true in the inventory, verify that
the corresponding source file contains both:
  1. A server.on("<path>", ...) registration.
  2. An auth_check() call inside that handler block.

Exit 0 on success, 1 on any discrepancy.

Usage:
  python3 scripts/audit_routes.py              # from repo root
  python3 scripts/audit_routes.py --verbose    # print each route result
"""

import argparse
import json
import re
import sys
from pathlib import Path


def load_inventory(path: Path) -> list[dict]:
    with path.open() as f:
        data = json.load(f)
    return data["routes"]


def load_source(path: Path) -> str:
    with path.open() as f:
        return f.read()


def find_handler_block(content: str, route_path: str) -> str | None:
    """Return the text of the server.on() handler that registers route_path,
    or None if the registration is not found.

    Handles both inline lambdas and named function references.  When the
    handler is a named function (e.g. server.on("/path", HTTP_GET, myFunc)),
    the function body is located in the same source file.
    """
    pat = re.compile(
        r'server\.on\s*\(\s*"' + re.escape(route_path) + r'".*?(?=server\.on|\Z)',
        re.DOTALL,
    )
    m = pat.search(content)
    if m is None:
        return None

    block = m.group(0)

    # If auth_check or route_enforce already appears in the inline block, return as-is.
    if "auth_check" in block or "route_enforce" in block:
        return block

    # Check for a named handler: server.on("/path", HTTP_*, handler_name);
    named = re.search(
        r'server\.on\s*\(\s*"' + re.escape(route_path) + r'"\s*,\s*\w+\s*,\s*(\w+)\s*\)',
        content,
    )
    if named:
        func_name = named.group(1)
        # Find the function body in the same file.
        func_pat = re.compile(
            r'(?:static\s+)?(?:void|bool|int|String)\s+' + re.escape(func_name)
            + r'\s*\([^)]*\)\s*\{',
            re.DOTALL,
        )
        fm = func_pat.search(content)
        if fm:
            # Grab from the function signature to its closing brace (brace-matched).
            start = fm.start()
            brace_depth = 0
            end = start
            for i in range(fm.end() - 1, len(content)):
                if content[i] == '{':
                    brace_depth += 1
                elif content[i] == '}':
                    brace_depth -= 1
                    if brace_depth == 0:
                        end = i + 1
                        break
            block = content[start:end]

    return block


def check_route(route: dict, sources: dict[str, str]) -> tuple[bool, str]:
    """Check one route entry. Returns (ok, message)."""
    path       = route["path"]
    method     = route["method"]
    source_key = route["source_file"]
    auth_req   = route["auth_required"]

    if source_key not in sources:
        return False, f"[MISSING SOURCE] {path}: source file '{source_key}' not found on disk"

    content = sources[source_key]
    handler = find_handler_block(content, path)

    if handler is None:
        return False, f"[NOT REGISTERED] {path}: no server.on() found in {source_key}"

    has_guard = "auth_check" in handler or "route_enforce" in handler
    if auth_req and not has_guard:
        return False, f"[UNGUARDED] {path}: auth_required=true but no auth_check()/route_enforce() in handler ({source_key})"

    if not auth_req and has_guard:
        # Non-sensitive route has an auth guard — not an error, just informational.
        return True, f"[OK/INFO] {path}: auth_required=false but auth_check() present (over-protected, fine)"

    return True, f"[OK] {method} {path}"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verbose", "-v", action="store_true",
                        help="Print result for every route, not just failures")
    parser.add_argument("--inventory", default="docs/route-inventory.json",
                        help="Path to route-inventory.json")
    args = parser.parse_args()

    repo_root = Path(__file__).parent.parent

    inventory_path = repo_root / args.inventory
    if not inventory_path.exists():
        print(f"ERROR: Inventory not found: {inventory_path}", file=sys.stderr)
        return 1

    routes = load_inventory(inventory_path)

    # Pre-load every unique source file referenced in the inventory.
    source_keys = {r["source_file"] for r in routes}
    sources: dict[str, str] = {}
    for key in source_keys:
        full = repo_root / key
        if full.exists():
            sources[key] = load_source(full)
        else:
            sources[key] = ""  # will trigger NOT REGISTERED below

    failures = []
    for route in routes:
        ok, msg = check_route(route, sources)
        if not ok:
            failures.append(msg)
            print(msg)
        elif args.verbose:
            print(msg)

    total    = len(routes)
    guarded  = sum(1 for r in routes if r["auth_required"])
    public   = total - guarded

    print()
    print(f"Route inventory summary:")
    print(f"  Total routes    : {total}")
    print(f"  Auth-required   : {guarded}")
    print(f"  Public          : {public}")
    print(f"  Failures        : {len(failures)}")

    if failures:
        print("\nAudit FAILED.", file=sys.stderr)
        return 1

    print("\nAudit PASSED.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
