#!/usr/bin/env python3
"""Redact secrets before logging and suppress raw process-dump payloads.

The text redactor is defence in depth, not a proof that arbitrary text is safe.
Process environments are handled separately: names may be listed, values never
leave this module. Raw process dumps are never emitted by this tool.
"""
from __future__ import annotations

import argparse
import errno
import json
import os
import re
import sys
from typing import Iterable

_MAX_ENV_BYTES = 1024 * 1024
_SAFE_NAME = re.compile(r"^[A-Za-z_][A-Za-z0-9_]{0,127}$")

_PEM_PRIVATE_KEY = re.compile(
    r"-----BEGIN [A-Z0-9 ]*PRIVATE KEY-----.*?"
    r"-----END [A-Z0-9 ]*PRIVATE KEY-----",
    re.DOTALL,
)
_BEARER = re.compile(r"(?i)\b(Bearer|Basic)\s+[A-Za-z0-9._~+/=-]{8,}")
_ASSIGNMENT = re.compile(
    r"(?i)(\b(?:password|passwd|pwd|passphrase|secret|token|access[_-]?token|"
    r"refresh[_-]?token|api[_-]?key|client[_-]?secret|private[_-]?key|"
    r"authorization|credential|cookie)\b\s*[:=]\s*)"
    r'("[^"\r\n]*"|\'[^\'\r\n]*\'|[^\s,;]+)'
)
_JWT = re.compile(
    r"\beyJ[A-Za-z0-9_-]{5,}\.[A-Za-z0-9_-]{5,}\.[A-Za-z0-9_-]{5,}\b"
)
_GITHUB_TOKEN = re.compile(r"\b(?:gh[pousr]_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,})\b")
_AWS_ACCESS_ID = re.compile(r"\b(?:AKIA|ASIA)[A-Z0-9]{16}\b")
_SLACK_TOKEN = re.compile(r"\bxox[baprs]-[A-Za-z0-9-]{10,}\b")
_URL_SECRET = re.compile(r"(?i)([?&](?:token|key|password|secret|access_token)=)[^&\s]+")


def redact_text(value: str) -> str:
    """Apply deterministic patterns to ordinary text; never use for raw dumps."""
    if not isinstance(value, str):
        raise TypeError("value must be text")
    value = _PEM_PRIVATE_KEY.sub("[PRIVATE KEY REDACTED]", value)
    value = _BEARER.sub(lambda match: match.group(1) + " [REDACTED]", value)
    value = _ASSIGNMENT.sub(lambda match: match.group(1) + "[REDACTED]", value)
    value = _JWT.sub("[JWT REDACTED]", value)
    value = _GITHUB_TOKEN.sub("[GITHUB TOKEN REDACTED]", value)
    value = _AWS_ACCESS_ID.sub("[AWS ACCESS KEY REDACTED]", value)
    value = _SLACK_TOKEN.sub("[SLACK TOKEN REDACTED]", value)
    value = _URL_SECRET.sub(lambda match: match.group(1) + "[REDACTED]", value)
    return value


def _safe_error(exc: OSError) -> str:
    if exc.errno in (errno.EACCES, errno.EPERM):
        return "permission-denied"
    if exc.errno in (errno.ENOENT, errno.ESRCH):
        return "process-not-found"
    return "proc-unavailable"


def read_process_environment_names(pid: int) -> tuple[str, list[str]]:
    """Read /proc only when the OS permits it; return names, never values."""
    if pid <= 0:
        return "invalid-pid", []

    proc_dir = f"/proc/{pid}"
    try:
        process_stat = os.stat(proc_dir, follow_symlinks=False)
        if os.geteuid() != 0 and process_stat.st_uid != os.geteuid():
            return "permission-denied", []
        flags = os.O_RDONLY | getattr(os, "O_CLOEXEC", 0)
        fd = os.open(os.path.join(proc_dir, "environ"), flags)
        try:
            chunks: list[bytes] = []
            remaining = _MAX_ENV_BYTES + 1
            while remaining > 0:
                chunk = os.read(fd, min(65536, remaining))
                if not chunk:
                    break
                chunks.append(chunk)
                remaining -= len(chunk)
            data = b"".join(chunks)
        finally:
            os.close(fd)
    except OSError as exc:
        return _safe_error(exc), []

    if len(data) > _MAX_ENV_BYTES:
        return "environment-too-large", []

    names: set[str] = set()
    for item in data.split(b"\0"):
        if not item:
            continue
        raw_name, separator, _raw_value = item.partition(b"=")
        if not separator:
            continue
        try:
            name = raw_name.decode("ascii")
        except UnicodeDecodeError:
            continue
        if _SAFE_NAME.fullmatch(name):
            names.add(name)

    return "ok", sorted(names)


def format_process_environment(pid: int) -> dict[str, object]:
    status, names = read_process_environment_names(pid)
    return {
        "pid": pid,
        "status": status,
        "variables": [{"name": name, "value": "[REDACTED]"} for name in names],
        "values_exported": False,
    }


def process_dump_suppression_record(pid: int | None = None) -> dict[str, object]:
    """A raw dump is a secret-bearing payload; report metadata, not its bytes."""
    return {
        "event": "process_dump_suppressed",
        "pid": pid,
        "payload": "[NOT EXPORTED]",
        "reason": "raw process memory is not safe for ordinary logs",
    }


def _read_bounded(stream, limit: int) -> str | None:
    raw = stream.read(limit + 1)
    if len(raw) > limit:
        return None
    if isinstance(raw, bytes):
        return raw.decode("utf-8", errors="replace")
    return raw


def main(argv: Iterable[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="mode", required=True)

    commands.add_parser("redact-stdin", help="redact recognised secrets in bounded text input")
    env_parser = commands.add_parser("process-environ", help="list environment names, never values")
    env_parser.add_argument("--pid", type=int, required=True)
    dump_parser = commands.add_parser("process-dump", help="emit suppression metadata; never dump memory")
    dump_parser.add_argument("--pid", type=int)

    args = parser.parse_args(argv)
    if args.mode == "redact-stdin":
        text = _read_bounded(sys.stdin, 2 * 1024 * 1024)
        if text is None:
            sys.stdout.write("[DAK] input exceeded 2 MiB; payload suppressed\n")
            return 2
        sys.stdout.write(redact_text(text))
        return 0

    if args.mode == "process-environ":
        record = format_process_environment(args.pid)
        sys.stdout.write(json.dumps(record, ensure_ascii=True, sort_keys=True) + "\n")
        return 0 if record["status"] == "ok" else 1

    record = process_dump_suppression_record(args.pid)
    sys.stdout.write(json.dumps(record, ensure_ascii=True, sort_keys=True) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
