#!/usr/bin/env python3
"""A private, append-only practice journal for the Kungen handbook."""

from __future__ import annotations

import argparse
from collections import Counter
from datetime import date, datetime, timezone
import errno
import json
import os
from pathlib import Path
import stat
import sys
import uuid
from typing import Any

FOCUS_AREAS = ("kihon", "kata", "bunkai", "kumite", "footwork", "mobility", "conditioning", "reflection", "other")
MODES = ("solo", "supervised")
MAX_SESSION_MINUTES = 360
MAX_NOTES_CHARS = 2000
MAX_STORE_BYTES = 16 * 1024 * 1024


def default_store_path() -> Path:
    if os.name == "nt":
        root = Path(os.environ.get("LOCALAPPDATA", Path.home() / "AppData" / "Local"))
    else:
        root = Path(os.environ.get("XDG_DATA_HOME", Path.home() / ".local" / "share"))
    return root / "kungen" / "practice.jsonl"


def _validate_session(*, duration_minutes: int, focus: str, notes: str,
                      session_date: str | None, mode: str) -> str:
    if isinstance(duration_minutes, bool) or not isinstance(duration_minutes, int):
        raise ValueError("duration_minutes must be an integer")
    if not 1 <= duration_minutes <= MAX_SESSION_MINUTES:
        raise ValueError(f"duration_minutes must be between 1 and {MAX_SESSION_MINUTES}")
    if focus not in FOCUS_AREAS:
        raise ValueError(f"focus must be one of: {', '.join(FOCUS_AREAS)}")
    if mode not in MODES:
        raise ValueError(f"mode must be one of: {', '.join(MODES)}")
    if not isinstance(notes, str) or len(notes) > MAX_NOTES_CHARS:
        raise ValueError(f"notes must be text of at most {MAX_NOTES_CHARS} characters")
    selected_date = session_date or date.today().isoformat()
    try:
        date.fromisoformat(selected_date)
    except (TypeError, ValueError) as error:
        raise ValueError("session_date must use YYYY-MM-DD") from error
    return selected_date


def append_session(
    store: str | Path,
    *,
    duration_minutes: int,
    focus: str,
    notes: str = "",
    session_date: str | None = None,
    mode: str = "solo",
) -> dict[str, Any]:
    """Validate and durably append one JSONL session without rewriting history."""
    day = _validate_session(
        duration_minutes=duration_minutes, focus=focus, notes=notes,
        session_date=session_date, mode=mode,
    )
    path = Path(store).expanduser()
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_symlink():
        raise ValueError("practice store must not be a symbolic link")

    record: dict[str, Any] = {
        "schema": "kungen.practice-session.v1",
        "id": uuid.uuid4().hex,
        "date": day,
        "recorded_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "duration_minutes": duration_minutes,
        "focus": focus,
        "mode": mode,
        "notes": notes,
    }
    payload = (json.dumps(record, ensure_ascii=False, sort_keys=True) + "\n").encode("utf-8")
    if len(payload) > 8192:
        raise ValueError("serialized practice record exceeds the 8 KiB limit")

    flags = os.O_WRONLY | os.O_CREAT | os.O_APPEND
    if hasattr(os, "O_NOFOLLOW"):
        flags |= os.O_NOFOLLOW
    descriptor = os.open(path, flags, 0o600)
    try:
        info = os.fstat(descriptor)
        if not stat.S_ISREG(info.st_mode):
            raise ValueError("practice store must be a regular file")
        if info.st_size + len(payload) > MAX_STORE_BYTES:
            raise ValueError("practice store exceeds the 16 MiB limit; archive it before continuing")
        if hasattr(os, "fchmod"):
            os.fchmod(descriptor, 0o600)
        view = memoryview(payload)
        while view:
            written = os.write(descriptor, view)
            if written <= 0:
                raise OSError("could not append practice record")
            view = view[written:]
        os.fsync(descriptor)
    finally:
        os.close(descriptor)
    return record


def _read_store_bytes(path: Path) -> bytes | None:
    """Read a bounded regular file through one checked descriptor.

    The pre-open lstat and post-open fstat identity comparison close the
    symlink/replacement window on platforms without O_NOFOLLOW. On POSIX,
    O_NOFOLLOW additionally makes the open itself reject a final-component
    symlink. The descriptor pins the file object while bytes are read.
    """
    try:
        before = path.lstat()
    except FileNotFoundError:
        return None
    if stat.S_ISLNK(before.st_mode):
        raise ValueError("practice store must not be a symbolic link")

    flags = os.O_RDONLY
    if hasattr(os, "O_NOFOLLOW"):
        flags |= os.O_NOFOLLOW
    if hasattr(os, "O_BINARY"):
        flags |= os.O_BINARY
    try:
        descriptor = os.open(path, flags)
    except OSError as error:
        no_follow_error = getattr(errno, "ELOOP", None)
        if no_follow_error is not None and error.errno == no_follow_error:
            raise ValueError("practice store must not be a symbolic link") from error
        raise

    try:
        opened = os.fstat(descriptor)
        if not stat.S_ISREG(opened.st_mode):
            raise ValueError("practice store must be a regular file")
        if (opened.st_dev, opened.st_ino) != (before.st_dev, before.st_ino):
            raise ValueError("practice store changed while it was being opened")
        if opened.st_size > MAX_STORE_BYTES:
            raise ValueError("practice store exceeds the 16 MiB read limit")

        chunks: list[bytes] = []
        total = 0
        while total <= MAX_STORE_BYTES:
            chunk = os.read(descriptor, min(64 * 1024, MAX_STORE_BYTES + 1 - total))
            if not chunk:
                break
            chunks.append(chunk)
            total += len(chunk)
        if total > MAX_STORE_BYTES:
            raise ValueError("practice store exceeds the 16 MiB read limit")
        return b"".join(chunks)
    finally:
        os.close(descriptor)


def load_sessions(store: str | Path) -> list[dict[str, Any]]:
    """Load and validate every line; malformed history is never silently skipped."""
    path = Path(store).expanduser()
    payload = _read_store_bytes(path)
    if payload is None:
        return []
    try:
        text = payload.decode("utf-8")
    except UnicodeDecodeError as error:
        raise ValueError("practice store is not valid UTF-8") from error

    sessions: list[dict[str, Any]] = []
    seen_ids: set[str] = set()
    for number, line in enumerate(text.splitlines(), start=1):
        if not line.strip():
            continue
        try:
            item = json.loads(line)
        except json.JSONDecodeError as error:
            raise ValueError(f"invalid JSON in practice store line {number}: {error}") from error
        if not isinstance(item, dict) or item.get("schema") != "kungen.practice-session.v1":
            raise ValueError(f"unsupported practice record in line {number}")

        expected_fields = {
            "schema", "id", "date", "recorded_at", "duration_minutes",
            "focus", "mode", "notes",
        }
        if set(item) != expected_fields:
            raise ValueError(f"practice record fields do not match schema v1 in line {number}")

        session_date = item.get("date")
        if not isinstance(session_date, str) or not session_date:
            raise ValueError(f"missing session date in practice store line {number}")
        _validate_session(
            duration_minutes=item.get("duration_minutes"),
            focus=item.get("focus"),
            notes=item.get("notes"),
            session_date=session_date,
            mode=item.get("mode"),
        )

        record_id = item.get("id")
        try:
            normalized_id = uuid.UUID(hex=record_id).hex if isinstance(record_id, str) else ""
        except (ValueError, AttributeError):
            normalized_id = ""
        if not normalized_id or normalized_id != record_id:
            raise ValueError(f"invalid record id in practice store line {number}")
        if record_id in seen_ids:
            raise ValueError(f"duplicate record id in practice store line {number}")
        seen_ids.add(record_id)

        recorded_at = item.get("recorded_at")
        try:
            timestamp = datetime.fromisoformat(recorded_at) if isinstance(recorded_at, str) else None
        except ValueError as error:
            raise ValueError(f"invalid recorded_at timestamp in practice store line {number}") from error
        if timestamp is None or timestamp.tzinfo is None or timestamp.utcoffset() is None:
            raise ValueError(f"recorded_at must include a timezone in practice store line {number}")
        sessions.append(item)
    return sessions


def summarize_sessions(sessions: list[dict[str, Any]]) -> dict[str, Any]:
    """Return deterministic totals by focus area; no performance score is inferred."""
    focus_counts: Counter[str] = Counter()
    focus_minutes: Counter[str] = Counter()
    for item in sessions:
        focus_counts[item["focus"]] += 1
        focus_minutes[item["focus"]] += item["duration_minutes"]
    return {
        "session_count": len(sessions),
        "total_minutes": sum(item["duration_minutes"] for item in sessions),
        "sessions_by_focus": dict(sorted(focus_counts.items())),
        "minutes_by_focus": dict(sorted(focus_minutes.items())),
        "interpretation": "recorded practice time only; not a rank, grade, or instructor assessment",
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Kungen private practice journal")
    commands = parser.add_subparsers(dest="command", required=True)

    def add_store(command: argparse.ArgumentParser) -> None:
        command.add_argument("--store", type=Path, default=default_store_path(),
                             help="JSONL store path (default: user data directory)")

    record = commands.add_parser("record", help="append a practice session")
    add_store(record)
    record.add_argument("--minutes", type=int, required=True)
    record.add_argument("--focus", choices=FOCUS_AREAS, required=True)
    record.add_argument("--mode", choices=MODES, default="solo")
    record.add_argument("--date", dest="session_date")
    record.add_argument("--notes", default="")

    listing = commands.add_parser("list", help="show recent practice sessions")
    add_store(listing)
    listing.add_argument("--limit", type=int, default=20)

    summary = commands.add_parser("summary", help="summarize recorded practice time")
    add_store(summary)

    args = parser.parse_args(argv)
    try:
        if args.command == "record":
            item = append_session(
                args.store, duration_minutes=args.minutes, focus=args.focus,
                notes=args.notes, session_date=args.session_date, mode=args.mode,
            )
            print(json.dumps({"recorded": True, "session": item, "store": str(args.store)},
                             ensure_ascii=False, indent=2))
            return 0
        sessions = load_sessions(args.store)
        if args.command == "list":
            if args.limit < 1 or args.limit > 500:
                raise ValueError("limit must be between 1 and 500")
            print(json.dumps(sessions[-args.limit:][::-1], ensure_ascii=False, indent=2))
        else:
            print(json.dumps(summarize_sessions(sessions), ensure_ascii=False, indent=2))
        return 0
    except (OSError, UnicodeError, ValueError) as error:
        print(f"kungen practice: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
