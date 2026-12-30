#!/usr/bin/env python3
"""Reassemble and optionally extract the DIND host adapter source bundle."""
from __future__ import annotations

import argparse
import io
import tarfile
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
TOOLS = Path(__file__).resolve().parent
PARTS = [TOOLS / f"source_bundle.part-{index:02d}" for index in range(5)]
ARCHIVE = TOOLS / "dind_reaper_source.tar.gz"
EXPECTED = {
    "tools/dind_host_adapter.py",
    "tests/test_dind_host_adapter.py",
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--extract", action="store_true", help="extract verified sources into this DIND checkout")
    args = parser.parse_args()

    missing = [str(path.relative_to(ROOT)) for path in PARTS if not path.is_file()]
    if missing:
        parser.error("missing source archive part(s): " + ", ".join(missing))

    payload = b"".join(path.read_bytes() for path in PARTS)
    try:
        with tarfile.open(fileobj=io.BytesIO(payload), mode="r:gz") as archive:
            members = archive.getmembers()
            names = {member.name for member in members if member.isfile()}
            if names != EXPECTED:
                raise ValueError(f"archive members do not match expected source set: {sorted(names)}")
            for member in members:
                pure = PurePosixPath(member.name)
                if pure.is_absolute() or ".." in pure.parts or not member.isfile():
                    raise ValueError(f"unsafe or unexpected archive member: {member.name}")
    except (OSError, tarfile.TarError, ValueError) as error:
        raise SystemExit(f"DIND source bundle verification failed: {error}") from error

    ARCHIVE.write_bytes(payload)
    print(f"Verified source archive: {ARCHIVE.relative_to(ROOT)} ({len(payload)} bytes)")
    if args.extract:
        with tarfile.open(ARCHIVE, mode="r:gz") as archive:
            archive.extractall(ROOT, filter="data")
        print("Extracted tools/dind_host_adapter.py and tests/test_dind_host_adapter.py")
    else:
        print("Run: python tools/assemble_source_bundle.py --extract")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
