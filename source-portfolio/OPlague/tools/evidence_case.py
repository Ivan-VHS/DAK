#!/usr/bin/env python3
"""Local append-only OPlague evidence cases.

The hash chain detects modification but is not a signature or trusted timestamp.
This module performs no network access, device mutation, package extraction or payload execution.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
import time
from pathlib import Path
from typing import Any

SCHEMA = "oplague.evidence-case.v1"
VERSION = 1
MAX_CASE_BYTES = 16 * 1024 * 1024
MAX_PAYLOAD_BYTES = 1024 * 1024
MAX_ENTRIES = 4096
MAX_DEPTH = 16
MAX_CONTAINER_ITEMS = 10000
_ZERO_HASH = "0" * 64
_TOKEN = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,127}$")


class EvidenceCaseError(ValueError):
    """An evidence case failed schema, bounds or integrity validation."""


def _canonical_bytes(value: Any) -> bytes:
    try:
        return json.dumps(value, ensure_ascii=False, sort_keys=True,
                          separators=(",", ":"), allow_nan=False).encode("utf-8")
    except (TypeError, ValueError, UnicodeEncodeError) as error:
        raise EvidenceCaseError(f"value is not canonical JSON: {error}") from error


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise EvidenceCaseError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _check_json_value(value: Any, depth: int = 0) -> None:
    if depth > MAX_DEPTH:
        raise EvidenceCaseError("payload nesting exceeds the depth limit")
    if value is None or type(value) in (bool, int, str):
        if isinstance(value, str) and len(value.encode("utf-8")) > MAX_PAYLOAD_BYTES:
            raise EvidenceCaseError("payload string exceeds the size limit")
        return
    if type(value) is float:
        if value != value or value in (float("inf"), float("-inf")):
            raise EvidenceCaseError("payload numbers must be finite")
        return
    if isinstance(value, list):
        if len(value) > MAX_CONTAINER_ITEMS:
            raise EvidenceCaseError("payload array exceeds the item limit")
        for item in value:
            _check_json_value(item, depth + 1)
        return
    if isinstance(value, dict):
        if len(value) > MAX_CONTAINER_ITEMS:
            raise EvidenceCaseError("payload object exceeds the item limit")
        for key, item in value.items():
            if not isinstance(key, str) or len(key) > 256:
                raise EvidenceCaseError("payload object keys must be bounded strings")
            _check_json_value(item, depth + 1)
        return
    raise EvidenceCaseError(f"unsupported payload value type: {type(value).__name__}")


def _require_token(value: Any, label: str) -> str:
    if not isinstance(value, str) or not _TOKEN.fullmatch(value):
        raise EvidenceCaseError(f"{label} must be a 1..128 character ASCII token")
    return value


def _entry_hash(entry_without_hash: dict[str, Any]) -> str:
    return hashlib.sha256(_canonical_bytes(entry_without_hash)).hexdigest()


def new_case(case_id: str, created_at_utc: int | None = None) -> dict[str, Any]:
    case_id = _require_token(case_id, "case_id")
    created_at = int(time.time()) if created_at_utc is None else created_at_utc
    if type(created_at) is not int or created_at < 0:
        raise EvidenceCaseError("created_at_utc must be a non-negative integer")
    return {"schema": SCHEMA, "version": VERSION, "case_id": case_id,
            "created_at_utc": created_at, "entries": []}


def verify_case(case: Any) -> dict[str, Any]:
    if not isinstance(case, dict):
        raise EvidenceCaseError("case root must be an object")
    if set(case) != {"schema", "version", "case_id", "created_at_utc", "entries"}:
        raise EvidenceCaseError("case fields do not match the v1 schema")
    if case["schema"] != SCHEMA or type(case["version"]) is not int or case["version"] != VERSION:
        raise EvidenceCaseError("unsupported evidence case schema or version")
    _require_token(case["case_id"], "case_id")
    if type(case["created_at_utc"]) is not int or case["created_at_utc"] < 0:
        raise EvidenceCaseError("created_at_utc must be a non-negative integer")
    entries = case["entries"]
    if not isinstance(entries, list) or len(entries) > MAX_ENTRIES:
        raise EvidenceCaseError("entries must be an array within the configured limit")

    previous_hash = _ZERO_HASH
    previous_time = case["created_at_utc"]
    expected_fields = {"sequence", "captured_at_utc", "kind", "source", "payload",
                       "payload_sha256", "previous_entry_sha256", "entry_sha256"}
    for index, entry in enumerate(entries):
        if not isinstance(entry, dict) or set(entry) != expected_fields:
            raise EvidenceCaseError(f"entry {index} does not match the v1 entry schema")
        if type(entry["sequence"]) is not int or entry["sequence"] != index + 1:
            raise EvidenceCaseError(f"entry {index} has a non-contiguous sequence")
        captured = entry["captured_at_utc"]
        if type(captured) is not int or captured < previous_time:
            raise EvidenceCaseError(f"entry {index} has a regressing timestamp")
        _require_token(entry["kind"], f"entry {index} kind")
        _require_token(entry["source"], f"entry {index} source")
        payload = entry["payload"]
        if not isinstance(payload, dict):
            raise EvidenceCaseError(f"entry {index} payload must be an object")
        _check_json_value(payload)
        payload_bytes = _canonical_bytes(payload)
        if len(payload_bytes) > MAX_PAYLOAD_BYTES:
            raise EvidenceCaseError(f"entry {index} payload exceeds the 1 MiB limit")
        payload_hash = hashlib.sha256(payload_bytes).hexdigest()
        if entry["payload_sha256"] != payload_hash:
            raise EvidenceCaseError(f"entry {index} payload digest mismatch")
        if entry["previous_entry_sha256"] != previous_hash:
            raise EvidenceCaseError(f"entry {index} previous hash mismatch")
        unsigned = {key: value for key, value in entry.items() if key != "entry_sha256"}
        calculated = _entry_hash(unsigned)
        if entry["entry_sha256"] != calculated:
            raise EvidenceCaseError(f"entry {index} hash-chain mismatch")
        previous_hash = calculated
        previous_time = captured

    if len(_canonical_bytes(case)) > MAX_CASE_BYTES:
        raise EvidenceCaseError("case exceeds the 16 MiB limit")
    return {"valid": True, "case_id": case["case_id"],
            "entry_count": len(entries), "head_sha256": previous_hash}


def append_evidence(case: dict[str, Any], kind: str, source: str,
                    payload: dict[str, Any], captured_at_utc: int | None = None) -> dict[str, Any]:
    verify_case(case)
    kind = _require_token(kind, "kind")
    source = _require_token(source, "source")
    if not isinstance(payload, dict):
        raise EvidenceCaseError("payload must be an object")
    _check_json_value(payload)
    payload_bytes = _canonical_bytes(payload)
    if len(payload_bytes) > MAX_PAYLOAD_BYTES:
        raise EvidenceCaseError("payload exceeds the 1 MiB limit")
    timestamp = int(time.time()) if captured_at_utc is None else captured_at_utc
    if type(timestamp) is not int or timestamp < case["created_at_utc"]:
        raise EvidenceCaseError("captured_at_utc must be a non-negative integer after case creation")
    entries = case["entries"]
    if entries and timestamp < entries[-1]["captured_at_utc"]:
        raise EvidenceCaseError("captured_at_utc must not regress")
    if len(entries) >= MAX_ENTRIES:
        raise EvidenceCaseError("case entry limit reached")
    previous_hash = entries[-1]["entry_sha256"] if entries else _ZERO_HASH
    unsigned = {
        "sequence": len(entries) + 1,
        "captured_at_utc": timestamp,
        "kind": kind,
        "source": source,
        "payload": payload,
        "payload_sha256": hashlib.sha256(payload_bytes).hexdigest(),
        "previous_entry_sha256": previous_hash,
    }
    entry = dict(unsigned)
    entry["entry_sha256"] = _entry_hash(unsigned)
    updated = dict(case)
    updated["entries"] = [*entries, entry]
    verify_case(updated)
    return updated


def load_case(path: str | Path) -> dict[str, Any]:
    source = Path(path)
    try:
        if source.stat().st_size > MAX_CASE_BYTES:
            raise EvidenceCaseError("case file exceeds the 16 MiB limit")
        raw = source.read_bytes()
        case = json.loads(raw.decode("utf-8"), object_pairs_hook=_unique_object,
                          parse_constant=lambda value: (_ for _ in ()).throw(
                              EvidenceCaseError(f"invalid numeric constant: {value}")))
    except EvidenceCaseError:
        raise
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
        raise EvidenceCaseError(f"cannot read evidence case: {error}") from error
    verify_case(case)
    return case


def save_case(path: str | Path, case: dict[str, Any], *, overwrite: bool = False) -> None:
    verify_case(case)
    destination = Path(path)
    raw = (json.dumps(case, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False) + "\n").encode("utf-8")
    if len(raw) > MAX_CASE_BYTES:
        raise EvidenceCaseError("case file exceeds the 16 MiB limit")
    try:
        if overwrite:
            temporary = destination.with_name(destination.name + f".{os.getpid()}.tmp")
            with temporary.open("xb") as stream:
                stream.write(raw)
                stream.flush()
                os.fsync(stream.fileno())
            os.replace(temporary, destination)
        else:
            with destination.open("xb") as stream:
                stream.write(raw)
                stream.flush()
                os.fsync(stream.fileno())
    except FileExistsError as error:
        raise EvidenceCaseError("output already exists; choose another path or pass --overwrite") from error
    except OSError as error:
        raise EvidenceCaseError(f"cannot write evidence case: {error}") from error


def _load_payload(path: str) -> dict[str, Any]:
    try:
        raw = Path(path).read_bytes()
        if len(raw) > MAX_PAYLOAD_BYTES:
            raise EvidenceCaseError("payload file exceeds the 1 MiB limit")
        value = json.loads(raw.decode("utf-8"), object_pairs_hook=_unique_object)
    except EvidenceCaseError:
        raise
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
        raise EvidenceCaseError(f"cannot read payload JSON: {error}") from error
    if not isinstance(value, dict):
        raise EvidenceCaseError("payload JSON root must be an object")
    _check_json_value(value)
    return value


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Create, append and verify local OPlague evidence cases.")
    commands = parser.add_subparsers(dest="command", required=True)
    create = commands.add_parser("create", help="create a new evidence case")
    create.add_argument("--case-id", required=True)
    create.add_argument("--output", required=True)
    create.add_argument("--created-at", type=int)
    append = commands.add_parser("append", help="append one source-attributed evidence object")
    append.add_argument("--input", required=True)
    append.add_argument("--output", required=True)
    append.add_argument("--kind", required=True)
    append.add_argument("--source", required=True)
    append.add_argument("--payload", required=True)
    append.add_argument("--captured-at", type=int)
    append.add_argument("--overwrite", action="store_true")
    verify = commands.add_parser("verify", help="verify the complete evidence hash chain")
    verify.add_argument("--input", required=True)
    args = parser.parse_args(argv)
    try:
        if args.command == "create":
            case = new_case(args.case_id, args.created_at)
            save_case(args.output, case)
            result = verify_case(case)
        elif args.command == "append":
            case = load_case(args.input)
            updated = append_evidence(case, args.kind, args.source,
                                      _load_payload(args.payload), args.captured_at)
            save_case(args.output, updated, overwrite=args.overwrite)
            result = verify_case(updated)
        else:
            result = verify_case(load_case(args.input))
        print(json.dumps(result, sort_keys=True))
        return 0
    except EvidenceCaseError as error:
        print(f"evidence-case: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
