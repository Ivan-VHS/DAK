"""DAK-KV: bounded RESP2 key/value service with WAL and atomic snapshots.

This is a host user-space service. It does not claim kernel IPC, replication,
TLS, sharding or Redis command-complete compatibility.
"""
from __future__ import annotations

import base64
import copy
import hmac
import ipaddress
import json
import os
import random
import socketserver
import struct
import tempfile
import threading
import time
import zlib
from collections import deque
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .common import ServiceError, canonical_json, utc_now

VERSION = "1.0.0"
MAX_BULK_BYTES = 16 * 1024 * 1024
MAX_ARRAY_ITEMS = 4096
MAX_LINE_BYTES = 65536
MAX_REPLY_BYTES = 32 * 1024 * 1024
EXPIRY_SAMPLE_SIZE = 20


@dataclass
class Entry:
    kind: str
    data: Any
    expires_at_ms: int | None = None
    last_access_ms: int = 0
    frequency: int = 0


def parse_size(value: str) -> int:
    """Parse an explicit memory budget such as 256MiB or 1GiB."""
    text = value.strip().upper()
    units = {"B": 1, "K": 1024, "KB": 1024, "KIB": 1024,
             "M": 1024**2, "MB": 1024**2, "MIB": 1024**2,
             "G": 1024**3, "GB": 1024**3, "GIB": 1024**3}
    number = text
    multiplier = 1
    for suffix in sorted(units, key=len, reverse=True):
        if text.endswith(suffix):
            number = text[:-len(suffix)].strip()
            multiplier = units[suffix]
            break
    try:
        result = int(number) * multiplier
    except ValueError as error:
        raise ServiceError(f"invalid memory size: {value}") from error
    if result < 0:
        raise ServiceError("memory size cannot be negative")
    return result


def _b64(value: bytes) -> str:
    return base64.b64encode(value).decode("ascii")


def _unb64(value: str) -> bytes:
    return base64.b64decode(value.encode("ascii"), validate=True)


def _encode_entry(entry: Entry) -> dict[str, Any]:
    if entry.kind == "string":
        value: Any = _b64(entry.data)
    elif entry.kind == "hash":
        value = [[_b64(k), _b64(v)] for k, v in sorted(entry.data.items())]
    elif entry.kind == "list":
        value = [_b64(item) for item in entry.data]
    elif entry.kind == "set":
        value = [_b64(item) for item in sorted(entry.data)]
    elif entry.kind == "zset":
        value = [[_b64(member), score] for member, score in sorted(entry.data.items())]
    else:
        raise ServiceError(f"unsupported stored type: {entry.kind}")
    return {
        "kind": entry.kind,
        "value": value,
        "expires_at_ms": entry.expires_at_ms,
        "last_access_ms": entry.last_access_ms,
        "frequency": entry.frequency,
    }


def _decode_entry(record: dict[str, Any]) -> Entry:
    kind = record["kind"]
    value = record["value"]
    if kind == "string":
        data: Any = _unb64(value)
    elif kind == "hash":
        data = {_unb64(k): _unb64(v) for k, v in value}
    elif kind == "list":
        data = deque(_unb64(item) for item in value)
    elif kind == "set":
        data = {_unb64(item) for item in value}
    elif kind == "zset":
        data = {_unb64(member): float(score) for member, score in value}
    else:
        raise ServiceError(f"unknown persisted value type: {kind}")
    expires = record.get("expires_at_ms")
    return Entry(
        kind=kind,
        data=data,
        expires_at_ms=int(expires) if expires is not None else None,
        last_access_ms=int(record.get("last_access_ms", 0)),
        frequency=max(0, int(record.get("frequency", 0))),
    )


def _atomic_write(path: Path, payload: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="wb", prefix=f".{path.name}.", suffix=".tmp",
            dir=path.parent, delete=False
        ) as stream:
            temporary = Path(stream.name)
            stream.write(payload)
            stream.flush()
            os.fsync(stream.fileno())
        os.chmod(temporary, 0o600)
        os.replace(temporary, path)
        temporary = None
        try:
            directory_fd = os.open(path.parent, os.O_RDONLY)
        except OSError:
            return
        try:
            os.fsync(directory_fd)
        finally:
            os.close(directory_fd)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


class KeyValueStore:
    """Thread-safe in-memory store; mutations are WAL-committed before publish."""

    POLICIES = {
        "noeviction", "allkeys-lru", "volatile-lru", "allkeys-lfu", "volatile-lfu",
        "volatile-ttl", "allkeys-random", "volatile-random",
    }

    def __init__(
        self,
        state_directory: Path,
        *,
        maxmemory: int = 256 * 1024 * 1024,
        eviction_policy: str = "noeviction",
        durability: str = "everysec",
    ) -> None:
        if maxmemory < 0:
            raise ServiceError("maxmemory cannot be negative")
        if eviction_policy not in self.POLICIES:
            raise ServiceError(f"unsupported eviction policy: {eviction_policy}")
        if durability not in {"always", "everysec", "no"}:
            raise ServiceError("durability must be always, everysec or no")
        self.state_directory = state_directory.expanduser()
        self.state_directory.mkdir(parents=True, exist_ok=True, mode=0o700)
        self.wal_path = self.state_directory / "dak-kv.wal"
        self.snapshot_path = self.state_directory / "dak-kv.snapshot.json"
        self.maxmemory = maxmemory
        self.eviction_policy = eviction_policy
        self.durability = durability
        self._lock = threading.RLock()
        self._data: dict[bytes, Entry] = {}
        self._key_index: list[bytes] = []
        self._key_positions: dict[bytes, int] = {}
        self._ttl_index: list[bytes] = []
        self._ttl_positions: dict[bytes, int] = {}
        self._used_memory = 0
        self._sequence = 0
        self._commands = 0
        self._expired_keys = 0
        self._evicted_keys = 0
        self._started_at = time.time()
        self._last_save_error: str | None = None
        self._save_thread: threading.Thread | None = None
        self._last_recovery_truncated = False
        self._load_snapshot()
        self._replay_wal()

    @staticmethod
    def _entry_size(key: bytes, entry: Entry | None) -> int:
        if entry is None:
            return 0
        size = 96 + len(key)
        if entry.kind == "string":
            return size + len(entry.data)
        if entry.kind == "hash":
            return size + sum(48 + len(k) + len(v) for k, v in entry.data.items())
        if entry.kind == "list":
            return size + sum(32 + len(item) for item in entry.data)
        if entry.kind == "set":
            return size + sum(40 + len(item) for item in entry.data)
        if entry.kind == "zset":
            return size + sum(64 + len(member) for member in entry.data)
        return size

    @staticmethod
    def _index_add(index: list[bytes], positions: dict[bytes, int], key: bytes) -> None:
        if key not in positions:
            positions[key] = len(index)
            index.append(key)

    @staticmethod
    def _index_remove(index: list[bytes], positions: dict[bytes, int], key: bytes) -> None:
        position = positions.pop(key, None)
        if position is None:
            return
        last = index.pop()
        if position < len(index):
            index[position] = last
            positions[last] = position

    def _apply_locked(self, key: bytes, entry: Entry | None) -> None:
        old = self._data.get(key)
        self._used_memory -= self._entry_size(key, old)
        if old is not None and old.expires_at_ms is not None:
            self._index_remove(self._ttl_index, self._ttl_positions, key)
        if entry is None:
            self._data.pop(key, None)
            self._index_remove(self._key_index, self._key_positions, key)
        else:
            self._index_add(self._key_index, self._key_positions, key)
            self._data[key] = entry
            if entry.expires_at_ms is not None:
                self._index_add(self._ttl_index, self._ttl_positions, key)
            self._used_memory += self._entry_size(key, entry)

    def _append_wal_locked(self, updates: dict[bytes, Entry | None]) -> None:
        if not updates:
            return
        records: list[bytes] = []
        next_sequence = self._sequence
        for key, entry in updates.items():
            next_sequence += 1
            record = {
                "seq": next_sequence,
                "key": _b64(key),
                "entry": _encode_entry(entry) if entry is not None else None,
            }
            payload = canonical_json(record)
            frame = struct.pack(">I", len(payload)) + payload + struct.pack(">I", zlib.crc32(payload))
            records.append(frame)

        self.wal_path.parent.mkdir(parents=True, exist_ok=True)
        original_size = self.wal_path.stat().st_size if self.wal_path.exists() else 0
        try:
            with self.wal_path.open("ab") as stream:
                for frame in records:
                    stream.write(frame)
                stream.flush()
                if self.durability == "always":
                    os.fsync(stream.fileno())
                os.chmod(self.wal_path, 0o600)
        except OSError as error:
            try:
                with self.wal_path.open("r+b") as stream:
                    stream.truncate(original_size)
                    stream.flush()
                    os.fsync(stream.fileno())
            except OSError:
                pass
            raise ServiceError(f"WAL write failed: {error}") from error

        for key, entry in updates.items():
            self._apply_locked(key, entry)
        self._sequence = next_sequence

    def _commit_locked(self, requested: dict[bytes, Entry | None]) -> None:
        updates = dict(requested)
        projected = self._used_memory
        for key, entry in updates.items():
            projected += self._entry_size(key, entry) - self._entry_size(key, self._data.get(key))

        evicted = 0
        while self.maxmemory and projected > self.maxmemory:
            victim = self._choose_victim_locked(set(updates))
            if victim is None:
                raise ServiceError("OOM command not allowed when used memory exceeds maxmemory")
            previous = self._data[victim]
            updates[victim] = None
            projected -= self._entry_size(victim, previous)
            evicted += 1

        self._append_wal_locked(updates)
        self._evicted_keys += evicted

    def _choose_victim_locked(self, protected: set[bytes]) -> bytes | None:
        policy = self.eviction_policy
        if policy == "noeviction":
            return None
        index = self._ttl_index if policy.startswith("volatile-") else self._key_index
        if not index:
            return None
        sample: list[tuple[bytes, Entry]] = []
        wanted = min(8, len(index))
        attempts = 0
        maximum_attempts = min(max(wanted * 8, 16), 64)
        while len(sample) < wanted and attempts < maximum_attempts:
            key = index[random.randrange(len(index))]
            attempts += 1
            if key in protected or any(existing == key for existing, _ in sample):
                continue
            entry = self._data.get(key)
            if entry is not None:
                sample.append((key, entry))
        if not sample and len(index) <= 128:
            sample = [
                (key, self._data[key]) for key in index
                if key not in protected and key in self._data
            ]
        if not sample:
            return None
        if policy.endswith("-lru"):
            return min(sample, key=lambda item: item[1].last_access_ms)[0]
        if policy.endswith("-lfu"):
            return min(sample, key=lambda item: item[1].frequency)[0]
        if policy == "volatile-ttl":
            return min(sample, key=lambda item: item[1].expires_at_ms or 0)[0]
        return random.choice(sample)[0]

    def _load_snapshot(self) -> None:
        if not self.snapshot_path.exists():
            return
        try:
            document = json.loads(self.snapshot_path.read_text(encoding="utf-8"))
            body = document["body"]
            expected = int(document["crc32"])
            actual = zlib.crc32(canonical_json(body))
            if expected != actual or body.get("version") != 1:
                raise ValueError("snapshot checksum or version mismatch")
            for record in body["entries"]:
                key = _unb64(record["key"])
                entry = _decode_entry(record["entry"])
                self._apply_locked(key, entry)
            self._sequence = int(body["sequence"])
        except (OSError, ValueError, KeyError, TypeError, json.JSONDecodeError, ServiceError) as error:
            raise ServiceError(f"cannot recover DAK-KV snapshot: {error}") from error

    def _replay_wal(self) -> None:
        if not self.wal_path.exists():
            return
        last_good = 0
        expected_sequence = self._sequence + 1
        with self.wal_path.open("r+b") as stream:
            while True:
                header = stream.read(4)
                if not header:
                    break
                if len(header) != 4:
                    self._last_recovery_truncated = True
                    break
                length = struct.unpack(">I", header)[0]
                if length < 2 or length > MAX_BULK_BYTES * 4:
                    self._last_recovery_truncated = True
                    break
                payload = stream.read(length)
                checksum = stream.read(4)
                if len(payload) != length or len(checksum) != 4:
                    self._last_recovery_truncated = True
                    break
                if struct.unpack(">I", checksum)[0] != zlib.crc32(payload):
                    self._last_recovery_truncated = True
                    break
                try:
                    record = json.loads(payload)
                    sequence = int(record["seq"])
                    if sequence < expected_sequence:
                        last_good = stream.tell()
                        continue
                    if sequence != expected_sequence:
                        raise ValueError("non-monotonic WAL sequence")
                    key = _unb64(record["key"])
                    entry = _decode_entry(record["entry"]) if record["entry"] is not None else None
                except (ValueError, KeyError, TypeError, json.JSONDecodeError, ServiceError):
                    self._last_recovery_truncated = True
                    break
                self._apply_locked(key, entry)
                self._sequence = sequence
                expected_sequence += 1
                last_good = stream.tell()

            if self._last_recovery_truncated:
                stream.truncate(last_good)
                stream.flush()
                os.fsync(stream.fileno())

    def _compact_wal_locked(self, snapshot_sequence: int) -> None:
        if not self.wal_path.exists():
            return
        raw = self.wal_path.read_bytes()
        cursor = 0
        retained: list[bytes] = []
        while cursor + 8 <= len(raw):
            length = struct.unpack(">I", raw[cursor:cursor + 4])[0]
            end = cursor + 4 + length + 4
            if length < 2 or length > MAX_BULK_BYTES * 4 or end > len(raw):
                break
            payload = raw[cursor + 4:cursor + 4 + length]
            checksum = struct.unpack(">I", raw[cursor + 4 + length:end])[0]
            if checksum != zlib.crc32(payload):
                break
            try:
                sequence = int(json.loads(payload)["seq"])
            except (ValueError, KeyError, TypeError, json.JSONDecodeError):
                break
            if sequence > snapshot_sequence:
                retained.append(raw[cursor:end])
            cursor = end
        _atomic_write(self.wal_path, b"".join(retained))
        if cursor != len(raw):
            self._last_recovery_truncated = True

    def save_snapshot(self) -> dict[str, Any]:
        with self._lock:
            sequence = self._sequence
            entries = [
                (key, copy.deepcopy(entry)) for key, entry in self._data.items()
            ]
        body = {
            "version": 1,
            "sequence": sequence,
            "created_at": utc_now(),
            "entries": [
                {"key": _b64(key), "entry": _encode_entry(entry)}
                for key, entry in sorted(entries, key=lambda item: item[0])
            ],
        }
        payload = canonical_json(body)
        document = canonical_json({"body": body, "crc32": zlib.crc32(payload)}) + b"\n"
        try:
            _atomic_write(self.snapshot_path, document)
            with self._lock:
                self._compact_wal_locked(sequence)
                self._last_save_error = None
        except (OSError, ServiceError) as error:
            with self._lock:
                self._last_save_error = str(error)
            raise ServiceError(f"snapshot write failed: {error}") from error
        return {"status": "saved", "sequence": sequence, "keys": len(entries)}

    def save_snapshot_background(self) -> dict[str, str]:
        with self._lock:
            if self._save_thread is not None and self._save_thread.is_alive():
                return {"status": "already-saving"}
            self._save_thread = threading.Thread(
                target=self._background_save, name="dak-kv-snapshot", daemon=True
            )
            self._save_thread.start()
        return {"status": "started"}

    def _background_save(self) -> None:
        try:
            self.save_snapshot()
        except Exception as error:
            self._last_save_error = str(error)

    def close(self) -> None:
        if self._save_thread is not None:
            self._save_thread.join(timeout=10)
        if self.wal_path.exists():
            try:
                with self.wal_path.open("ab") as stream:
                    stream.flush()
                    os.fsync(stream.fileno())
            except OSError as error:
                raise ServiceError(f"WAL close sync failed: {error}") from error

    def status(self) -> dict[str, Any]:
        with self._lock:
            by_type: dict[str, int] = {}
            for entry in self._data.values():
                by_type[entry.kind] = by_type.get(entry.kind, 0) + 1
            return {
                "service": "DAK-KV",
                "version": VERSION,
                "protocol": "RESP2",
                "keys": len(self._data),
                "used_memory_estimate": self._used_memory,
                "maxmemory": self.maxmemory,
                "eviction_policy": self.eviction_policy,
                "durability": self.durability,
                "sequence": self._sequence,
                "expired_keys": self._expired_keys,
                "evicted_keys": self._evicted_keys,
                "recovery_truncated_wal_tail": self._last_recovery_truncated,
                "last_snapshot_error": self._last_save_error,
                "key_types": by_type,
                "uptime_seconds": max(0, int(time.time() - self._started_at)),
                "replication": "not-implemented",
            }

    def _expired(self, entry: Entry) -> bool:
        return entry.expires_at_ms is not None and int(time.time() * 1000) >= entry.expires_at_ms

    def _read_entry_locked(self, key: bytes) -> Entry | None:
        entry = self._data.get(key)
        if entry is None:
            return None
        if self._expired(entry):
            self._commit_locked({key: None})
            self._expired_keys += 1
            return None
        entry.last_access_ms = int(time.time() * 1000)
        entry.frequency = min(entry.frequency + 1, 65535)
        return entry

    def sweep_expired(self, limit: int = EXPIRY_SAMPLE_SIZE) -> int:
        if limit < 1:
            return 0
        now = int(time.time() * 1000)
        with self._lock:
            if not self._ttl_index:
                return 0
            sample_size = min(limit, len(self._ttl_index))
            positions = random.sample(range(len(self._ttl_index)), sample_size)
            expired = {
                self._ttl_index[position]: None
                for position in positions
                if self._data[self._ttl_index[position]].expires_at_ms is not None
                and self._data[self._ttl_index[position]].expires_at_ms <= now
            }
            if expired:
                self._commit_locked(expired)
                self._expired_keys += len(expired)
            return len(expired)

    @staticmethod
    def _integer(value: bytes) -> int:
        try:
            number = int(value)
        except ValueError as error:
            raise ServiceError("value is not an integer or out of range") from error
        if number < -(2**63) or number > 2**63 - 1:
            raise ServiceError("increment or decrement would overflow")
        return number

    @staticmethod
    def _type(entry: Entry | None, expected: str) -> Entry:
        if entry is None:
            return Entry(expected, b"" if expected == "string" else (
                {} if expected in {"hash", "zset"} else deque() if expected == "list" else set()
            ))
        if entry.kind != expected:
            raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
        return copy.deepcopy(entry)

    def execute(self, arguments: list[bytes]) -> Any:
        if not arguments:
            raise ServiceError("empty command")
        try:
            command = arguments[0].decode("ascii").upper()
        except UnicodeDecodeError as error:
            raise ServiceError("command name must be ASCII") from error
        args = arguments[1:]
        with self._lock:
            self._commands += 1
            if command == "PING":
                if len(args) > 1:
                    raise ServiceError("wrong number of arguments for PING")
                return args[0] if args else b"PONG"
            if command == "ECHO":
                self._arity(command, args, 1)
                return args[0]
            if command == "GET":
                self._arity(command, args, 1)
                entry = self._read_entry_locked(args[0])
                if entry is None:
                    return None
                if entry.kind != "string":
                    raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
                return entry.data
            if command == "SET":
                if len(args) < 2:
                    raise ServiceError("wrong number of arguments for SET")
                key, value = args[0], args[1]
                nx = xx = keep_ttl = False
                expiry: int | None = None
                index = 2
                while index < len(args):
                    option = args[index].upper()
                    if option in {b"NX", b"XX", b"KEEPTTL"}:
                        if option == b"NX":
                            nx = True
                        elif option == b"XX":
                            xx = True
                        else:
                            keep_ttl = True
                        index += 1
                        continue
                    if option in {b"EX", b"PX"} and index + 1 < len(args):
                        number = self._integer(args[index + 1])
                        if number <= 0:
                            raise ServiceError("invalid expire time in SET")
                        expiry = number * (1000 if option == b"EX" else 1)
                        index += 2
                        continue
                    raise ServiceError("syntax error")
                if nx and xx or keep_ttl and expiry is not None:
                    raise ServiceError("syntax error")
                old = self._read_entry_locked(key)
                if nx and old is not None or xx and old is None:
                    return None
                expires = old.expires_at_ms if keep_ttl and old is not None else (
                    int(time.time() * 1000) + expiry if expiry is not None else None
                )
                entry = Entry("string", value, expires, int(time.time() * 1000), 0)
                self._commit_locked({key: entry})
                return b"OK"
            if command == "DEL":
                if not args:
                    raise ServiceError("wrong number of arguments for DEL")
                updates = {}
                for key in args:
                    if self._read_entry_locked(key) is not None:
                        updates[key] = None
                if updates:
                    self._commit_locked(updates)
                return len(updates)
            if command == "EXISTS":
                if not args:
                    raise ServiceError("wrong number of arguments for EXISTS")
                return sum(1 for key in args if self._read_entry_locked(key) is not None)
            if command in {"EXPIRE", "PEXPIRE"}:
                self._arity(command, args, 2)
                entry = self._read_entry_locked(args[0])
                if entry is None:
                    return 0
                ttl = self._integer(args[1])
                if ttl <= 0:
                    self._commit_locked({args[0]: None})
                    self._expired_keys += 1
                else:
                    updated = copy.deepcopy(entry)
                    updated.expires_at_ms = int(time.time() * 1000) + ttl * (1000 if command == "EXPIRE" else 1)
                    self._commit_locked({args[0]: updated})
                return 1
            if command in {"TTL", "PTTL"}:
                self._arity(command, args, 1)
                entry = self._read_entry_locked(args[0])
                if entry is None:
                    return -2
                if entry.expires_at_ms is None:
                    return -1
                remaining = entry.expires_at_ms - int(time.time() * 1000)
                return max(0, remaining // 1000) if command == "TTL" else max(0, remaining)
            if command == "PERSIST":
                self._arity(command, args, 1)
                entry = self._read_entry_locked(args[0])
                if entry is None or entry.expires_at_ms is None:
                    return 0
                updated = copy.deepcopy(entry)
                updated.expires_at_ms = None
                self._commit_locked({args[0]: updated})
                return 1
            if command in {"INCR", "DECR", "INCRBY", "DECRBY"}:
                if command in {"INCRBY", "DECRBY"}:
                    self._arity(command, args, 2)
                    delta = self._integer(args[1])
                else:
                    self._arity(command, args, 1)
                    delta = 1
                if command in {"DECR", "DECRBY"}:
                    delta = -delta
                old = self._read_entry_locked(args[0])
                if old is not None and old.kind != "string":
                    raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
                current = self._integer(old.data) if old is not None else 0
                value = current + delta
                if value < -(2**63) or value > 2**63 - 1:
                    raise ServiceError("increment or decrement would overflow")
                self._commit_locked({args[0]: Entry("string", str(value).encode(), old.expires_at_ms if old else None)})
                return value
            if command == "MGET":
                if not args:
                    raise ServiceError("wrong number of arguments for MGET")
                values = []
                for key in args:
                    entry = self._read_entry_locked(key)
                    values.append(entry.data if entry is not None and entry.kind == "string" else None)
                return values
            if command == "MSET":
                if len(args) < 2 or len(args) % 2:
                    raise ServiceError("wrong number of arguments for MSET")
                updates = {}
                for index in range(0, len(args), 2):
                    updates[args[index]] = Entry("string", args[index + 1])
                self._commit_locked(updates)
                return b"OK"
            if command.startswith("H"):
                return self._hash_command(command, args)
            if command in {"LPUSH", "RPUSH", "LPOP", "RPOP", "LLEN", "LRANGE"}:
                return self._list_command(command, args)
            if command in {"SADD", "SMEMBERS", "SREM", "SISMEMBER", "SCARD"}:
                return self._set_command(command, args)
            if command in {"ZADD", "ZRANGE", "ZREM", "ZSCORE", "ZCARD"}:
                return self._zset_command(command, args)
            if command == "DBSIZE":
                self._arity(command, args, 0)
                self.sweep_expired(64)
                return len(self._data)
            if command == "INFO":
                self._arity(command, args, 0, 1)
                info = self.status()
                lines = [
                    "# Server", f"dak_kv_version:{VERSION}",
                    "# Keyspace", f"db0:keys={info['keys']},expires={sum(1 for v in self._data.values() if v.expires_at_ms is not None)}",
                    "# Memory", f"used_memory_estimate:{info['used_memory_estimate']}",
                    f"maxmemory:{info['maxmemory']}", f"evicted_keys:{info['evicted_keys']}",
                    f"expired_keys:{info['expired_keys']}",
                    "# Persistence", f"sequence:{info['sequence']}",
                    f"durability:{info['durability']}",
                    "# Replication", "role:master", "connected_slaves:0",
                ]
                return ("\r\n".join(lines) + "\r\n").encode()
            if command == "SAVE":
                self._arity(command, args, 0)
                self.save_snapshot()
                return b"OK"
            if command == "BGSAVE":
                self._arity(command, args, 0)
                result = self.save_snapshot_background()
                return result["status"].encode()
            if command == "SELECT":
                self._arity(command, args, 1)
                if args[0] != b"0":
                    raise ServiceError("only database 0 is supported")
                return b"OK"
            if command == "COMMAND":
                return []
            raise ServiceError(f"unknown command '{command}'")

    @staticmethod
    def _arity(command: str, args: list[bytes], minimum: int, maximum: int | None = None) -> None:
        maximum = minimum if maximum is None else maximum
        if len(args) < minimum or len(args) > maximum:
            raise ServiceError(f"wrong number of arguments for {command}")

    def _hash_command(self, command: str, args: list[bytes]) -> Any:
        if command == "HSET":
            if len(args) < 3 or len(args) % 2 == 0:
                raise ServiceError("wrong number of arguments for HSET")
            old = self._read_entry_locked(args[0])
            entry = self._type(old, "hash")
            added = 0
            for index in range(1, len(args), 2):
                if args[index] not in entry.data:
                    added += 1
                entry.data[args[index]] = args[index + 1]
            self._commit_locked({args[0]: entry})
            return added
        if command in {"HGET", "HEXISTS"}:
            self._arity(command, args, 2)
            old = self._read_entry_locked(args[0])
            if old is None:
                return None if command == "HGET" else 0
            if old.kind != "hash":
                raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
            return old.data.get(args[1]) if command == "HGET" else int(args[1] in old.data)
        if command in {"HGETALL", "HLEN"}:
            self._arity(command, args, 1)
            old = self._read_entry_locked(args[0])
            if old is None:
                return [] if command == "HGETALL" else 0
            if old.kind != "hash":
                raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
            if command == "HLEN":
                return len(old.data)
            result: list[bytes] = []
            for key, value in sorted(old.data.items()):
                result.extend((key, value))
            return result
        if command == "HDEL":
            if len(args) < 2:
                raise ServiceError("wrong number of arguments for HDEL")
            old = self._read_entry_locked(args[0])
            if old is None:
                return 0
            entry = self._type(old, "hash")
            removed = 0
            for field in args[1:]:
                if field in entry.data:
                    del entry.data[field]
                    removed += 1
            self._commit_locked({args[0]: entry if entry.data else None})
            return removed
        raise ServiceError(f"unknown command '{command}'")

    def _list_command(self, command: str, args: list[bytes]) -> Any:
        if command in {"LPUSH", "RPUSH"}:
            if len(args) < 2:
                raise ServiceError(f"wrong number of arguments for {command}")
            old = self._read_entry_locked(args[0])
            entry = self._type(old, "list")
            for value in args[1:]:
                if command == "LPUSH":
                    entry.data.appendleft(value)
                else:
                    entry.data.append(value)
            self._commit_locked({args[0]: entry})
            return len(entry.data)
        if command in {"LPOP", "RPOP"}:
            self._arity(command, args, 1)
            old = self._read_entry_locked(args[0])
            if old is None:
                return None
            entry = self._type(old, "list")
            if not entry.data:
                return None
            value = entry.data.popleft() if command == "LPOP" else entry.data.pop()
            self._commit_locked({args[0]: entry if entry.data else None})
            return value
        if command == "LLEN":
            self._arity(command, args, 1)
            old = self._read_entry_locked(args[0])
            if old is None:
                return 0
            if old.kind != "list":
                raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
            return len(old.data)
        if command == "LRANGE":
            self._arity(command, args, 3)
            old = self._read_entry_locked(args[0])
            if old is None:
                return []
            if old.kind != "list":
                raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
            start, end = self._integer(args[1]), self._integer(args[2])
            values = list(old.data)
            length = len(values)
            start = max(0, length + start) if start < 0 else min(start, length)
            end = length + end if end < 0 else end
            end = min(end, length - 1)
            return values[start:end + 1] if start <= end else []
        raise ServiceError(f"unknown command '{command}'")

    def _set_command(self, command: str, args: list[bytes]) -> Any:
        if command == "SADD":
            if len(args) < 2:
                raise ServiceError("wrong number of arguments for SADD")
            old = self._read_entry_locked(args[0])
            entry = self._type(old, "set")
            before = len(entry.data)
            entry.data.update(args[1:])
            self._commit_locked({args[0]: entry})
            return len(entry.data) - before
        if command == "SMEMBERS":
            self._arity(command, args, 1)
            old = self._read_entry_locked(args[0])
            if old is None:
                return []
            if old.kind != "set":
                raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
            return sorted(old.data)
        if command == "SREM":
            if len(args) < 2:
                raise ServiceError("wrong number of arguments for SREM")
            old = self._read_entry_locked(args[0])
            if old is None:
                return 0
            entry = self._type(old, "set")
            before = len(entry.data)
            entry.data.difference_update(args[1:])
            self._commit_locked({args[0]: entry if entry.data else None})
            return before - len(entry.data)
        if command in {"SISMEMBER", "SCARD"}:
            self._arity(command, args, 1 if command == "SCARD" else 2)
            old = self._read_entry_locked(args[0])
            if old is None:
                return 0
            if old.kind != "set":
                raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
            return len(old.data) if command == "SCARD" else int(args[1] in old.data)
        raise ServiceError(f"unknown command '{command}'")

    def _zset_command(self, command: str, args: list[bytes]) -> Any:
        if command == "ZADD":
            if len(args) < 3:
                raise ServiceError("wrong number of arguments for ZADD")
            nx = xx = ch = False
            index = 1
            while index < len(args) and args[index].upper() in {b"NX", b"XX", b"CH"}:
                option = args[index].upper()
                nx = nx or option == b"NX"
                xx = xx or option == b"XX"
                ch = ch or option == b"CH"
                index += 1
            pairs = args[index:]
            if not pairs or len(pairs) % 2 or nx and xx:
                raise ServiceError("syntax error")
            old = self._read_entry_locked(args[0])
            entry = self._type(old, "zset")
            added = changed = 0
            for offset in range(0, len(pairs), 2):
                try:
                    score = float(pairs[offset])
                except ValueError as error:
                    raise ServiceError("score is not a valid float") from error
                if not (float("-inf") < score < float("inf")):
                    raise ServiceError("score must be finite")
                member = pairs[offset + 1]
                exists = member in entry.data
                if nx and exists or xx and not exists:
                    continue
                if not exists:
                    added += 1
                elif entry.data[member] != score:
                    changed += 1
                entry.data[member] = score
            self._commit_locked({args[0]: entry})
            return added + changed if ch else added
        if command == "ZRANGE":
            if len(args) not in {3, 4}:
                raise ServiceError("wrong number of arguments for ZRANGE")
            with_scores = len(args) == 4 and args[3].upper() == b"WITHSCORES"
            if len(args) == 4 and not with_scores:
                raise ServiceError("syntax error")
            old = self._read_entry_locked(args[0])
            if old is None:
                return []
            if old.kind != "zset":
                raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
            ordered = sorted(old.data.items(), key=lambda item: (item[1], item[0]))
            start, end = self._integer(args[1]), self._integer(args[2])
            length = len(ordered)
            start = max(0, length + start) if start < 0 else min(start, length)
            end = length + end if end < 0 else end
            end = min(end, length - 1)
            selected = ordered[start:end + 1] if start <= end else []
            if not with_scores:
                return [member for member, _score in selected]
            result: list[bytes] = []
            for member, score in selected:
                result.extend((member, format(score, ".17g").encode()))
            return result
        if command == "ZREM":
            if len(args) < 2:
                raise ServiceError("wrong number of arguments for ZREM")
            old = self._read_entry_locked(args[0])
            if old is None:
                return 0
            entry = self._type(old, "zset")
            before = len(entry.data)
            for member in args[1:]:
                entry.data.pop(member, None)
            self._commit_locked({args[0]: entry if entry.data else None})
            return before - len(entry.data)
        if command == "ZSCORE":
            self._arity(command, args, 2)
            old = self._read_entry_locked(args[0])
            if old is None:
                return None
            if old.kind != "zset":
                raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
            score = old.data.get(args[1])
            return format(score, ".17g").encode() if score is not None else None
        if command == "ZCARD":
            self._arity(command, args, 1)
            old = self._read_entry_locked(args[0])
            if old is None:
                return 0
            if old.kind != "zset":
                raise ServiceError("WRONGTYPE Operation against a key holding the wrong kind of value")
            return len(old.data)
        raise ServiceError(f"unknown command '{command}'")


def _read_line(stream: Any) -> bytes:
    line = stream.readline(MAX_LINE_BYTES + 1)
    if not line:
        raise EOFError
    if len(line) > MAX_LINE_BYTES or not line.endswith(b"\r\n"):
        raise ServiceError("invalid or oversized RESP line")
    return line[:-2]


def read_resp_command(stream: Any) -> list[bytes] | None:
    """Read one RESP2 array command with strict length and nesting limits."""
    marker = stream.read(1)
    if not marker:
        return None
    if marker != b"*":
        raise ServiceError("expected RESP array")
    try:
        count = int(_read_line(stream))
    except ValueError as error:
        raise ServiceError("invalid RESP array length") from error
    if count < 1 or count > MAX_ARRAY_ITEMS:
        raise ServiceError("RESP array length is outside the allowed range")
    result: list[bytes] = []
    total = 0
    for _ in range(count):
        item_marker = stream.read(1)
        if item_marker != b"$":
            raise ServiceError("RESP command arguments must be bulk strings")
        try:
            length = int(_read_line(stream))
        except ValueError as error:
            raise ServiceError("invalid RESP bulk length") from error
        if length < 0 or length > MAX_BULK_BYTES:
            raise ServiceError("RESP bulk string is outside the allowed range")
        value = stream.read(length)
        if len(value) != length or stream.read(2) != b"\r\n":
            raise ServiceError("truncated RESP bulk string")
        total += length
        if total > MAX_BULK_BYTES:
            raise ServiceError("RESP command exceeds the total size limit")
        result.append(value)
    return result


def encode_resp(value: Any) -> bytes:
    if value is None:
        return b"$-1\r\n"
    if isinstance(value, bool):
        return b":1\r\n" if value else b":0\r\n"
    if isinstance(value, int):
        return b":" + str(value).encode() + b"\r\n"
    if isinstance(value, bytes):
        return b"$" + str(len(value)).encode() + b"\r\n" + value + b"\r\n"
    if isinstance(value, str):
        raw = value.encode("utf-8")
        return b"$" + str(len(raw)).encode() + b"\r\n" + raw + b"\r\n"
    if isinstance(value, (list, tuple)):
        chunks = [b"*" + str(len(value)).encode() + b"\r\n"]
        chunks.extend(encode_resp(item) for item in value)
        return b"".join(chunks)
    raise ServiceError(f"cannot encode RESP response type: {type(value).__name__}")


def _error_resp(error: Exception) -> bytes:
    message = str(error).replace("\r", " ").replace("\n", " ")
    return b"-ERR " + message.encode("utf-8", "replace")[:2048] + b"\r\n"


class _KVRequestHandler(socketserver.StreamRequestHandler):
    def handle(self) -> None:
        server = self.server
        if not server.client_slots.acquire(blocking=False):
            self.wfile.write(b"-ERR max number of clients reached\r\n")
            return
        try:
            self.request.settimeout(server.idle_timeout)
            authenticated = server.password is None
            while True:
                try:
                    arguments = read_resp_command(self.rfile)
                    if arguments is None:
                        return
                    command = arguments[0].upper()
                    if command == b"AUTH":
                        if len(arguments) == 2:
                            supplied = arguments[1]
                        elif len(arguments) == 3 and arguments[1].lower() == b"default":
                            supplied = arguments[2]
                        else:
                            supplied = b""
                        if server.password is None:
                            response = _error_resp(ServiceError("AUTH is not configured"))
                        elif hmac.compare_digest(supplied, server.password):
                            authenticated = True
                            response = b"+OK\r\n"
                        else:
                            response = _error_resp(ServiceError("invalid username-password pair"))
                    elif not authenticated:
                        response = b"-NOAUTH Authentication required.\r\n"
                    elif command == b"QUIT":
                        self.wfile.write(b"+OK\r\n")
                        return
                    elif command == b"HELLO":
                        if len(arguments) != 2 or arguments[1] != b"2":
                            response = b"-NOPROTO only RESP2 is supported\r\n"
                        else:
                            response = encode_resp([
                                b"server", b"dak-kv", b"version", VERSION.encode(),
                                b"proto", b"2", b"mode", b"standalone", b"role", b"master",
                            ])
                    elif command == b"CLIENT":
                        if len(arguments) >= 2 and arguments[1].upper() in {b"SETINFO", b"SETNAME"}:
                            response = b"+OK\r\n"
                        else:
                            response = b"-ERR unsupported CLIENT subcommand\r\n"
                    else:
                        try:
                            result = server.store.execute(arguments)
                            response = encode_resp(result)
                            if len(response) > MAX_REPLY_BYTES:
                                response = _error_resp(ServiceError("response exceeds output buffer limit"))
                        except (ServiceError, ValueError, OverflowError) as error:
                            response = _error_resp(error)
                    self.wfile.write(response)
                    self.wfile.flush()
                except (ServiceError, OSError, TimeoutError) as error:
                    try:
                        self.wfile.write(_error_resp(error))
                        self.wfile.flush()
                    except OSError:
                        pass
                    return
        finally:
            server.client_slots.release()


class _KVServer(socketserver.ThreadingMixIn, socketserver.TCPServer):
    allow_reuse_address = True
    daemon_threads = True
    request_queue_size = 128

    def __init__(
        self,
        address: tuple[str, int],
        store: KeyValueStore,
        password: bytes | None,
        max_clients: int,
        idle_timeout: float,
    ) -> None:
        self.store = store
        self.password = password
        self.client_slots = threading.BoundedSemaphore(max_clients)
        self.idle_timeout = idle_timeout
        super().__init__(address, _KVRequestHandler)


def _loopback(host: str) -> bool:
    if host.casefold() == "localhost":
        return True
    try:
        return ipaddress.ip_address(host).is_loopback
    except ValueError:
        return False


def serve_kv(
    store: KeyValueStore,
    *,
    host: str = "127.0.0.1",
    port: int = 6379,
    password: str | None = None,
    max_clients: int = 256,
    idle_timeout: float = 60.0,
) -> None:
    """Run a bounded RESP2 server. Non-loopback binds require AUTH."""
    if not 0 <= port <= 65535:
        raise ServiceError("port must be between 0 and 65535")
    if max_clients < 1 or max_clients > 65536:
        raise ServiceError("max-clients must be between 1 and 65536")
    if idle_timeout <= 0:
        raise ServiceError("idle timeout must be positive")
    secret = password.encode("utf-8") if password else None
    if not _loopback(host) and secret is None:
        raise ServiceError("non-loopback bind requires DAK_KV_PASSWORD; use TLS or a trusted tunnel for remote access")

    server = _KVServer((host, port), store, secret, max_clients, idle_timeout)
    stopped = threading.Event()

    def maintain() -> None:
        while not stopped.wait(0.1):
            try:
                store.sweep_expired()
                if store.durability == "everysec" and store.wal_path.exists():
                    with store.wal_path.open("ab") as stream:
                        stream.flush()
                        os.fsync(stream.fileno())
            except OSError:
                continue

    worker = threading.Thread(target=maintain, name="dak-kv-maintenance", daemon=True)
    worker.start()
    try:
        server.serve_forever(poll_interval=0.25)
    except KeyboardInterrupt:
        pass
    finally:
        stopped.set()
        worker.join(timeout=2)
        server.shutdown()
        server.server_close()
        store.close()
