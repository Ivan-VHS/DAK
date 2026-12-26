#!/usr/bin/env python3
"""Build, test and stage the Pytyliki Duck System Suite into a selected rootfs prefix."""
from __future__ import annotations
import argparse
import os
import subprocess
from pathlib import Path


def run(command: list[str], cwd: Path) -> None:
    print("+", " ".join(command), flush=True)
    subprocess.run(command, cwd=cwd, check=True, shell=False)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path, required=True, help="Pytyliki repository checkout")
    parser.add_argument("--build-dir", type=Path, default=Path("build/pytyliki-duck-system-suite"))
    parser.add_argument("--prefix", type=Path, default=Path("build/duck-rootfs/usr"))
    parser.add_argument("--cmake", default="cmake")
    parser.add_argument("--jobs", type=int, default=max(1, min(4, os.cpu_count() or 1)))
    args = parser.parse_args()

    source = args.source.resolve(strict=True)
    if not (source / "CMakeLists.txt").is_file():
        parser.error("--source must be the Pytyliki repository root")
    if not (source / "duck-system-suite" / "catalog.v1.json").is_file():
        parser.error("Pytyliki checkout has no Duck System Suite catalogue")
    if args.jobs < 1 or args.jobs > 64:
        parser.error("--jobs must be between 1 and 64")

    build = args.build_dir.resolve()
    prefix = args.prefix.resolve()
    build.mkdir(parents=True, exist_ok=True)
    prefix.mkdir(parents=True, exist_ok=True)
    run([args.cmake, "-S", str(source), "-B", str(build),
         "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_TESTING=ON",
         f"-DCMAKE_INSTALL_PREFIX={prefix}"], source)
    run([args.cmake, "--build", str(build), "--target", "pytyliki-duck-system",
         "pytyliki-duck-system-catalog-tests", "--config", "Release", "--parallel", str(args.jobs)], source)
    run(["ctest", "--test-dir", str(build), "-C", "Release",
         "-R", "duck-system-suite", "--output-on-failure"], source)
    run([args.cmake, "--install", str(build), "--config", "Release"], source)

    name = "pytyliki-duck-system.exe" if os.name == "nt" else "pytyliki-duck-system"
    binary = prefix / "bin" / name
    if not binary.is_file():
        raise SystemExit(f"install completed without expected executable: {binary}")
    shared = prefix / "share" / "duck" / "system-suite"
    shared.mkdir(parents=True, exist_ok=True)
    (shared / "catalog.v1.json").write_bytes((source / "duck-system-suite" / "catalog.v1.json").read_bytes())
    (shared / "README.md").write_bytes((source / "duck-system-suite" / "README.md").read_bytes())
    print(f"Staged binary: {binary}")
    print(f"Staged catalogue: {shared / 'catalog.v1.json'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
