#!/usr/bin/env python3
"""Validate Duck's pinned peer source set and federation metadata."""

from __future__ import annotations

import argparse
import configparser
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXPECTED = {
    "reaper": ("Ivan-VHS/Reaper", "ecosystem/Reaper", "94e2f1882380c4946e8a329f5e3cd2b6a87b605c", "sha1"),
    "pytyliki": ("Ivan-VHS/Pytyliki", "ecosystem/Pytyliki", "68b3787b0a2afc3823b38df853d7d137f20a0f6d", "sha1"),
    "oplague": ("Ivan-VHS/OPlague", "ecosystem/OPlague", "b7b541043422561f28795ad549c52fce116c73c8", "sha1"),
    "ventusample": ("Ivan-VHS/VentuSample", "ecosystem/VentuSample", "3a2fcb2fe1b66cc6ecc180e7f9cda025f156b7de", "sha1"),
    "kaskad": ("Ivan-VHS/Kaskad", "ecosystem/Kaskad", "23a28b9b9a739188b4399d3dcbd16d16964d710b", "sha1"),
    "sam": ("Ivan-VHS/SAM", "ecosystem-snapshots/SAM", "a0f8013cb7be2df318b187fa3c6e0646154faee26ba8e620bcfa2349a3dac7e1", "sha256"),
    "potreby": ("Ivan-VHS/Potreby", "ecosystem-snapshots/Potreby", "bcc1328c1531d95e1eaa33511a14877b89846d427dee64c87d5d24a61f9070b8", "sha256"),
    "dind": ("Ivan-VHS/DIND", "ecosystem-snapshots/DIND", "f8544c4324d934f8a30f5adbc9855cb180f664849d9f926516033f24e9c3193f", "sha256"),
}


def load_json(relative: str) -> dict:
    return json.loads((ROOT / relative).read_text(encoding="utf-8"))


def fail(message: str) -> None:
    raise SystemExit(f"DUCK_ECOSYSTEM_REGISTRY_V1:FAIL: {message}")


def git(*args: str) -> str:
    import subprocess
    result = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True)
    if result.returncode:
        fail(f"git {' '.join(args)} failed: {result.stderr.strip()}")
    return result.stdout.strip()


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--require-snapshots", action="store_true")
    args = parser.parse_args()

    ecosystem = load_json(".architecture/duck-ecosystem.v1.json")
    federation = load_json("federation/repositories.v2.json")
    mora = load_json("federation/mora-external-workbenches.v1.json")
    pins = load_json(".architecture/sha256-peer-source-pins.v1.json")

    ids = set(EXPECTED)
    eco_records = {item["id"]: item for item in ecosystem["repositories"]}
    fed_records = {item["id"]: item for item in federation["repositories"]}
    mora_records = {item["id"]: item for item in mora["workbenches"]}
    if set(eco_records) != {"duck", *ids}:
        fail("ecosystem registry must contain Duck and exactly eight peers")
    if set(fed_records) != ids or set(mora_records) != ids:
        fail("federation and Mora registries must contain exactly eight peers")
    if ecosystem["github"]["repositories_count"] != 9:
        fail("expected nine accessible repositories including Duck")
    if "kungen" in eco_records or "kungen" in fed_records or "kungen" in mora_records:
        fail("Kungen must be excluded")
    if federation.get("checkout_strategy") != "hybrid-git-submodules+sha256-vendor-snapshots":
        fail("unexpected checkout strategy")

    for project_id, (repository, path, commit, object_format) in EXPECTED.items():
        eco = eco_records[project_id]
        fed = fed_records[project_id]
        workbench = mora_records[project_id]
        expected = (repository, path, commit, object_format)
        actual_eco = (eco["repository"], eco["source_path"], eco["source_commit"], eco["source_object_format"])
        actual_fed = (fed["repository"], fed["path"], fed["pinned_commit"], fed["source_object_format"])
        actual_mora = (workbench["project"], workbench["checkout_path"], workbench["source_commit"], workbench["source_object_format"])
        if actual_eco != expected or actual_fed != expected or actual_mora != expected:
            fail(f"source pin mismatch for {project_id}")
        if fed.get("auto_build") is not False or fed.get("auto_execute") is not False:
            fail(f"auto build/execute must remain disabled for {project_id}")
        if workbench.get("integration_mode") != "panel_only":
            fail(f"Mora workbench is not panel-only for {project_id}")

    ini = configparser.ConfigParser(interpolation=None)
    if not ini.read(ROOT / ".gitmodules", encoding="utf-8"):
        fail(".gitmodules missing")
    actual_modules = {}
    for section in ini.sections():
        if section.startswith('submodule "'):
            row = ini[section]
            actual_modules[row.get("path", "")] = (row.get("url", ""), row.get("branch", ""))
    expected_modules = {
        path: (f"https://github.com/{repository}.git", "main")
        for repository, path, _commit, fmt in EXPECTED.values() if fmt == "sha1"
    }
    if actual_modules != expected_modules:
        fail(".gitmodules must contain exactly the five canonical SHA-1 source checkouts")

    for project_id, (_repository, path, commit, fmt) in EXPECTED.items():
        if fmt == "sha1":
            row = git("ls-tree", "HEAD", path)
            if not row:
                fail(f"missing submodule gitlink {path}")
            metadata, _ = row.split("\t", 1)
            if metadata.split() != ["160000", "commit", commit]:
                fail(f"submodule pin mismatch for {project_id}")
        else:
            target = ROOT / path
            receipt_path = ROOT / ".architecture" / "source-import-receipts" / f"{project_id}.json"
            if not target.is_dir() or not receipt_path.is_file():
                if args.require_snapshots:
                    fail(f"snapshot or receipt missing for {project_id}")
                continue
            receipt = load_json(f".architecture/source-import-receipts/{project_id}.json")
            if (receipt.get("repository"), receipt.get("source_commit"), receipt.get("source_object_format"),
                receipt.get("target_path"), receipt.get("status")) != (
                _repository, commit, "sha256", path, "complete"
            ):
                fail(f"import receipt mismatch for {project_id}")

    for path in ("federation/OPlague", "federation/Pytyliki", "federation/Reaper", "federation/VentuSample"):
        if git("ls-tree", "HEAD", path):
            fail(f"duplicate legacy federation source checkout remains: {path}")

    pending = [
        project_id for project_id, (_repo, _path, _commit, fmt) in EXPECTED.items()
        if fmt == "sha256" and not (ROOT / ".architecture/source-import-receipts" / f"{project_id}.json").is_file()
    ]
    if pending and args.require_snapshots:
        fail("snapshot receipts pending: " + ", ".join(pending))
    if pending:
        print("DUCK_ECOSYSTEM_REGISTRY_V1:PASS_WITH_SNAPSHOT_IMPORT_PENDING=" + ",".join(pending))
    else:
        print("DUCK_ECOSYSTEM_REGISTRY_V1:PASS")
    return 0


if __name__ == "__main__":
    main()
