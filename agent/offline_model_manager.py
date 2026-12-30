#!/usr/bin/env python3
"""Local-only GGUF inventory, model integrity and hardware diagnostics."""
from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
import platform
import re
import shutil
import subprocess
from pathlib import Path
from typing import Any

from offline_ai_host import CATALOG_SCHEMA, MAX_MODEL_BYTES, OfflineAIError, load_model_spec

MODEL_ID = re.compile(r"^[a-z0-9][a-z0-9._-]{0,63}$")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def scan_models(root: Path, *, context_size: int = 8192, max_output_tokens: int = 2048) -> dict[str, Any]:
    if root.is_symlink() or not root.is_dir():
        raise OfflineAIError("model root must be an existing non-symlink directory")
    base = root.resolve(strict=True)
    if not 256 <= context_size <= 131072 or not 1 <= max_output_tokens <= min(context_size, 8192):
        raise OfflineAIError("model context/output limits are outside the supported range")
    entries: list[dict[str, Any]] = []
    used: set[str] = set()
    total_bytes = 0
    for current, directories, filenames in os.walk(base, followlinks=False):
        folder = Path(current)
        directories[:] = [name for name in directories if not (folder / name).is_symlink()]
        for filename in sorted(filenames):
            path = folder / filename
            if path.is_symlink() or path.suffix.lower() != ".gguf":
                continue
            try:
                size = path.stat().st_size
            except OSError:
                continue
            if not path.is_file() or not 0 < size <= MAX_MODEL_BYTES:
                continue
            digest = sha256_file(path)
            stem = re.sub(r"[^a-z0-9._-]+", "-", path.stem.lower()).strip("-._") or "model"
            model_id = stem[:55]
            if not MODEL_ID.fullmatch(model_id) or model_id in used:
                model_id = f"{stem[:45] or 'model'}-{digest[:8]}"
            suffix = 1
            candidate = model_id
            while candidate in used:
                candidate = f"{model_id[:55]}-{suffix}"
                suffix += 1
            model_id = candidate
            used.add(model_id)
            entries.append({
                "id": model_id,
                "path": path.relative_to(base).as_posix(),
                "sha256": digest,
                "context_size": context_size,
                "max_output_tokens": max_output_tokens,
                "license": "REVIEW_AND_ENTER_THE_MODEL_LICENSE",
                "license_accepted": False,
            })
            total_bytes += size
            if len(entries) > 128:
                raise OfflineAIError("more than 128 GGUF files found; split the local model catalog")
    return {
        "schema": CATALOG_SCHEMA,
        "models": entries,
        "inventory": {
            "files_found": len(entries),
            "total_bytes": total_bytes,
            "license_acceptance_required": True,
            "model_loading_performed": False,
            "network_access_performed": False,
        },
    }


def write_catalog(output: Path, document: dict[str, Any]) -> None:
    output = output.expanduser()
    if output.exists() and output.is_symlink():
        raise OfflineAIError("catalog output must not be a symlink")
    output.parent.mkdir(parents=True, exist_ok=True)
    target = output.parent.resolve(strict=True) / output.name
    if target.exists() and not target.is_file():
        raise OfflineAIError("catalog output must be a regular file")
    temporary = target.with_name(target.name + ".tmp")
    if temporary.exists() and temporary.is_symlink():
        raise OfflineAIError("temporary catalog output must not be a symlink")
    contract = {"schema": document["schema"], "models": document["models"]}
    try:
        temporary.write_text(json.dumps(contract, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        os.replace(temporary, target)
    except OSError:
        temporary.unlink(missing_ok=True)
        raise


def verify_catalog(catalog: Path, model_root: Path) -> dict[str, Any]:
    if catalog.is_symlink() or not catalog.is_file():
        raise OfflineAIError("catalog must be an existing regular file")
    content = json.loads(catalog.read_text(encoding="utf-8"))
    if not isinstance(content, dict) or content.get("schema") != CATALOG_SCHEMA:
        raise OfflineAIError("unsupported model catalog schema")
    entries = content.get("models")
    if not isinstance(entries, list) or not entries:
        raise OfflineAIError("catalog contains no models")
    verified, rejected = [], []
    for entry in entries:
        model_id = entry.get("id", "<invalid>") if isinstance(entry, dict) else "<invalid>"
        try:
            spec = load_model_spec(catalog, model_root, str(model_id))
            verified.append({"id": spec["id"], "sha256": spec["sha256"], "status": "verified"})
        except (OfflineAIError, OSError, ValueError, TypeError) as error:
            rejected.append({"id": str(model_id), "status": "rejected", "reason": str(error)})
    return {
        "verified_count": len(verified),
        "rejected_count": len(rejected),
        "verified": verified,
        "rejected": rejected,
        "model_loading_performed": False,
        "network_access_performed": False,
    }


def hardware_report() -> dict[str, Any]:
    memory = None
    if hasattr(os, "sysconf"):
        try:
            memory = int(os.sysconf("SC_PHYS_PAGES") * os.sysconf("SC_PAGE_SIZE"))
        except (OSError, ValueError, TypeError):
            pass
    report: dict[str, Any] = {
        "platform": platform.platform(),
        "architecture": platform.machine(),
        "python": platform.python_version(),
        "cpu_count": os.cpu_count() or 1,
        "physical_memory_bytes": memory,
        "runtimes": {
            "llama_cpp_python": importlib.util.find_spec("llama_cpp") is not None,
            "onnxruntime": importlib.util.find_spec("onnxruntime") is not None,
            "faster_whisper": importlib.util.find_spec("faster_whisper") is not None,
        },
        "nvidia_gpus": [],
        "network_access_performed": False,
    }
    nvidia_smi = shutil.which("nvidia-smi")
    if nvidia_smi:
        try:
            result = subprocess.run(
                [nvidia_smi, "--query-gpu=name,memory.total,compute_cap", "--format=csv,noheader"],
                check=True, capture_output=True, text=True, timeout=3, shell=False,
            )
            report["nvidia_gpus"] = [line.strip() for line in result.stdout.splitlines() if line.strip()]
        except (OSError, subprocess.SubprocessError):
            report["nvidia_smi_error"] = "local NVIDIA utility was found but did not return a valid report"
    else:
        report["nvidia_smi_available"] = False
    return report


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Offline DAK model inventory and hardware manager")
    commands = parser.add_subparsers(dest="command", required=True)
    scan = commands.add_parser("scan", help="hash local GGUF files and create a review-only catalog")
    scan.add_argument("--root", type=Path, default=Path.home() / ".local/share/dak/models")
    scan.add_argument("--output", type=Path, default=Path("agent/models/catalog.local.json"))
    scan.add_argument("--context-size", type=int, default=8192)
    scan.add_argument("--max-output-tokens", type=int, default=2048)
    verify = commands.add_parser("verify", help="verify local model hashes and licence acceptance")
    verify.add_argument("--catalog", type=Path, default=Path("agent/models/catalog.local.json"))
    verify.add_argument("--root", type=Path, default=Path.home() / ".local/share/dak/models")
    commands.add_parser("hardware", help="inspect local CPU, RAM and NVIDIA availability")
    args = parser.parse_args(argv)
    try:
        if args.command == "scan":
            document = scan_models(args.root, context_size=args.context_size, max_output_tokens=args.max_output_tokens)
            write_catalog(args.output, document)
            print(json.dumps({**document["inventory"], "catalog": str(args.output)}, ensure_ascii=False, indent=2))
            return 0
        if args.command == "verify":
            result = verify_catalog(args.catalog, args.root)
            print(json.dumps(result, ensure_ascii=False, indent=2))
            return 0 if result["rejected_count"] == 0 else 2
        print(json.dumps(hardware_report(), ensure_ascii=False, indent=2))
        return 0
    except (OfflineAIError, OSError, json.JSONDecodeError) as error:
        parser.exit(2, f"offline-model-manager: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
