#!/usr/bin/env python3
"""Validate shared and product-specific localization catalogs for DAK."""
from __future__ import annotations

import json
import re
import sys
import unicodedata
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
EXPECTED = ["en", "uk", "ru", "zh-Hans", "es", "fr", "de", "pt-BR", "ja", "ko", "ar", "hi", "tr", "it", "pl"]
LEGACY_REVIEWED = {"ru", "uk", "zh-Hans", "ar"}
NEW_DRAFTS = set(EXPECTED) - {"en"} - LEGACY_REVIEWED
BRACE_PLACEHOLDER = re.compile(r"\\{([A-Za-z][A-Za-z0-9_]*)\\}")
POSITIONAL_PLACEHOLDER = re.compile(r"%[1-9][0-9]*")
RTL = {"ar"}


def fail(message: str) -> None:
    print(f"i18n: ERROR: {message}", file=sys.stderr)
    raise SystemExit(1)


def read_json(path: Path, label: str) -> dict[str, Any]:
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"cannot read {label}: {exc}")
    if not isinstance(data, dict):
        fail(f"{label} must contain a JSON object")
    return data


def check_text(tag: str, key: str, value: Any, source: Any, positional: bool = False) -> None:
    if not isinstance(value, str) or not value.strip() or "\\ufffd" in value:
        fail(f"{tag}:{key}: empty or malformed translation")
    if unicodedata.normalize("NFC", value) != value:
        fail(f"{tag}:{key}: text must be NFC-normalized")
    if not positional:
        if BRACE_PLACEHOLDER.findall(str(source)) != BRACE_PLACEHOLDER.findall(value):
            fail(f"{tag}:{key}: named placeholder set differs from source")
    else:
        if POSITIONAL_PLACEHOLDER.findall(str(source)) != POSITIONAL_PLACEHOLDER.findall(value):
            fail(f"{tag}:{key}: positional placeholder set differs from source")


def check_catalog(
    path: Path,
    label: str,
    schema: str,
    expected_status: dict[str, str] | None = None,
    positional: bool = False,
    expected_key_count: int | None = None,
) -> dict[str, Any]:
    catalog = read_json(path, label)
    if catalog.get("schema") != schema:
        fail(f"{label}: unsupported schema {catalog.get('schema')!r}")
    if catalog.get("sourceLocale") != "en":
        fail(f"{label}: English must remain the source locale")
    locales = catalog.get("locales")
    if not isinstance(locales, dict) or set(locales) != set(EXPECTED):
        fail(f"{label}: expected exactly these 15 locales: {EXPECTED}")
    source_bundle = locales.get("en", {})
    source = source_bundle.get("messages")
    if not isinstance(source, dict) or not source:
        fail(f"{label}: English source catalog is empty")
    keys = set(source)
    if expected_key_count is not None and len(keys) != expected_key_count:
        fail(f"{label}: expected {expected_key_count} source message IDs, got {len(keys)}")

    for tag in EXPECTED:
        bundle = locales[tag]
        if not isinstance(bundle.get("name"), str) or not bundle["name"].strip():
            fail(f"{label}:{tag}: missing display name")
        expected_direction = "rtl" if tag in RTL else "ltr"
        if bundle.get("direction") != expected_direction:
            fail(f"{label}:{tag}: expected direction {expected_direction}")
        messages = bundle.get("messages")
        if not isinstance(messages, dict) or set(messages) != keys:
            missing = sorted(keys - set(messages or {}))
            extra = sorted(set(messages or {}) - keys)
            fail(f"{label}:{tag}: key mismatch; missing={missing[:8]}, extra={extra[:8]}")
        if expected_status is not None and bundle.get("status") != expected_status[tag]:
            fail(f"{label}:{tag}: expected status {expected_status[tag]!r}, got {bundle.get('status')!r}")
        for key, value in messages.items():
            check_text(tag, key, value, source[key], positional=positional)
    return catalog


def main() -> None:
    common_path = ROOT / "i18n" / "catalogs.v1.json"
    manifest_path = ROOT / "i18n" / "manifest.v1.json"
    common = check_catalog(
        common_path,
        "shared application catalog",
        "dak.i18n-catalog-set/v1",
        {tag: ("source" if tag == "en" else "machine-draft") for tag in EXPECTED},
        expected_key_count=42,
    )
    manifest = read_json(manifest_path, "shared localization manifest")
    if manifest.get("translatedLocales") != EXPECTED:
        fail("shared manifest translatedLocales must match the 15 catalog tags")
    if manifest.get("catalogMessageCount") != len(common["locales"]["en"]["messages"]):
        fail("shared manifest catalogMessageCount does not match the English source catalog")
    if manifest.get("releaseGate", {}).get("releaseReady") is not False:
        fail("releaseReady must remain false until UI extraction and human translation review are complete")

    # Mora's browser catalogs and the 350-tag registry are canonical shared assets.
    registry_path = ROOT / "i18n" / "languages.v1.json"
    browser_mora_path = ROOT / "i18n" / "mora.v1.json"
    registry = read_json(registry_path, "Mora language registry")
    if registry.get("count") != 350 or len(registry.get("languages", [])) != 350:
        fail("Mora language registry must contain 350 registered language tags")
    if len(set(registry.get("languages", []))) != 350:
        fail("Mora language registry contains duplicate language tags")
    if registry.get("translationLocales") != EXPECTED or registry.get("nativeTranslationLocales") != EXPECTED:
        fail("Mora registry must expose exactly the 15 bundled translation locales")
    if registry.get("coverage", {}).get("translatedLocaleCount") != 15:
        fail("Mora registry translatedLocaleCount must be 15")
    if registry.get("coverage", {}).get("completeTranslation") is not False:
        fail("Mora registry must not imply that every application surface is complete")

    mora_status = {
        tag: ("source" if tag == "en" else "complete" if tag in LEGACY_REVIEWED else "machine-draft")
        for tag in EXPECTED
    }
    browser_mora = check_catalog(
        browser_mora_path,
        "Mora browser catalog",
        "duck.mora-catalog/v1",
        mora_status,
        expected_key_count=45,
    )

    # Existing source trees keep product-specific copies; keep them byte-identical to the canonical assets.
    mirror_names = [
        "locale-runtime.v1.js",
        "language-pack-runtime.v1.js",
        "languages.v1.json",
        "catalogs.v1.json",
        "mora.v1.json",
    ]
    for name in mirror_names:
        canonical_path = ROOT / "i18n" / name
        mirror_path = ROOT / "mora" / "i18n" / name
        try:
            if canonical_path.read_bytes() != mirror_path.read_bytes():
                fail(f"Mora browser mirror is stale: mora/i18n/{name}")
        except OSError as exc:
            fail(f"Mora browser mirror is missing: mora/i18n/{name}: {exc}")

    # Validate the native shell's 118-key surface and separate draft translations from review status.
    native_path = ROOT / "docs" / "i18n" / "native-mora.v1.json"
    native_status = {
        tag: ("machine-draft" if tag in NEW_DRAFTS else "partial")
        for tag in EXPECTED
    }
    native = check_catalog(
        native_path,
        "native Mora catalog",
        "duck.native-mora-catalog/v1",
        native_status,
        positional=True,
        expected_key_count=118,
    )
    native_manifest = read_json(ROOT / "docs" / "i18n" / "manifest.v1.json", "native Mora manifest")
    if set(native_manifest.get("catalogs", {})) != set(EXPECTED):
        fail("native Mora manifest must register all 15 locales")
    native_info = native_manifest.get("nativeCatalog", {})
    if set(native_info.get("locales", [])) != set(EXPECTED):
        fail("native Mora manifest must register all 15 native locale packs")
    if native_info.get("messageCount") != 118 or native_info.get("completeTranslation") is not False:
        fail("native Mora manifest must preserve the 118-key scope and incomplete release gate")

    # The native runtime has separate common and browser-Mora source sets.
    native_common = check_catalog(
        ROOT / "src" / "mora" / "i18n" / "catalogs.v1.json",
        "Mora native common catalog",
        "dak.i18n-catalog-set/v1",
        mora_status,
        expected_key_count=15,
    )
    native_browser_mora = check_catalog(
        ROOT / "src" / "mora" / "i18n" / "mora.v1.json",
        "Mora native browser catalog",
        "duck.mora-catalog/v1",
        mora_status,
        expected_key_count=45,
    )
    if native_browser_mora["locales"]["en"]["messages"] != browser_mora["locales"]["en"]["messages"]:
        fail("Mora browser source catalog differs between canonical and native source trees")

    total = len(common["locales"]["en"]["messages"]) + len(browser_mora["locales"]["en"]["messages"]) + len(native["locales"]["en"]["messages"])
    print(
        f"i18n: OK — {len(EXPECTED)} locales; {total} shared, browser Mora and native Mora IDs; "
        "350 BCP-47 tags registered; 10 new locale packs await human review."
    )
    print("i18n: Product-surface completeness remains false until every app screen and dialog is extracted and wired.")

if __name__ == "__main__":
    main()
