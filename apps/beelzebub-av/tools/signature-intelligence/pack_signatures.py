#!/usr/bin/env python3
"""Build deduplicated, disk-backed, compressed BAV SHA-256 shards from real feeds."""
from __future__ import annotations
import argparse, datetime as dt, gzip, hashlib, json, re, sqlite3
from pathlib import Path
from typing import Iterable

HASH_RE = re.compile(r"^[0-9a-fA-F]{64}$")
SEVERITIES = {"LOW", "MEDIUM", "HIGH", "CRITICAL"}
PREFIX_LENGTH = {16: 1, 256: 2, 4096: 3}

def iter_feed_files(paths: Iterable[Path]) -> list[Path]:
    files = []
    for path in paths:
        if path.is_symlink():
            raise ValueError(f"refusing symlink input: {path}")
        if path.is_dir():
            files.extend(sorted(p for p in path.rglob("*") if p.is_file() and not p.is_symlink()
                                and p.suffix.lower() in {".txt", ".sha256", ".feed"}))
        elif path.is_file():
            files.append(path)
        else:
            raise FileNotFoundError(path)
    return files

def parse_line(line: str, source: str):
    value = line.strip()
    if not value or value.startswith("#"):
        return None
    parts = value.split("|", 2)
    if len(parts) == 1:
        digest, severity, label = parts[0], "HIGH", "Imported.SHA256"
    elif len(parts) == 3:
        digest, severity, label = parts
    else:
        raise ValueError(f"{source}: expected SHA256|SEVERITY|LABEL")
    digest, severity, label = digest.strip().lower(), severity.strip().upper(), label.strip()
    if not HASH_RE.fullmatch(digest):
        raise ValueError(f"{source}: invalid SHA-256 digest")
    if severity not in SEVERITIES:
        raise ValueError(f"{source}: unsupported severity {severity!r}")
    if not label or any(ord(ch) < 32 for ch in label):
        raise ValueError(f"{source}: invalid label")
    return digest, severity, label[:160], source

def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", action="append", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--shards", type=int, choices=tuple(PREFIX_LENGTH), default=256)
    args = parser.parse_args()
    if args.output.is_symlink():
        parser.error("refusing a symlink output directory")
    files = iter_feed_files(args.input)
    if not files:
        parser.error("no supported feed files found")
    args.output.mkdir(parents=True, exist_ok=True)
    if (args.output / "manifest.json").exists() or list(args.output.glob("sha256-*.txt.gz")):
        parser.error("output directory already contains a BAV pack; choose a new empty directory")

    database = args.output / ".bav-pack-index.sqlite3"
    if database.exists() or database.is_symlink():
        parser.error("staging database path already exists")
    connection = sqlite3.connect(database)
    connection.execute("PRAGMA journal_mode=WAL")
    connection.execute("PRAGMA synchronous=NORMAL")
    connection.execute("PRAGMA temp_store=FILE")
    connection.execute("CREATE TABLE signatures (sha256 TEXT PRIMARY KEY, severity TEXT NOT NULL, label TEXT NOT NULL, source TEXT NOT NULL) WITHOUT ROWID")
    input_lines = 0
    try:
        for feed in files:
            with feed.open("r", encoding="utf-8-sig", errors="strict") as stream:
                batch = []
                for line_number, line in enumerate(stream, 1):
                    input_lines += 1
                    record = parse_line(line, f"{feed.name}:{line_number}")
                    if record is not None:
                        batch.append(record)
                    if len(batch) >= 5000:
                        connection.executemany("INSERT OR IGNORE INTO signatures VALUES (?, ?, ?, ?)", batch)
                        batch.clear()
                if batch:
                    connection.executemany("INSERT OR IGNORE INTO signatures VALUES (?, ?, ?, ?)", batch)
            connection.commit()

        unique_count = connection.execute("SELECT COUNT(*) FROM signatures").fetchone()[0]
        prefix_chars = PREFIX_LENGTH[args.shards]
        shard_index, current_prefix = {}, None
        compressed = raw_stream = temp_path = None
        try:
            for digest, severity, label in connection.execute(
                    "SELECT sha256, severity, label FROM signatures ORDER BY sha256"):
                prefix = digest[:prefix_chars]
                if prefix != current_prefix:
                    if compressed is not None:
                        compressed.close()
                        raw_stream.close()
                        final_path = args.output / f"sha256-{current_prefix}.txt.gz"
                        temp_path.replace(final_path)
                        shard_index[current_prefix].update({
                            "path": final_path.name, "sha256": sha256_file(final_path),
                            "compressed_bytes": final_path.stat().st_size})
                    current_prefix = prefix
                    temp_path = args.output / f".sha256-{prefix}.tmp.gz"
                    raw_stream = temp_path.open("wb")
                    compressed = gzip.GzipFile(filename="", mode="wb", compresslevel=9,
                                                fileobj=raw_stream, mtime=0)
                    shard_index[prefix] = {"records": 0}
                compressed.write(f"{digest}|{severity}|{label}\n".encode("utf-8"))
                shard_index[prefix]["records"] += 1
            if compressed is not None:
                compressed.close()
                raw_stream.close()
                final_path = args.output / f"sha256-{current_prefix}.txt.gz"
                temp_path.replace(final_path)
                shard_index[current_prefix].update({
                    "path": final_path.name, "sha256": sha256_file(final_path),
                    "compressed_bytes": final_path.stat().st_size})
        finally:
            if compressed is not None:
                compressed.close()
            if raw_stream is not None and not raw_stream.closed:
                raw_stream.close()
    finally:
        connection.close()
        database.unlink(missing_ok=True)
        Path(str(database) + "-wal").unlink(missing_ok=True)
        Path(str(database) + "-shm").unlink(missing_ok=True)
        for leftover in args.output.glob(".sha256-*.tmp.gz"):
            leftover.unlink(missing_ok=True)

    manifest = {
        "schema": "bav.signature-pack.v1", "product": "BAV",
        "created_at": dt.datetime.now(dt.timezone.utc).isoformat(),
        "algorithm": "SHA-256", "record_format": "sha256|severity|label",
        "trust_state": "UNSIGNED_REQUIRES_BAV_ED25519_SIGNING", "generated_signatures": False,
        "source_files": [{"name": p.name, "sha256": sha256_file(p), "bytes": p.stat().st_size} for p in files],
        "input_lines": input_lines, "unique_indicators": unique_count,
        "shard_prefix_bytes": prefix_chars, "shard_count": len(shard_index), "shards": shard_index,
        "compressed_bytes_total": sum(int(x["compressed_bytes"]) for x in shard_index.values()),
        "note": "Imported indicators only. No synthetic hashes or duplicate records are created. Manifest is not a cryptographic trust signature."
    }
    temp_manifest = args.output / ".manifest.json.tmp"
    temp_manifest.write_text(json.dumps(manifest, ensure_ascii=False, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    temp_manifest.replace(args.output / "manifest.json")
    print(json.dumps({"manifest": str(args.output / "manifest.json"), "unique_indicators": unique_count,
                      "shards": len(shard_index), "trust_state": manifest["trust_state"]},
                     ensure_ascii=False, indent=2))
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
