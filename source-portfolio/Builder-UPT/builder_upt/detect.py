from __future__ import annotations
import os
import shutil
import subprocess
from pathlib import Path
from .errors import ProjectError
from .models import Project, Toolchain

MARKERS = {
    "cmake": ("CMakeLists.txt",),
    "cargo": ("Cargo.toml",),
    "dotnet": ("*.sln", "*.slnx", "*.csproj", "*.fsproj"),
    "python": ("pyproject.toml", "setup.py", "requirements.txt"),
    "node": ("package.json",),
    "go": ("go.mod",),
    "java": ("pom.xml", "build.gradle", "build.gradle.kts"),
    "make": ("Makefile", "makefile", "GNUmakefile"),
}
TOOLS = ("cmake", "ninja", "clang", "clang++", "gcc", "g++", "cargo", "rustc", "dotnet", "python", "python3", "node", "npm", "go", "javac", "java", "make", "nmake", "msbuild", "devenv", "zig", "pyinstaller", "nuitka", "iscc", "makensis", "mvn", "gradle", "mvnw", "gradlew", "cl", "link", "signtool", "wix")

def _version(executable: str | None, args: list[str] | None = None) -> str | None:
    if not executable:
        return None
    try:
        proc = subprocess.run([executable, *(args or ["--version"])], capture_output=True, text=True, timeout=4, check=False)
        line = (proc.stdout or proc.stderr).strip().splitlines()
        return line[0][:180] if line else None
    except (OSError, subprocess.TimeoutExpired):
        return None

def inventory() -> list[Toolchain]:
    result = []
    for name in TOOLS:
        path = shutil.which(name)
        result.append(Toolchain(name=name, executable=path, version=_version(path), available=bool(path)))
    return result

def detect_project(root: Path) -> Project:
    try:
        resolved = root.expanduser().resolve(strict=True)
    except OSError as exc:
        raise ProjectError(f"Project directory is not accessible: {exc}") from exc
    if not resolved.is_dir():
        raise ProjectError("Project path must be a directory")
    found: list[tuple[str, Path]] = []
    for kind, markers in MARKERS.items():
        for marker in markers:
            matches = sorted(resolved.glob(marker))
            if matches:
                found.append((kind, matches[0]))
                break
    if not found:
        raise ProjectError("No supported project marker found", details={"supported": MARKERS})
    # Prefer explicit, first-class build systems; retain other detections for the report.
    priority = {"cmake": 0, "cargo": 1, "dotnet": 2, "go": 3, "java": 4, "node": 5, "python": 6, "make": 7}
    found.sort(key=lambda item: priority[item[0]])
    kind, manifest = found[0]
    return Project(root=resolved, name=resolved.name, kind=kind, manifest=manifest,
                   metadata={"also_detected": [k for k, _ in found[1:]], "host_os": os.name})
