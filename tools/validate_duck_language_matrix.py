#!/usr/bin/env python3
"""Validate Duck's versioned language/layer matrix and its source evidence.

This is an evidence checker, not a compiler detector and not an execution test.
It deliberately refuses to convert a declared language role into a support claim.
"""
from __future__ import annotations

import argparse
import json
import sys
import tempfile
from collections import Counter
from pathlib import Path
from typing import Any

SCHEMA = "duck.language-matrix.v1"
STATES = {"specified", "source-present", "host-tested", "target-tested", "hardware-qualified"}
LANGUAGES = {"assembly", "c", "c11", "reaper", "rust", "cpp20", "pytyliki", "python"}
EXPECTED = {
    "bootloader": ({"assembly"}, {"c"}),
    "cpu-context": ({"assembly"}, {"reaper"}),
    "hal": ({"c11"}, {"reaper"}),
    "monolithic-kernel": ({"reaper"}, {"c11"}),
    "microkernel-components": ({"reaper"}, {"rust"}),
    "scheduler": ({"reaper"}, {"c11"}),
    "memory-manager": ({"reaper"}, {"c11", "assembly"}),
    "syscalls": ({"reaper"}, {"assembly"}),
    "usb-pcie-nvme": ({"c11", "rust"}, {"reaper"}),
    "gpu-drivers": ({"c", "rust"}, {"assembly"}),
    "filesystems": ({"reaper"}, {"c11"}),
    "network-stack": ({"reaper", "rust"}, {"c11"}),
    "processes-services": ({"reaper", "rust"}, {"cpp20"}),
    "compositor-window-manager": ({"cpp20"}, {"rust"}),
    "mora-desktop": ({"cpp20"}, {"reaper"}),
    "system-utilities": ({"pytyliki"}, {"reaper"}),
    "build-testing": ({"pytyliki"}, {"python"}),
    "game-runtime": ({"cpp20"}, {"rust"}),
    "ai-infrastructure": ({"cpp20", "rust"}, {"python"}),
}


def safe_repo_file(root: Path, raw: Any) -> Path:
    if not isinstance(raw, str) or not raw.strip():
        raise ValueError("evidence path must be a non-empty string")
    rel = Path(raw)
    if rel.is_absolute() or ".." in rel.parts:
        raise ValueError(f"evidence path escapes repository: {raw!r}")
    base = root.resolve()
    candidate = (base / rel).resolve()
    try:
        candidate.relative_to(base)
    except ValueError as exc:
        raise ValueError(f"evidence path escapes repository: {raw!r}") from exc
    if not candidate.is_file():
        raise ValueError(f"evidence file does not exist: {raw}")
    return candidate


def audit(root: Path) -> tuple[list[str], dict[str, Any]]:
    errors: list[str] = []
    manifest_path = root / "native" / "language_contract" / "duck-language-matrix.v1.json"
    try:
        data = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        return [f"cannot read matrix manifest: {exc}"], {}

    if data.get("schema") != SCHEMA:
        errors.append(f"schema must be {SCHEMA}")
    if data.get("product") != "Duck OS":
        errors.append("product must be Duck OS")
    if not isinstance(data.get("execution_policy"), dict):
        errors.append("execution_policy must be an object")

    languages = data.get("languages")
    language_ids: set[str] = set()
    if not isinstance(languages, list):
        errors.append("languages must be an array")
        languages = []
    for index, language in enumerate(languages):
        if not isinstance(language, dict):
            errors.append(f"languages[{index}] must be an object")
            continue
        language_id = language.get("id")
        if language_id not in LANGUAGES:
            errors.append(f"languages[{index}] has unknown id {language_id!r}")
        elif language_id in language_ids:
            errors.append(f"duplicate language id {language_id!r}")
        else:
            language_ids.add(language_id)
        for field in ("label", "accepted_forms", "scope", "execution_boundary"):
            if field not in language:
                errors.append(f"languages[{index}].{field} is required")

    layers = data.get("layers")
    if not isinstance(layers, list):
        return errors + ["layers must be an array"], {}
    if len(layers) != len(EXPECTED):
        errors.append(f"expected {len(EXPECTED)} layers, found {len(layers)}")

    seen: set[str] = set()
    evidence_count = 0
    state_counts: Counter[str] = Counter()
    for index, layer in enumerate(layers):
        prefix = f"layers[{index}]"
        if not isinstance(layer, dict):
            errors.append(f"{prefix} must be an object")
            continue
        layer_id = layer.get("id")
        if not isinstance(layer_id, str) or not layer_id:
            errors.append(f"{prefix}.id must be a non-empty string")
            continue
        if layer_id in seen:
            errors.append(f"duplicate layer id {layer_id!r}")
        seen.add(layer_id)
        if layer_id not in EXPECTED:
            errors.append(f"unexpected layer id {layer_id!r}")
            continue
        primary = layer.get("primary")
        additional = layer.get("additional")
        if not isinstance(primary, list) or not isinstance(additional, list):
            errors.append(f"{prefix}: primary and additional must be arrays")
            primary = [] if not isinstance(primary, list) else primary
            additional = [] if not isinstance(additional, list) else additional
        primary_set, additional_set = EXPECTED[layer_id]
        if set(primary) != primary_set or len(primary) != len(primary_set):
            errors.append(f"{prefix}.primary does not match the versioned layer contract")
        if set(additional) != additional_set or len(additional) != len(additional_set):
            errors.append(f"{prefix}.additional does not match the versioned layer contract")
        for language_id in primary + additional:
            if language_id not in LANGUAGES:
                errors.append(f"{prefix} references unknown language {language_id!r}")
        if set(primary) & set(additional):
            errors.append(f"{prefix} repeats a language as both primary and additional")

        state = layer.get("status")
        if state not in STATES:
            errors.append(f"{prefix}.status must be one of {sorted(STATES)}")
        else:
            state_counts[state] += 1
        gaps = layer.get("gaps")
        if not isinstance(gaps, list) or not gaps or not all(isinstance(x, str) and x.strip() for x in gaps):
            errors.append(f"{prefix}.gaps must explain remaining qualification limits")
        evidence = layer.get("evidence")
        if not isinstance(evidence, list) or not evidence:
            errors.append(f"{prefix}.evidence must be a non-empty array")
            evidence = []
        for raw in evidence:
            try:
                safe_repo_file(root, raw)
                evidence_count += 1
            except ValueError as exc:
                errors.append(f"{prefix}.evidence: {exc}")

    missing = set(EXPECTED) - seen
    for layer_id in sorted(missing):
        errors.append(f"missing layer {layer_id!r}")

    return errors, {
        "repository": data.get("repository"),
        "layers": len(layers),
        "languages": len(language_ids),
        "verified_evidence_files": evidence_count,
        "support_states": dict(sorted(state_counts.items())),
    }


def self_test() -> None:
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        (root / "ok.txt").write_text("ok", encoding="utf-8")
        assert safe_repo_file(root, "ok.txt").is_file()
        for bad in ("../outside.txt", "/etc/passwd", ""):
            try:
                safe_repo_file(root, bad)
            except ValueError:
                pass
            else:
                raise AssertionError(f"unsafe evidence path accepted: {bad!r}")
    assert len(EXPECTED) == 19
    assert EXPECTED["bootloader"] == ({"assembly"}, {"c"})
    assert "c" in LANGUAGES and "c11" in LANGUAGES
    assert EXPECTED["usb-pcie-nvme"] == ({"c11", "rust"}, {"reaper"})
    assert EXPECTED["gpu-drivers"] == ({"c", "rust"}, {"assembly"})
    assert "c" in LANGUAGES and "c11" in LANGUAGES
    assert EXPECTED["ai-infrastructure"] == ({"cpp20", "rust"}, {"python"})
    print("Duck language matrix self-test: PASS")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--check", action="store_true", help="validate manifest and all evidence paths")
    mode.add_argument("--self-test", action="store_true", help="exercise path and contract invariants")
    parser.add_argument("--repo-root", type=Path, default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    errors, summary = audit(args.repo_root.resolve())
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("DUCK LANGUAGE MATRIX PASS")
    print(json.dumps(summary, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
