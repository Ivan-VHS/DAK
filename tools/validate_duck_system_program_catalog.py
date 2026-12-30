#!/usr/bin/env python3
"""Validate Duck's 563-entry Reaper system-program catalogue."""

from __future__ import annotations

import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXPECTED_COUNT = 563
EXPECTED_SCHEMA = "duck.system-program-catalog.v1"
EXPECTED_CATEGORIES = {
    "boot", "process", "memory", "storage", "files", "network", "security",
    "identity", "devices", "packages", "services", "diagnostics", "desktop",
    "power", "media", "recovery", "virtualization", "developer", "locale",
    "maintenance", "platform",
}
EXPECTED_EFFECTS = {"read", "write", "process", "device", "network", "power", "security", "package"}


def fail(message: str) -> None:
    raise SystemExit(f"ERROR: {message}")


def main() -> int:
    paths = {
        "catalogue": ROOT / "system-programs/system-program-catalog.v1.json",
        "reaper": ROOT / "system-programs/system-program-catalog.rpr",
        "header": ROOT / "native/reaper/include/dak/reaper/system_program_catalog.h",
        "source": ROOT / "native/reaper/src/system_program_catalog.c",
        "tests": ROOT / "native/reaper/tests/test_system_program_catalog.c",
        "cmake": ROOT / "CMakeLists.txt",
    }
    try:
        data = json.loads(paths["catalogue"].read_text(encoding="utf-8"))
        content = {key: path.read_text(encoding="utf-8") for key, path in paths.items() if key != "catalogue"}
    except (OSError, json.JSONDecodeError) as error:
        fail(f"cannot read required source: {error}")

    if data.get("schema") != EXPECTED_SCHEMA or data.get("version") != 1:
        fail("unexpected catalogue schema or version")
    if data.get("operating_system") != "Duck" or data.get("language") != "Reaper":
        fail("OS/language identity must be Duck / Reaper")
    if data.get("count") != EXPECTED_COUNT or data.get("maturity") != "specified":
        fail("declared count or maturity is incorrect")
    if "No native program provider" not in data.get("execution_boundary", ""):
        fail("fail-closed execution boundary is missing")

    programs = data.get("programs")
    if not isinstance(programs, list) or len(programs) != EXPECTED_COUNT:
        fail(f"expected exactly {EXPECTED_COUNT} programme records")
    expected_ids = [f"DUCK-SYS-{index:03d}" for index in range(1, EXPECTED_COUNT + 1)]
    ids = [item.get("id") for item in programs]
    if ids != expected_ids:
        fail("IDs must be contiguous DUCK-SYS-001 through DUCK-SYS-563")

    names = [item.get("name") for item in programs]
    if len(set(names)) != EXPECTED_COUNT:
        fail("program names are not unique")
    for item in programs:
        if not isinstance(item.get("name"), str) or not re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*", item["name"]):
            fail(f"invalid program name on {item.get('id')!r}")
        if item.get("category") not in EXPECTED_CATEGORIES:
            fail(f"unknown category on {item['id']}")
        if item.get("effect") not in EXPECTED_EFFECTS:
            fail(f"unknown effect on {item['id']}")
        if item.get("maturity") != "specified":
            fail(f"unexpected maturity promotion on {item['id']}")
        if item.get("allowed_profiles") != ["hosted", "simulator"]:
            fail(f"unexpected runtime profile set on {item['id']}")
        for field in ("summary", "capability", "adapter"):
            if not isinstance(item.get(field), str) or not item[field].strip():
                fail(f"missing {field} on {item['id']}")

    totals = Counter(item["category"] for item in programs)
    declared = {item["id"]: item["count"] for item in data.get("categories", [])}
    if set(declared) != EXPECTED_CATEGORIES or any(declared[key] != totals[key] for key in EXPECTED_CATEGORIES):
        fail("declared category counts do not match records")
    if sum(totals.values()) != EXPECTED_COUNT:
        fail("category counts do not sum to 563")

    reaper = content["reaper"]
    if "DUCK_SYSTEM_PROGRAM_COUNT := 563" not in reaper:
        fail("Reaper source is missing the fixed catalogue count")
    if reaper.count('["DUCK-SYS-') != EXPECTED_COUNT:
        fail("Reaper source does not contain all 563 records")
    wrappers = re.findall(r"^export craft duck_sys_\d{3}\(", reaper, flags=re.MULTILINE)
    if len(wrappers) != EXPECTED_COUNT:
        fail("Reaper source must export 563 named entry points")
    if 'yield ["DENY", "provider-not-integrated"' not in reaper:
        fail("Reaper admission must fail closed")

    if "#define DAK_SYSTEM_PROGRAM_COUNT 563U" not in content["header"]:
        fail("native ABI count is not 563")
    if "dak_system_program_admit" not in content["source"] or "DAK_SYSTEM_PROGRAM_NOT_INTEGRATED" not in content["source"]:
        fail("native admission implementation is missing")
    if "test_admission_fails_closed_until_integrated" not in content["tests"]:
        fail("native fail-closed regression coverage is missing")
    if "dak_system_program_catalog" not in content["cmake"] or "dak-system-program-catalog" not in content["cmake"]:
        fail("CMake library/test target is not registered")

    print(f"Valid Duck system-program catalogue: {EXPECTED_COUNT} unique Reaper entry points.")
    for category in sorted(totals):
        print(f"  {category}: {totals[category]}")
    print("Maturity: specified; native dispatch remains disabled until providers are integrated.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
