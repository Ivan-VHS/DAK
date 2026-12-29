"""OPlague JSON registry, snapshot diff, INF evidence, and dry-run CLI."""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path
from typing import Any

from tools.device_registry import (
    RegistryError, append_snapshot, create_snapshot, load_registry, new_registry,
    save_registry, snapshot_diff,
)
from tools.dry_run import DryRunError, build_dry_run_plan, check_plan_freshness
from tools.inf_catalog import parse_inf_document
from tools.driver_compatibility import rank_inf_candidates
from oplague.driver_operations import (
    DriverOperationError, execute_device_action, execute_driver_plan,
)


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _read_json(path: str) -> Any:
    try:
        return json.loads(Path(path).read_text(encoding="utf-8"), object_pairs_hook=_unique_object)
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ValueError(f"cannot read {path}: {error}") from error


def _emit(value: Any) -> None:
    print(json.dumps(value, ensure_ascii=False, indent=2, sort_keys=True, allow_nan=False))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="oplague", description="OPlague device evidence and managed driver operations")
    commands = parser.add_subparsers(dest="command", required=True)

    registry_parser = commands.add_parser("registry", help="create or validate a versioned JSON registry")
    registry_parser.add_argument("action", choices=("init", "validate"))
    registry_parser.add_argument("path")

    snapshot_parser = commands.add_parser("snapshot", help="create or compare device snapshots")
    snapshot_parser.add_argument("action", choices=("create", "diff"))
    snapshot_parser.add_argument("first", help="registry path for create; before snapshot for diff")
    snapshot_parser.add_argument("second", nargs="?", help="input JSON for create; after snapshot for diff")
    snapshot_parser.add_argument("--label", default="")

    dry_parser = commands.add_parser("dry-run", help="build or validate a non-applying operation plan")
    dry_parser.add_argument("action", choices=("plan", "freshness"))
    dry_parser.add_argument("input", help="plan input JSON or serialized plan JSON")
    dry_parser.add_argument("--current-digest")
    dry_parser.add_argument("--current-device")
    dry_parser.add_argument("--current-revision")
    dry_parser.add_argument("--inf", help="selected INF file; bind its SHA-256 into an install/update plan")

    compatibility_parser = commands.add_parser("compatibility", help="rank package INF ID evidence for one device")
    compatibility_parser.add_argument("device", help="device JSON file")
    compatibility_parser.add_argument("packages", help="package candidate JSON file")

    inf_parser = commands.add_parser("inf", help="extract direct device-ID evidence from an INF")
    inf_parser.add_argument("action", choices=("inspect",))
    inf_parser.add_argument("path")

    driver_parser = commands.add_parser("driver", help="apply a reviewed driver plan or manage one device")
    driver_commands = driver_parser.add_subparsers(dest="driver_action", required=True)
    apply_parser = driver_commands.add_parser("apply", help="apply a signed driver install/update plan")
    apply_parser.add_argument("plan", help="reviewed driver-operation-plan.v1 JSON")
    apply_parser.add_argument("--backup-dir", required=True, help="absolute directory for exported driver packages")
    apply_parser.add_argument("--confirm", required=True, help="exact operator confirmation phrase")
    device_parser = driver_commands.add_parser("device", help="enable, disable, restart or remove one device")
    device_parser.add_argument("operation", choices=("enable", "disable", "restart", "remove"))
    device_parser.add_argument("instance_id", help="exact PnP device instance ID")
    device_parser.add_argument("--confirm", required=True, help="exact operator confirmation phrase")

    args = parser.parse_args(argv)
    try:
        if args.command == "registry":
            if args.action == "init":
                if Path(args.path).exists() or Path(args.path).is_symlink():
                    raise ValueError("registry init refuses to overwrite an existing path")
                registry = new_registry()
                save_registry(args.path, registry)
            else:
                registry = load_registry(args.path)
            _emit({"status": "valid", "schema": registry["schema"], "schema_version": registry["schema_version"],
                   "revision": registry["revision"], "devices": len(registry["devices"]),
                   "packages": len(registry["packages"]), "snapshots": len(registry["snapshots"])})
        elif args.command == "snapshot":
            if args.action == "diff":
                if not args.second:
                    raise ValueError("snapshot diff requires before and after JSON files")
                _emit(snapshot_diff(_read_json(args.first), _read_json(args.second)))
            else:
                if not args.second:
                    raise ValueError("snapshot create requires registry and snapshot-input JSON files")
                registry = load_registry(args.first)
                payload = _read_json(args.second)
                if not isinstance(payload, dict):
                    raise ValueError("snapshot input must be a JSON object")
                snapshot = create_snapshot(payload.get("devices", []), payload.get("packages", []),
                                           payload.get("metrics", {}), args.label or payload.get("label", ""),
                                           payload.get("captured_at"))
                updated = append_snapshot(registry, snapshot)
                save_registry(args.first, updated)
                _emit({"status": "saved", "revision": updated["revision"], "snapshot": snapshot})
        elif args.command == "dry-run":
            payload = _read_json(args.input)
            if not isinstance(payload, dict):
                raise ValueError("dry-run input must be a JSON object")
            if args.action == "plan":
                if args.inf:
                    inf_file = Path(args.inf)
                    if inf_file.is_symlink() or not inf_file.is_file():
                        raise ValueError("--inf must be an existing regular file, not a symbolic link")
                    inf_bytes = inf_file.read_bytes()
                    if inf_bytes.startswith((b"\\xff\\xfe", b"\\xfe\\xff")):
                        inf_text = inf_bytes.decode("utf-16")
                    else:
                        try:
                            inf_text = inf_bytes.decode("utf-8-sig")
                        except UnicodeDecodeError:
                            inf_text = inf_bytes.decode("cp1252", errors="replace")
                    inf_evidence = parse_inf_document(inf_text)
                    match_evidence = payload.get("match")
                    if not isinstance(match_evidence, dict):
                        raise ValueError("plan input must contain match evidence when --inf is supplied")
                    expected_inf_id = match_evidence.get("matched_inf_id")
                    declared_inf_ids = inf_evidence.get("device_ids", [])
                    if not isinstance(expected_inf_id, str) or expected_inf_id.casefold() not in {
                        value.casefold() for value in declared_inf_ids if isinstance(value, str)
                    }:
                        raise ValueError("--inf does not declare the matched INF Hardware ID")
                    payload["inf_sha256"] = hashlib.sha256(inf_bytes).hexdigest()
                plan = build_dry_run_plan(**payload)
                _emit(plan)
                return 2 if plan["status"] == "blocked" else 0
            if not args.current_digest or not args.current_device:
                raise ValueError("dry-run freshness requires --current-digest and --current-device")
            revision: str | int | None = args.current_revision
            if revision is not None and revision.isdecimal():
                revision = int(revision)
            result = check_plan_freshness(payload, current_package_sha256=args.current_digest,
                                          current_device_instance_id=args.current_device,
                                          current_inventory_revision=revision)
            _emit(result)
            return 0 if result["fresh"] else 3
        elif args.command == "compatibility":
            device = _read_json(args.device)
            packages = _read_json(args.packages)
            if not isinstance(device, dict) or not isinstance(packages, list):
                raise ValueError("compatibility input must be a device object and package array")
            _emit({"schema": "oplage.compatibility-ranking.v1",
                   "results": rank_inf_candidates(device, packages)})
        elif args.command == "driver":
            if args.driver_action == "apply":
                payload = _read_json(args.plan)
                if not isinstance(payload, dict):
                    raise ValueError("driver plan must be a JSON object")
                result = execute_driver_plan(
                    payload, backup_dir=args.backup_dir, confirmation=args.confirm
                )
                _emit(result)
                return 0 if result.get("status") == "committed" else 4
            result = execute_device_action(
                args.operation, args.instance_id, confirmation=args.confirm
            )
            _emit(result)
        elif args.command == "inf":
            raw = Path(args.path).read_bytes()
            if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
                content = raw.decode("utf-16")
            else:
                try:
                    content = raw.decode("utf-8-sig")
                except UnicodeDecodeError:
                    content = raw.decode("cp1252", errors="replace")
            _emit(parse_inf_document(content))
        elif args.command == "apply":
            plan = _read_json(args.plan)
            if not isinstance(plan, dict):
                raise ValueError("apply plan must be a JSON object")
            revision: str | int | None = args.current_revision
            if revision is not None and revision.isdecimal():
                revision = int(revision)
            devices = list_pnp_devices()
            result = apply_driver_plan(
                plan,
                package_path=args.package,
                package_root=args.package_root,
                inf_path=args.inf,
                current_devices=devices,
                confirmation=args.confirm,
                current_inventory_revision=revision,
            )
            _emit(result)
            return 0 if result["status"] == "applied" else 4
        return 0
    except (OSError, ValueError, TypeError, RegistryError, DryRunError, DriverOperationError) as error:
        print(f"oplague: error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
