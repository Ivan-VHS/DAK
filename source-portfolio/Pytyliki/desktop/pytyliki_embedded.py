"""Project, target-profile and external-toolchain services for Pytyliki Workbench.

The module deliberately uses only the Python standard library. Imported profiles are
validated data; they never execute code. External tools run as explicit argv vectors
with shell=False, bounded output and a timeout.
"""
from __future__ import annotations

from dataclasses import dataclass
from datetime import datetime, timezone
import fnmatch
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import threading
import time
from typing import Any, Iterable

PROJECT_SCHEMA = "pytyliki.embedded-project.v1"
TARGET_SCHEMA = "pytyliki.processor-target.v1"
TOOLCHAIN_SCHEMA = "pytyliki.toolchain-provider.v1"
MAX_JSON_BYTES = 1_048_576
MAX_MAP_BYTES = 16 * 1024 * 1024
MAX_OUTPUT_BYTES = 2 * 1024 * 1024
MAX_SOURCES = 256
MAX_REGIONS = 64
MAX_SECTIONS = 4096
DEFAULT_TIMEOUT_SECONDS = 120
ID_PATTERN = re.compile(r"^[a-zA-Z0-9][a-zA-Z0-9._-]{0,63}$")
SECTION_PATTERN = re.compile(
    r"^(\.[A-Za-z0-9_.$-]+)\s+0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)(?:\s|$)"
)
LOAD_ADDRESS_PATTERN = re.compile(r"\bload address 0x([0-9a-fA-F]+)", re.IGNORECASE)
PLACEHOLDER_PATTERN = re.compile(r"\{([a-z_]+)\}")


class WorkbenchError(RuntimeError):
    """A validated user-facing Workbench operation error."""


@dataclass(frozen=True)
class ProcessResult:
    argv: tuple[str, ...]
    returncode: int
    stdout: str
    stderr: str
    elapsed_seconds: float
    timed_out: bool = False
    cancelled: bool = False


def _require_string(value: Any, field: str, *, optional: bool = False, maximum: int = 4096) -> str:
    if optional and value is None:
        return ""
    if not isinstance(value, str) or not value.strip() or len(value) > maximum:
        raise WorkbenchError(f"{field} must be a non-empty string of at most {maximum} characters")
    if "\x00" in value:
        raise WorkbenchError(f"{field} contains a NUL byte")
    return value.strip()


def _string_list(value: Any, field: str, *, maximum_items: int = 256) -> list[str]:
    if value is None:
        return []
    if not isinstance(value, list) or len(value) > maximum_items:
        raise WorkbenchError(f"{field} must be an array with at most {maximum_items} entries")
    result: list[str] = []
    for index, item in enumerate(value):
        text = _require_string(item, f"{field}[{index}]", maximum=4096)
        if "\n" in text or "\r" in text:
            raise WorkbenchError(f"{field}[{index}] must be a single argument")
        result.append(text)
    return result


def _read_json(path: Path) -> dict[str, Any]:
    try:
        if path.stat().st_size > MAX_JSON_BYTES:
            raise WorkbenchError(f"{path.name} exceeds the {MAX_JSON_BYTES}-byte JSON limit")
        data = json.loads(path.read_text(encoding="utf-8"))
    except OSError as exc:
        raise WorkbenchError(f"Cannot read {path}: {exc}") from exc
    except (UnicodeError, json.JSONDecodeError) as exc:
        raise WorkbenchError(f"Invalid JSON in {path}: {exc}") from exc
    if not isinstance(data, dict):
        raise WorkbenchError(f"{path.name} must contain a JSON object")
    return data


def _write_json_atomic(path: Path, data: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    payload = json.dumps(data, ensure_ascii=False, indent=2, sort_keys=True) + "\n"
    try:
        temporary.write_text(payload, encoding="utf-8", newline="\n")
        temporary.replace(path)
    except OSError as exc:
        try:
            temporary.unlink(missing_ok=True)
        except OSError:
            pass
        raise WorkbenchError(f"Cannot write {path}: {exc}") from exc


def _checked_integer(value: Any, field: str, *, minimum: int = 0, maximum: int = (1 << 64) - 1) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or value < minimum or value > maximum:
        raise WorkbenchError(f"{field} must be an integer in [{minimum}, {maximum}]")
    return value


def _address(value: Any, field: str) -> int:
    if isinstance(value, str):
        try:
            value = int(value, 0)
        except ValueError as exc:
            raise WorkbenchError(f"{field} must be an integer or 0x-prefixed address") from exc
    return _checked_integer(value, field)


def validate_target_profile(data: dict[str, Any]) -> dict[str, Any]:
    """Validate a data-only target descriptor; no profile content is executed."""
    if data.get("schema") != TARGET_SCHEMA:
        raise WorkbenchError(f"Target profile schema must be {TARGET_SCHEMA}")
    target_id = _require_string(data.get("id"), "target.id", maximum=64)
    if not ID_PATTERN.fullmatch(target_id):
        raise WorkbenchError("target.id may contain only letters, digits, dot, underscore and hyphen")
    name = _require_string(data.get("name"), "target.name", maximum=128)
    architecture = _require_string(data.get("architecture"), "target.architecture", maximum=128)
    word_bits = _checked_integer(data.get("word_bits"), "target.word_bits", minimum=8, maximum=256)
    address_bits = _checked_integer(data.get("address_bits", word_bits), "target.address_bits", minimum=8, maximum=256)
    if word_bits % 8 or address_bits % 8:
        raise WorkbenchError("target word_bits and address_bits must be multiples of eight")
    byte_order = data.get("byte_order", "little")
    if byte_order not in ("little", "big"):
        raise WorkbenchError("target.byte_order must be 'little' or 'big'")
    freestanding = data.get("freestanding", True)
    if not isinstance(freestanding, bool):
        raise WorkbenchError("target.freestanding must be a boolean")
    allow_overlap = data.get("allow_memory_region_overlap", False)
    if not isinstance(allow_overlap, bool):
        raise WorkbenchError("target.allow_memory_region_overlap must be a boolean")
    normalized: dict[str, Any] = {
        "schema": TARGET_SCHEMA,
        "id": target_id,
        "name": name,
        "architecture": architecture,
        "vendor": _require_string(data.get("vendor", "unspecified"), "target.vendor", maximum=128),
        "family": _require_string(data.get("family", architecture), "target.family", maximum=128),
        "part_number": str(data.get("part_number", ""))[:128],
        "triple": str(data.get("triple", ""))[:256],
        "abi": str(data.get("abi", ""))[:128],
        "word_bits": word_bits,
        "address_bits": address_bits,
        "byte_order": byte_order,
        "freestanding": freestanding,
        "allow_memory_region_overlap": allow_overlap,
        "compiler_flags": _string_list(data.get("compiler_flags"), "target.compiler_flags"),
        "linker_flags": _string_list(data.get("linker_flags"), "target.linker_flags"),
        "linker_script": str(data.get("linker_script", ""))[:512],
        "memory_regions": [],
        "provenance": data.get("provenance", {}),
    }
    regions = data.get("memory_regions", [])
    if not isinstance(regions, list) or len(regions) > MAX_REGIONS:
        raise WorkbenchError(f"target.memory_regions must contain at most {MAX_REGIONS} regions")
    identifiers: set[str] = set()
    normalized_regions: list[dict[str, Any]] = []
    address_limit = 1 << address_bits
    for index, region in enumerate(regions):
        if not isinstance(region, dict):
            raise WorkbenchError(f"target.memory_regions[{index}] must be an object")
        region_id = _require_string(region.get("id"), f"memory_regions[{index}].id", maximum=64)
        if not ID_PATTERN.fullmatch(region_id) or region_id in identifiers:
            raise WorkbenchError(f"memory region id '{region_id}' is invalid or duplicated")
        identifiers.add(region_id)
        region_name = _require_string(region.get("name", region_id), f"memory_regions[{index}].name", maximum=128)
        kind = region.get("kind", "other")
        if kind not in ("flash", "rom", "ram", "device", "other"):
            raise WorkbenchError(f"memory_regions[{index}].kind is invalid")
        origin = _address(region.get("origin"), f"memory_regions[{index}].origin")
        size = _checked_integer(region.get("size_bytes"), f"memory_regions[{index}].size_bytes", minimum=1, maximum=address_limit)
        if origin >= address_limit or size > address_limit - origin:
            raise WorkbenchError(f"memory region '{region_id}' exceeds the target address space")
        reserved = _checked_integer(region.get("reserved_bytes", 0), f"memory_regions[{index}].reserved_bytes", maximum=size)
        patterns = _string_list(region.get("section_patterns"), f"memory_regions[{index}].section_patterns", maximum_items=128)
        normalized_regions.append({
            "id": region_id,
            "name": region_name,
            "kind": kind,
            "origin": origin,
            "size_bytes": size,
            "reserved_bytes": reserved,
            "section_patterns": patterns,
            "budget_enabled": bool(patterns),
        })
    for index, left in enumerate(normalized_regions):
        left_end = left["origin"] + left["size_bytes"]
        for right in normalized_regions[index + 1:]:
            right_end = right["origin"] + right["size_bytes"]
            overlap = left["origin"] < right_end and right["origin"] < left_end
            if overlap and not data.get("allow_memory_region_overlap", False):
                raise WorkbenchError(f"memory regions '{left['id']}' and '{right['id']}' overlap")
    normalized["memory_regions"] = normalized_regions
    return normalized


def validate_project_manifest(data: dict[str, Any]) -> dict[str, Any]:
    if data.get("schema") != PROJECT_SCHEMA:
        raise WorkbenchError(f"Project schema must be {PROJECT_SCHEMA}")
    project_id = _require_string(data.get("id"), "project.id", maximum=64)
    if not ID_PATTERN.fullmatch(project_id):
        raise WorkbenchError("project.id is invalid")
    name = _require_string(data.get("name"), "project.name", maximum=128)
    sources = _string_list(data.get("sources"), "project.sources", maximum_items=MAX_SOURCES)
    if len(set(sources)) != len(sources):
        raise WorkbenchError("project.sources contains duplicate paths")
    includes = _string_list(data.get("include_dirs", ["include"]), "project.include_dirs")
    defines = _string_list(data.get("defines"), "project.defines")
    compile_flags = _string_list(data.get("compile_flags"), "project.compile_flags")
    link_flags = _string_list(data.get("link_flags"), "project.link_flags")
    target_profile = data.get("target_profile")
    if target_profile is not None:
        target_profile = _require_string(target_profile, "project.target_profile", maximum=512)
    linker_script = data.get("linker_script")
    if linker_script is not None:
        linker_script = _require_string(linker_script, "project.linker_script", maximum=512)
    build_dir = _require_string(data.get("build_dir", "build"), "project.build_dir", maximum=128)
    language_standard = data.get("language_standard", "c11")
    if language_standard not in ("c11", "c17", "gnu11", "gnu17", "none"):
        raise WorkbenchError("project.language_standard must be c11, c17, gnu11, gnu17 or none")
    output_name = _require_string(data.get("output_name", "firmware.elf"), "project.output_name", maximum=128)
    if (
        Path(output_name).name != output_name
        or output_name in (".", "..")
        or any(separator in output_name for separator in ("/", "\\", ":"))
    ):
        raise WorkbenchError("project.output_name must be a file name, not a path")
    for item in sources + includes + ([target_profile] if target_profile else []) + ([linker_script] if linker_script else []) + [build_dir]:
        _validate_relative_path(item, "project path")
    normalized = dict(data)
    normalized.update({
        "schema": PROJECT_SCHEMA,
        "id": project_id,
        "name": name,
        "sources": sources,
        "include_dirs": includes,
        "defines": defines,
        "compile_flags": compile_flags,
        "link_flags": link_flags,
        "target_profile": target_profile,
        "linker_script": linker_script,
        "build_dir": build_dir,
        "language_standard": language_standard,
        "output_name": output_name,
    })
    return normalized


def _validate_relative_path(value: str, field: str) -> Path:
    raw = _require_string(value, field, maximum=512).replace("\\", "/")
    candidate = Path(raw)
    if candidate.is_absolute() or any(part in ("", ".", "..") for part in candidate.parts):
        raise WorkbenchError(f"{field} must be a clean relative path without '.' or '..' segments")
    if ":" in raw:
        raise WorkbenchError(f"{field} may not contain a drive or URI separator")
    return candidate


def _project_manifest_path(project_path: Path) -> Path:
    candidate = project_path / "pytyliki-project.json" if project_path.is_dir() else project_path
    if candidate.name != "pytyliki-project.json":
        raise WorkbenchError("Select a project directory or its pytyliki-project.json manifest")
    return candidate


def load_project(project_path: str | Path) -> tuple[Path, dict[str, Any]]:
    supplied = Path(project_path).expanduser()
    manifest_path = _project_manifest_path(supplied).resolve()
    root = manifest_path.parent
    data = validate_project_manifest(_read_json(manifest_path))
    for source in data["sources"]:
        source_path = _resolve_project_path(root, source)
        if not source_path.is_file():
            raise WorkbenchError(f"Project source does not exist: {source}")
    return root, data


def _resolve_project_path(root: Path, relative: str) -> Path:
    candidate = (root / _validate_relative_path(relative, "project path")).resolve()
    try:
        candidate.relative_to(root.resolve())
    except ValueError as exc:
        raise WorkbenchError(f"Project path escapes its workspace: {relative}") from exc
    return candidate


def save_project(root: Path, manifest: dict[str, Any]) -> None:
    normalized = validate_project_manifest(manifest)
    _write_json_atomic(root / "pytyliki-project.json", normalized)


def create_project(project_dir: str | Path, name: str) -> tuple[Path, dict[str, Any]]:
    root = Path(project_dir).expanduser().resolve()
    project_name = _require_string(name, "project.name", maximum=128)
    if root.exists() and any(root.iterdir()):
        raise WorkbenchError("Project directory must be empty")
    root.mkdir(parents=True, exist_ok=True)
    (root / "src").mkdir(exist_ok=True)
    (root / "include").mkdir(exist_ok=True)
    (root / "targets").mkdir(exist_ok=True)
    (root / "build").mkdir(exist_ok=True)
    (root / ".pytyliki").mkdir(exist_ok=True)
    (root / ".gitignore").write_text(
        "build/\n.pytyliki/toolchain.local.json\n",
        encoding="utf-8",
        newline="\n",
    )
    starter = (
        "/* Pytyliki Embedded C starter. Select a target and configure its toolchain. */\n"
        "int main(void)\n"
        "{\n"
        "    return 0;\n"
        "}\n"
    )
    (root / "src" / "main.c").write_text(starter, encoding="utf-8", newline="\n")
    manifest = {
        "schema": PROJECT_SCHEMA,
        "version": 1,
        "id": hashlib.sha256(str(root).encode("utf-8")).hexdigest()[:32],
        "name": project_name,
        "target_profile": None,
        "toolchain_id": None,
        "sources": ["src/main.c"],
        "include_dirs": ["include"],
        "defines": [],
        "compile_flags": [],
        "link_flags": [],
        "language_standard": "c11",
        "linker_script": None,
        "build_dir": "build",
        "output_name": "firmware.elf",
    }
    save_project(root, manifest)
    return root, manifest


def import_target_profile(project_root: Path, source_path: str | Path) -> dict[str, Any]:
    profile = validate_target_profile(_read_json(Path(source_path).expanduser()))
    target_dir = project_root / "targets"
    target_dir.mkdir(parents=True, exist_ok=True)
    relative = f"targets/{profile['id']}.json"
    destination = _resolve_project_path(project_root, relative)
    _write_json_atomic(destination, profile)
    manifest_path = project_root / "pytyliki-project.json"
    manifest = validate_project_manifest(_read_json(manifest_path))
    manifest["target_profile"] = relative
    manifest["target_id"] = profile["id"]
    save_project(project_root, manifest)
    return profile


def load_project_target(project_root: Path, manifest: dict[str, Any]) -> dict[str, Any]:
    relative = manifest.get("target_profile")
    if not relative:
        raise WorkbenchError("No processor target is selected. Import a target profile first.")
    profile_path = _resolve_project_path(project_root, relative)
    return validate_target_profile(_read_json(profile_path))


def add_source_file(project_root: Path, manifest: dict[str, Any], relative: str) -> dict[str, Any]:
    source = _validate_relative_path(relative, "source path").as_posix()
    if not source.lower().endswith((".c", ".s", ".asm")):
        raise WorkbenchError("Source file must use .c, .s or .asm")
    if source in manifest["sources"]:
        raise WorkbenchError(f"Source is already in the project: {source}")
    if len(manifest["sources"]) >= MAX_SOURCES:
        raise WorkbenchError(f"Project source limit is {MAX_SOURCES}")
    target = _resolve_project_path(project_root, source)
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists():
        raise WorkbenchError(f"File already exists: {source}")
    target.write_text("/* Add implementation here. */\n", encoding="utf-8", newline="\n")
    manifest["sources"].append(source)
    save_project(project_root, manifest)
    return manifest


def validate_toolchain_profile(data: dict[str, Any]) -> dict[str, Any]:
    if data.get("schema") != TOOLCHAIN_SCHEMA:
        raise WorkbenchError(f"Toolchain schema must be {TOOLCHAIN_SCHEMA}")
    provider_id = _require_string(data.get("id"), "toolchain.id", maximum=64)
    if not ID_PATTERN.fullmatch(provider_id):
        raise WorkbenchError("toolchain.id is invalid")
    compiler = _require_string(data.get("compiler"), "toolchain.compiler", maximum=1024)
    driver = data.get("driver", "gcc-compatible")
    if driver not in ("gcc-compatible", "argv-template"):
        raise WorkbenchError("toolchain.driver must be gcc-compatible or argv-template")
    version_args = _string_list(data.get("version_args", ["--version"]), "toolchain.version_args", maximum_items=32)
    compile_args = data.get("compile_args")
    link_args = data.get("link_args")
    map_args = data.get("map_args")
    if driver == "argv-template":
        compile_args = _string_list(compile_args, "toolchain.compile_args", maximum_items=128)
        link_args = _string_list(link_args, "toolchain.link_args", maximum_items=128)
        if not compile_args or "{source}" not in compile_args or "{object}" not in compile_args:
            raise WorkbenchError("argv-template compile_args must contain {source} and {object}")
        if not link_args or "{objects}" not in link_args or "{output}" not in link_args:
            raise WorkbenchError("argv-template link_args must contain {objects} and {output}")
    else:
        compile_args = _string_list(compile_args, "toolchain.compile_args", maximum_items=128) if compile_args is not None else []
        link_args = _string_list(link_args, "toolchain.link_args", maximum_items=128) if link_args is not None else []
    if map_args is None:
        map_args = ["-Wl,-Map,{map_file}"] if driver == "gcc-compatible" else []
    map_args = _string_list(map_args, "toolchain.map_args", maximum_items=64)
    linker_script_args = _string_list(
        data.get("linker_script_args", ["-T", "{linker_script}"]),
        "toolchain.linker_script_args",
        maximum_items=32,
    )
    target_args = _string_list(data.get("target_args"), "toolchain.target_args", maximum_items=64)
    known_placeholders = {
        "compiler", "linker", "source", "object", "output", "objects",
        "compile_flags", "include_args", "define_args", "link_flags",
        "target_args", "target_triple", "linker_script", "linker_script_args",
        "map_args", "map_file",
    }
    list_placeholders = {
        "objects", "compile_flags", "include_args", "define_args",
        "link_flags", "target_args", "linker_script_args", "map_args",
    }
    for token in target_args:
        if any(item != "target_triple" for item in PLACEHOLDER_PATTERN.findall(token)):
            raise WorkbenchError("toolchain.target_args may only reference {target_triple}")
    for token in linker_script_args:
        if any(item != "linker_script" for item in PLACEHOLDER_PATTERN.findall(token)):
            raise WorkbenchError("toolchain.linker_script_args may only reference {linker_script}")
    for token in map_args:
        if any(item != "map_file" for item in PLACEHOLDER_PATTERN.findall(token)):
            raise WorkbenchError("toolchain.map_args may only reference {map_file}")
    for token in version_args:
        if PLACEHOLDER_PATTERN.search(token):
            raise WorkbenchError("toolchain.version_args cannot contain placeholders")
    for token in compile_args + link_args + map_args + linker_script_args + target_args:
        placeholders = PLACEHOLDER_PATTERN.findall(token)
        for placeholder in placeholders:
            if placeholder not in known_placeholders:
                raise WorkbenchError(f"Unknown toolchain command placeholder: {{{placeholder}}}")
            if placeholder in list_placeholders and token != "{" + placeholder + "}":
                raise WorkbenchError(
                    f"List placeholder {{{placeholder}}} must occupy a complete argument"
                )
    return {
        "schema": TOOLCHAIN_SCHEMA,
        "id": provider_id,
        "name": _require_string(data.get("name", provider_id), "toolchain.name", maximum=128),
        "driver": driver,
        "compiler": compiler,
        "linker": str(data.get("linker", ""))[:1024],
        "version_args": version_args,
        "compile_args": compile_args,
        "link_args": link_args,
        "map_args": map_args,
        "linker_script_args": linker_script_args,
        "target_args": target_args,
        "language_standard_flag": str(data.get("language_standard_flag", "-std={standard}" if driver == "gcc-compatible" else ""))[:256],
        "compile_flags": _string_list(data.get("compile_flags"), "toolchain.compile_flags"),
        "link_flags": _string_list(data.get("link_flags"), "toolchain.link_flags"),
        "timeout_seconds": _checked_integer(data.get("timeout_seconds", DEFAULT_TIMEOUT_SECONDS), "toolchain.timeout_seconds", minimum=1, maximum=3600),
    }


def toolchain_profile_path(project_root: Path) -> Path:
    return project_root / ".pytyliki" / "toolchain.local.json"


def _resolve_executable(value: str) -> str:
    candidate = Path(value).expanduser()
    if candidate.is_file():
        return str(candidate.resolve())
    located = shutil.which(value)
    if located:
        return str(Path(located).resolve())
    raise WorkbenchError(f"Toolchain executable was not found: {value}")


def _run_process(
    argv: list[str],
    cwd: Path,
    timeout_seconds: int,
    cancel_event: threading.Event | None = None,
) -> ProcessResult:
    if not argv or any(not isinstance(arg, str) or "\x00" in arg for arg in argv):
        raise WorkbenchError("External command contains an invalid argument")
    started = time.monotonic()
    try:
        process = subprocess.Popen(
            argv,
            cwd=str(cwd),
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            shell=False,
            creationflags=getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0),
        )
    except OSError as exc:
        raise WorkbenchError(f"Cannot start '{argv[0]}': {exc}") from exc
    stdout_buffer = bytearray()
    stderr_buffer = bytearray()

    def drain(stream: Any, destination: bytearray) -> None:
        while True:
            chunk = stream.read(65536)
            if not chunk:
                return
            remaining = MAX_OUTPUT_BYTES - len(destination)
            if remaining > 0:
                destination.extend(chunk[:remaining])

    out_thread = threading.Thread(target=drain, args=(process.stdout, stdout_buffer), daemon=True)
    err_thread = threading.Thread(target=drain, args=(process.stderr, stderr_buffer), daemon=True)
    out_thread.start()
    err_thread.start()
    deadline = started + timeout_seconds
    timed_out = False
    cancelled = False
    while process.poll() is None:
        if cancel_event is not None and cancel_event.is_set():
            cancelled = True
            process.kill()
            break
        if time.monotonic() >= deadline:
            timed_out = True
            process.kill()
            break
        time.sleep(0.05)
    try:
        process.wait(timeout=5)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait()
    out_thread.join(timeout=5)
    err_thread.join(timeout=5)
    elapsed = time.monotonic() - started
    return ProcessResult(
        tuple(argv),
        process.returncode if process.returncode is not None else -1,
        stdout_buffer.decode("utf-8", errors="replace"),
        stderr_buffer.decode("utf-8", errors="replace"),
        elapsed,
        timed_out,
        cancelled,
    )


def configure_toolchain(
    project_root: Path,
    compiler: str,
    *,
    provider_id: str = "local-gcc",
    name: str = "Local GCC-compatible toolchain",
    linker: str = "",
    driver: str = "gcc-compatible",
) -> dict[str, Any]:
    compiler_path = _resolve_executable(_require_string(compiler, "compiler", maximum=1024))
    profile = validate_toolchain_profile({
        "schema": TOOLCHAIN_SCHEMA,
        "id": provider_id,
        "name": name,
        "driver": driver,
        "compiler": compiler_path,
        "linker": linker,
        "version_args": ["--version"],
    })
    version = _run_process([compiler_path, *profile["version_args"]], project_root, 15)
    version_lines = (version.stdout or version.stderr).splitlines()
    if version.returncode != 0 or version.timed_out or not version_lines:
        detail = version.stderr or version.stdout
        raise WorkbenchError(f"Toolchain version probe failed: {detail[-1000:] or 'compiler returned no version text'}")
    profile["compiler"] = compiler_path
    profile["version"] = version_lines[0][:256]
    _write_json_atomic(toolchain_profile_path(project_root), profile)
    manifest = validate_project_manifest(_read_json(project_root / "pytyliki-project.json"))
    manifest["toolchain_id"] = profile["id"]
    save_project(project_root, manifest)
    return profile


def import_toolchain_profile(project_root: Path, source_path: str | Path) -> dict[str, Any]:
    profile = validate_toolchain_profile(_read_json(Path(source_path).expanduser()))
    profile["compiler"] = _resolve_executable(profile["compiler"])
    if profile.get("linker"):
        profile["linker"] = _resolve_executable(profile["linker"])
    version = _run_process([profile["compiler"], *profile["version_args"]], project_root, 15)
    version_lines = (version.stdout or version.stderr).splitlines()
    if version.returncode != 0 or version.timed_out or not version_lines:
        detail = version.stderr or version.stdout
        raise WorkbenchError(f"Imported toolchain version probe failed: {detail[-1000:] or 'compiler returned no version text'}")
    profile["version"] = version_lines[0][:256]
    _write_json_atomic(toolchain_profile_path(project_root), profile)
    manifest = validate_project_manifest(_read_json(project_root / "pytyliki-project.json"))
    manifest["toolchain_id"] = profile["id"]
    save_project(project_root, manifest)
    return profile


def _expand_arguments(template: Iterable[str], values: dict[str, Any]) -> list[str]:
    expanded: list[str] = []
    for token in template:
        if token.startswith("{") and token.endswith("}") and token[1:-1] in values:
            value = values[token[1:-1]]
            if isinstance(value, list):
                expanded.extend(str(item) for item in value)
            elif value is not None and str(value):
                expanded.append(str(value))
            continue
        replaced = token
        for key, value in values.items():
            if isinstance(value, list):
                if "{" + key + "}" in replaced:
                    raise WorkbenchError(f"Array placeholder {{{key}}} must occupy a complete argument")
                continue
            replaced = replaced.replace("{" + key + "}", "" if value is None else str(value))
        if replaced:
            expanded.append(replaced)
    return expanded


def _build_arguments(
    provider: dict[str, Any],
    *,
    compiler: str,
    linker: str,
    source: str = "",
    obj: str = "",
    output: str = "",
    objects: list[str] | None = None,
    compile_flags: list[str] | None = None,
    include_args: list[str] | None = None,
    define_args: list[str] | None = None,
    link_flags: list[str] | None = None,
    linker_script: str = "",
    map_file: str = "",
    target_triple: str = "",
    phase: str,
) -> list[str]:
    script_args = _expand_arguments(
        provider["linker_script_args"],
        {"linker_script": linker_script},
    ) if linker_script else []
    values: dict[str, Any] = {
        "compiler": compiler,
        "linker": linker,
        "source": source,
        "object": obj,
        "output": output,
        "objects": objects or [],
        "compile_flags": compile_flags or [],
        "include_args": include_args or [],
        "define_args": define_args or [],
        "link_flags": link_flags or [],
        "target_triple": target_triple,
        "target_args": _expand_arguments(
            provider["target_args"],
            {"target_triple": target_triple},
        ) if target_triple else [],
        "linker_script_args": script_args,
        "map_file": map_file,
        "map_args": _expand_arguments(provider["map_args"], {"map_file": map_file}) if map_file else [],
    }
    if phase == "compile":
        template = provider["compile_args"] or [
            "{target_args}", "{compile_flags}", "{include_args}", "{define_args}",
            "-c", "{source}", "-o", "{object}",
        ]
        return [compiler, *_expand_arguments(template, values)]
    template = provider["link_args"] or [
        "{target_args}", "{objects}", "{link_flags}", "{linker_script_args}",
        "{map_args}", "-o", "{output}",
    ]
    return [linker, *_expand_arguments(template, values)]


def parse_gnu_linker_map(path: str | Path) -> list[dict[str, Any]]:
    map_path = Path(path)
    try:
        if map_path.stat().st_size > MAX_MAP_BYTES:
            raise WorkbenchError(f"Linker map exceeds the {MAX_MAP_BYTES}-byte analysis limit")
        lines = map_path.read_text(encoding="utf-8", errors="replace").splitlines()
    except OSError as exc:
        raise WorkbenchError(f"Cannot read linker map: {exc}") from exc
    sections: list[dict[str, Any]] = []
    seen: set[tuple[str, int, int]] = set()
    for line in lines:
        match = SECTION_PATTERN.match(line)
        if not match:
            continue
        name, address, size = match.groups()
        address_value = int(address, 16)
        size_value = int(size, 16)
        key = (name, address_value, size_value)
        if size_value == 0 or key in seen:
            continue
        seen.add(key)
        load_match = LOAD_ADDRESS_PATTERN.search(line)
        load_address = int(load_match.group(1), 16) if load_match else None
        sections.append({
            "name": name,
            "address": address_value,
            "load_address": load_address,
            "size_bytes": size_value,
        })
        if len(sections) > MAX_SECTIONS:
            raise WorkbenchError(f"Linker map contains more than {MAX_SECTIONS} output sections")
    return sections


def analyze_memory(target: dict[str, Any], sections: list[dict[str, Any]]) -> dict[str, Any]:
    regions_report: list[dict[str, Any]] = []
    matched_sections: set[str] = set()
    for region in target["memory_regions"]:
        candidates = [
            section for section in sections
            if any(fnmatch.fnmatchcase(section["name"], pattern) for pattern in region["section_patterns"])
        ]
        region_end = region["origin"] + region["size_bytes"]
        selected: list[dict[str, Any]] = []
        misplaced: list[dict[str, Any]] = []
        for section in candidates:
            address = section["address"]
            load_address = section.get("load_address")
            vma_inside = (
                address >= region["origin"]
                and section["size_bytes"] <= region_end - address
            )
            lma_inside = (
                load_address is not None
                and load_address >= region["origin"]
                and section["size_bytes"] <= region_end - load_address
            )
            located = vma_inside or (
                region["kind"] in ("flash", "rom") and lma_inside
            )
            if located:
                selected.append(section)
            else:
                misplaced.append({
                    "name": section["name"],
                    "address": address,
                    "load_address": load_address,
                    "size_bytes": section["size_bytes"],
                })
        used_sections = sum(item["size_bytes"] for item in selected)
        used_total = used_sections + region["reserved_bytes"]
        capacity = region["size_bytes"]
        regions_report.append({
            "id": region["id"],
            "name": region["name"],
            "kind": region["kind"],
            "origin": region["origin"],
            "capacity_bytes": capacity,
            "section_bytes": used_sections,
            "reserved_bytes": region["reserved_bytes"],
            "used_bytes": used_total,
            "remaining_bytes": max(0, capacity - used_total),
            "usage_percent": (used_total * 100.0 / capacity),
            "accounted": bool(region["section_patterns"]),
            "fits": (used_total <= capacity and not misplaced) if region["section_patterns"] else None,
            "sections": [item["name"] for item in selected],
            "misplaced_sections": misplaced,
        })
        matched_sections.update(item["name"] for item in candidates)
    unmapped = [
        {"name": item["name"], "size_bytes": item["size_bytes"]}
        for item in sections if item["name"] not in matched_sections
    ]
    accounted_regions = [item for item in regions_report if item["accounted"]]
    configured = bool(accounted_regions)
    fits = (
        all(item["fits"] for item in accounted_regions)
        if configured and not unmapped
        else None
    )
    analysis_status = (
        "not_configured" if not configured
        else ("partial" if unmapped else "analyzed")
    )
    return {
        "status": analysis_status,
        "regions": regions_report,
        "unmapped_sections": unmapped,
        "all_regions_fit": fits,
        "section_count": len(sections),
    }


def build_project(
    project_path: str | Path,
    *,
    cancel_event: threading.Event | None = None,
    timeout_seconds: int | None = None,
) -> dict[str, Any]:
    root, manifest = load_project(project_path)
    target = load_project_target(root, manifest)
    provider_path = toolchain_profile_path(root)
    if not provider_path.is_file():
        raise WorkbenchError("No toolchain is configured. Select a compiler executable first.")
    provider = validate_toolchain_profile(_read_json(provider_path))
    compiler = _resolve_executable(provider["compiler"])
    linker = _resolve_executable(provider["linker"]) if provider["linker"] else compiler
    if manifest.get("toolchain_id") != provider["id"]:
        raise WorkbenchError("Project toolchain ID does not match the local provider profile")
    if manifest.get("linker_script"):
        linker_script = _resolve_project_path(root, manifest["linker_script"])
    elif target.get("linker_script"):
        linker_script = _resolve_project_path(root, target["linker_script"])
    else:
        linker_script = None
    if target["freestanding"] and not linker_script:
        raise WorkbenchError("Freestanding target requires a project or target linker_script")
    if linker_script and not linker_script.is_file():
        raise WorkbenchError(f"Linker script does not exist: {linker_script}")

    build_relative = manifest["build_dir"]
    build_dir = _resolve_project_path(root, build_relative)
    object_dir = _resolve_project_path(root, f"{build_relative}/obj")
    output_dir = _resolve_project_path(root, f"{build_relative}/bin")
    output_path = _resolve_project_path(root, f"{build_relative}/bin/{manifest['output_name']}")
    map_relative = f"{build_relative}/bin/{Path(manifest['output_name']).stem}.map"
    map_path = _resolve_project_path(root, map_relative)
    report_path = _resolve_project_path(root, f"{build_relative}/build-report.json")
    object_dir.mkdir(parents=True, exist_ok=True)
    output_dir.mkdir(parents=True, exist_ok=True)
    output_path.unlink(missing_ok=True)
    map_path.unlink(missing_ok=True)
    include_args: list[str] = []
    for include in manifest["include_dirs"]:
        include_path = _resolve_project_path(root, include)
        if not include_path.is_dir():
            raise WorkbenchError(f"Include directory does not exist: {include}")
        include_args.append("-I" + str(include_path))
    define_args = ["-D" + item for item in manifest["defines"]]
    compile_flags = (
        provider["compile_flags"]
        + target["compiler_flags"]
        + manifest["compile_flags"]
    )
    standard_flag = provider.get("language_standard_flag", "")
    if manifest["language_standard"] != "none" and standard_flag:
        standard_flag = standard_flag.replace("{standard}", manifest["language_standard"])
    else:
        standard_flag = ""
    link_flags = provider["link_flags"] + target["linker_flags"] + manifest["link_flags"]
    timeout = timeout_seconds or provider["timeout_seconds"]
    if not 1 <= timeout <= 3600:
        raise WorkbenchError("Build timeout must be between 1 and 3600 seconds")
    report: dict[str, Any] = {
        "schema": "pytyliki.embedded-build-report.v1",
        "project_id": manifest["id"],
        "project_name": manifest["name"],
        "target_id": target["id"],
        "target_architecture": target["architecture"],
        "target_triple": target["triple"],
        "language_standard": manifest["language_standard"],
        "toolchain_id": provider["id"],
        "toolchain_version": provider.get("version", "not recorded"),
        "started_at": datetime.now(timezone.utc).isoformat(),
        "commands": [],
        "steps": [],
        "success": False,
        "artifact": None,
        "memory": {"status": "not_analyzed", "regions": [], "unmapped_sections": []},
    }
    objects: list[str] = []
    for index, source_relative in enumerate(manifest["sources"]):
        source_path = _resolve_project_path(root, source_relative)
        if not source_path.is_file():
            raise WorkbenchError(f"Source file does not exist: {source_relative}")
        digest = hashlib.sha256(source_relative.encode("utf-8")).hexdigest()[:12]
        object_relative = f"{build_relative}/obj/{index:03d}-{digest}.o"
        object_path = _resolve_project_path(root, object_relative)
        object_path.unlink(missing_ok=True)
        source_compile_flags = list(compile_flags)
        if source_path.suffix.lower() == ".c" and standard_flag:
            source_compile_flags.append(standard_flag)
        argv = _build_arguments(
            provider, compiler=compiler, linker=linker,
            source=str(source_path), obj=str(object_path),
            target_triple=target["triple"],
            compile_flags=source_compile_flags, include_args=include_args,
            define_args=define_args, phase="compile",
        )
        result = _run_process(argv, root, timeout, cancel_event)
        report["commands"].append(list(result.argv))
        report["steps"].append({
            "phase": "compile",
            "source": source_relative,
            "returncode": result.returncode,
            "elapsed_seconds": round(result.elapsed_seconds, 6),
            "timed_out": result.timed_out,
            "cancelled": result.cancelled,
            "stdout": result.stdout,
            "stderr": result.stderr,
        })
        if result.returncode != 0 or result.timed_out or result.cancelled or not object_path.is_file():
            report["failure"] = f"Compilation failed for {source_relative}"
            break
        objects.append(str(object_path))
    if len(objects) == len(manifest["sources"]) and objects:
        map_args = provider["map_args"]
        effective_provider = dict(provider)
        if not map_args:
            effective_provider["map_args"] = []
        argv = _build_arguments(
            effective_provider, compiler=compiler, linker=linker,
            output=str(output_path), objects=objects, link_flags=link_flags,
            target_triple=target["triple"],
            linker_script=str(linker_script) if linker_script else "",
            map_file=str(map_path), phase="link",
        )
        result = _run_process(argv, root, timeout, cancel_event)
        report["commands"].append(list(result.argv))
        report["steps"].append({
            "phase": "link",
            "returncode": result.returncode,
            "elapsed_seconds": round(result.elapsed_seconds, 6),
            "timed_out": result.timed_out,
            "cancelled": result.cancelled,
            "stdout": result.stdout,
            "stderr": result.stderr,
        })
        if result.returncode == 0 and not result.timed_out and not result.cancelled and output_path.is_file():
            report["success"] = True
            digest = hashlib.sha256()
            with output_path.open("rb") as artifact_stream:
                for chunk in iter(lambda: artifact_stream.read(1024 * 1024), b""):
                    digest.update(chunk)
            report["artifact"] = {
                "path": output_path.relative_to(root).as_posix(),
                "size_bytes": output_path.stat().st_size,
                "sha256": digest.hexdigest(),
            }
            if map_path.is_file():
                try:
                    sections = parse_gnu_linker_map(map_path)
                    if sections:
                        report["memory"] = analyze_memory(target, sections)
                    else:
                        report["memory"] = {
                            "status": "map_unrecognized",
                            "regions": [],
                            "unmapped_sections": [],
                            "all_regions_fit": None,
                            "section_count": 0,
                        }
                except WorkbenchError as exc:
                    report["memory"] = {
                        "status": "analysis_error",
                        "error": str(exc),
                        "regions": [],
                        "unmapped_sections": [],
                        "all_regions_fit": None,
                        "section_count": 0,
                    }
            else:
                report["memory"] = {
                    "status": "map_unavailable",
                    "regions": [],
                    "unmapped_sections": [],
                    "all_regions_fit": None,
                    "section_count": 0,
                }
        else:
            report["failure"] = "Link step failed or did not produce the expected artifact"
    report["finished_at"] = datetime.now(timezone.utc).isoformat()
    report["duration_seconds"] = round(
        sum(step["elapsed_seconds"] for step in report["steps"]), 6
    )
    _write_json_atomic(report_path, report)
    return report


def provider_profile_example(compiler: str) -> dict[str, Any]:
    """Return a minimal importable GCC-compatible toolchain profile."""
    return {
        "schema": TOOLCHAIN_SCHEMA,
        "id": "custom-gcc-compatible",
        "name": "Custom GCC-compatible compiler",
        "driver": "gcc-compatible",
        "compiler": compiler,
        "linker": "",
        "version_args": ["--version"],
        "compile_flags": [],
        "link_flags": [],
        "timeout_seconds": DEFAULT_TIMEOUT_SECONDS,
    }
