"""Bounded IGG1 compiler and verifier for Illidia Stage Omega.

This module creates and verifies a compact, content-addressed compatibility graph.
It does not execute binaries, load providers, install runtimes, create namespaces,
apply cgroups, inject eBPF, or claim that an RPR policy has been executed.
"""
from __future__ import annotations

import hashlib
import hmac
import json
import mmap
import os
import stat
import struct
import tempfile
from collections import deque
from pathlib import Path
from typing import Any, Callable

IGG_MAGIC = b"IGG1"
IGG_VERSION = 1
IGG_SCHEMA = "dak.illidia-igg.v1"
MAX_GRAPH_BYTES = 8 * 1024 * 1024
MAX_NODES = 4096
MAX_EDGES = 16384
MAX_STRING_TABLE_BYTES = 1024 * 1024
MAX_PACT_BYTES = 1024 * 1024
MAX_EXECUTABLE_BYTES = 8 * 1024 * 1024 * 1024

# magic, version, node_count, edge_count, node_offset, edge_offset,
# string_table_offset, pact_offset, BLAKE3(body)
_HEADER = struct.Struct("<4sIIIIIII32s")
# id, kind, flags, reserved, name_offset, metadata_offset, feature_flags
_NODE = struct.Struct("<IBBHIIQ")
_EDGE = struct.Struct("<II")

_NODE_KINDS = {
    "binary": 1,
    "sysroot": 2,
    "shim": 3,
    "resource": 4,
    "pact-gate": 5,
    "sandbox": 6,
}
_NODE_KIND_NAMES = {value: key for key, value in _NODE_KINDS.items()}
_NODE_FLAG_OPTIONAL = 0x01
_NODE_FLAG_LAZY_LOAD = 0x02
_NODE_FLAG_REQUIRED = 0x04
_ALLOWED_NODE_FLAGS = _NODE_FLAG_OPTIONAL | _NODE_FLAG_LAZY_LOAD | _NODE_FLAG_REQUIRED


class IllidiaFabricError(ValueError):
    """An IGG graph, RPR pact, or filesystem boundary was rejected."""


def _digest(data: bytes) -> bytes:
    """Return a BLAKE3-256 digest; never silently substitute another hash."""
    try:
        from blake3 import blake3
    except ImportError as error:
        raise IllidiaFabricError(
            'BLAKE3 support is optional; install with: '
            'python -m pip install ".[illidia-fabric]"'
        ) from error
    return blake3(data).digest(length=32)


def _regular_file(value: str | Path, *, label: str, limit: int) -> tuple[Path, os.stat_result]:
    path = Path(value).expanduser()
    try:
        if path.is_symlink():
            raise IllidiaFabricError(f"{label} must not be a symbolic link")
        resolved = path.resolve(strict=True)
        metadata = resolved.stat()
    except OSError as error:
        raise IllidiaFabricError(f"cannot access {label}: {path}: {error}") from error
    if not stat.S_ISREG(metadata.st_mode):
        raise IllidiaFabricError(f"{label} must be a regular file")
    if metadata.st_size <= 0 or metadata.st_size > limit:
        raise IllidiaFabricError(f"{label} size is outside the accepted range")
    return resolved, metadata


def _sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    try:
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
    except OSError as error:
        raise IllidiaFabricError(f"cannot hash executable: {error}") from error
    return digest.hexdigest()


def _safe_json(value: dict[str, Any]) -> str:
    try:
        rendered = json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    except (TypeError, ValueError) as error:
        raise IllidiaFabricError(f"node metadata is not serializable: {error}") from error
    if "\x00" in rendered or len(rendered.encode("utf-8")) > 16 * 1024:
        raise IllidiaFabricError("node metadata exceeds its bounded representation")
    return rendered


def _encode_string_table(nodes: list[dict[str, Any]]) -> tuple[bytes, list[tuple[int, int]]]:
    table = bytearray()
    offsets: list[tuple[int, int]] = []
    for node in nodes:
        name = node["name"].encode("utf-8")
        metadata = _safe_json(node["metadata"]).encode("utf-8")
        if not name or b"\x00" in name or len(name) > 255:
            raise IllidiaFabricError("node name is empty or exceeds 255 UTF-8 bytes")
        if b"\x00" in metadata:
            raise IllidiaFabricError("node metadata contains a NUL byte")
        name_offset = len(table)
        table.extend(name)
        table.append(0)
        metadata_offset = len(table)
        table.extend(metadata)
        table.append(0)
        if len(table) > MAX_STRING_TABLE_BYTES:
            raise IllidiaFabricError("IGG string table exceeds 1 MiB")
        offsets.append((name_offset, metadata_offset))
    return bytes(table), offsets


def _atomic_write(destination: Path, payload: bytes) -> None:
    parent = destination.parent
    if not parent.exists() or not parent.is_dir():
        raise IllidiaFabricError("IGG output parent directory must already exist")
    if destination.is_symlink():
        raise IllidiaFabricError("IGG output must not be a symbolic link")
    if destination.exists() and not destination.is_file():
        raise IllidiaFabricError("IGG output must be a regular file")
    temporary_name: str | None = None
    try:
        descriptor, temporary_name = tempfile.mkstemp(
            prefix=f".{destination.name}.", suffix=".tmp", dir=str(parent)
        )
        try:
            if hasattr(os, "fchmod"):
                os.fchmod(descriptor, 0o600)
            with os.fdopen(descriptor, "wb") as stream:
                stream.write(payload)
                stream.flush()
                os.fsync(stream.fileno())
        except Exception:
            try:
                os.close(descriptor)
            except OSError:
                pass
            raise
        os.replace(temporary_name, destination)
        temporary_name = None
        if os.name != "nt":
            directory_fd = os.open(parent, os.O_RDONLY)
            try:
                os.fsync(directory_fd)
            finally:
                os.close(directory_fd)
    except OSError as error:
        raise IllidiaFabricError(f"cannot atomically write IGG graph: {error}") from error
    finally:
        if temporary_name is not None:
            try:
                os.unlink(temporary_name)
            except FileNotFoundError:
                pass


def _build_graph_records(info: dict[str, Any], executable_sha256: str, pact: bytes,
                         pact_sha256: str) -> tuple[list[dict[str, Any]], list[tuple[int, int]]]:
    binary_format = str(info.get("format", ""))
    architecture = str(info.get("architecture", ""))
    if binary_format not in {"ELF32", "ELF64", "PE32", "PE32+"}:
        raise IllidiaFabricError(f"unsupported executable format for IGG: {binary_format!r}")
    if not architecture or len(architecture) > 32:
        raise IllidiaFabricError("executable inspector returned an invalid architecture")

    native_elf = binary_format.startswith("ELF")
    binary_intents = ["PROCESS_EXEC", "POSIX_ABI" if native_elf else "WIN32_API"]
    nodes: list[dict[str, Any]] = [
        {
            "id": 1,
            "kind": "binary",
            "name": Path(str(info.get("path", "game"))).name or "game",
            "flags": _NODE_FLAG_REQUIRED,
            "feature_flags": 0,
            "metadata": {
                "format": binary_format,
                "architecture": architecture,
                "machine": str(info.get("machine", "unknown")),
                "file_size_bytes": int(info.get("file_size_bytes", 0)),
                "sha256": executable_sha256,
                "analysis": "bounded-header-only",
                "intent_layer": "L0",
                "intents": binary_intents,
            },
        },
        {
            "id": 2,
            "kind": "sandbox",
            "name": "mandatory-session-isolation",
            "flags": _NODE_FLAG_REQUIRED,
            "feature_flags": 0,
            "metadata": {
                "required": True,
                "state": "not-integrated",
                "enforcement": "not-claimed",
                "policy": "unprivileged-launcher-does-not-create-sandbox",
            },
        },
        {
            "id": 3,
            "kind": "pact-gate",
            "name": "embedded-rpr-pact",
            "flags": _NODE_FLAG_REQUIRED,
            "feature_flags": 0,
            "metadata": {
                "schema": "dak.illidia-behavioral-pact.v1",
                "sha256": pact_sha256,
                "bytes": len(pact),
                "reaper_verified": False,
                "state": "embedded-not-evaluated",
            },
        },
    ]
    edges: list[tuple[int, int]] = [(1, 2), (1, 3)]

    if native_elf:
        nodes.append({
            "id": 4,
            "kind": "sysroot",
            "name": "host-native-abi",
            "flags": _NODE_FLAG_REQUIRED,
            "feature_flags": 0,
            "metadata": {
                "abi": "host-provided",
                "architecture": architecture,
                "state": "external-host-dependency",
                "libraries_verified": False,
            },
        })
        edges.append((1, 4))
    else:
        nodes.extend([
            {
                "id": 4,
                "kind": "shim",
                "name": "duckbridge-provider-plan",
                "flags": _NODE_FLAG_REQUIRED,
                "feature_flags": 0,
                "metadata": {
                    "intent_layer": "L2",
                    "provider_registry": "DuckBridge",
                    "state": "plan-only",
                    "symbol_imports_extracted": False,
                    "thunk_resolution_performed": False,
                },
            },
            {
                "id": 5,
                "kind": "sysroot",
                "name": "windows-runtime-sysroot",
                "flags": _NODE_FLAG_REQUIRED,
                "feature_flags": 0,
                "metadata": {
                    "abi": "Win32" if binary_format == "PE32" else "Win64",
                    "state": "external-runtime-required",
                    "libraries_verified": False,
                },
            },
        ])
        edges.extend([(1, 4), (4, 5)])

    return nodes, edges


def compile_graph(
    executable: str | Path,
    output: str | Path,
    *,
    pact_path: str | Path,
    inspector: Callable[[str | Path], dict[str, Any]] | None = None,
) -> dict[str, Any]:
    """Compile a PE/ELF header and explicit RPR sidecar into a deterministic IGG1 file."""
    source, source_stat = _regular_file(
        executable, label="executable", limit=MAX_EXECUTABLE_BYTES
    )
    pact_file, pact_stat = _regular_file(
        pact_path, label="RPR pact", limit=MAX_PACT_BYTES
    )
    if pact_stat.st_size > MAX_PACT_BYTES:
        raise IllidiaFabricError("RPR pact exceeds 1 MiB")
    try:
        with pact_file.open("rb") as stream:
            pact_bytes = stream.read(MAX_PACT_BYTES + 1)
        if len(pact_bytes) > MAX_PACT_BYTES:
            raise IllidiaFabricError("RPR pact exceeds 1 MiB")
        pact_bytes.decode("utf-8")
        pact_after = pact_file.stat()
    except (OSError, UnicodeError) as error:
        raise IllidiaFabricError(f"RPR pact must be readable UTF-8 text: {error}") from error
    if (pact_after.st_size, pact_after.st_mtime_ns) != (pact_stat.st_size, pact_stat.st_mtime_ns):
        raise IllidiaFabricError("RPR pact changed while its content was being read")
    if b"\x00" in pact_bytes:
        raise IllidiaFabricError("RPR pact must not contain NUL bytes")
    if not pact_bytes.strip():
        raise IllidiaFabricError("RPR pact must not be empty")

    if inspector is None:
        from .illidia import inspect_executable
        inspector = inspect_executable
    try:
        info = inspector(source)
    except Exception as error:
        raise IllidiaFabricError(f"executable inspection failed: {error}") from error
    if not isinstance(info, dict):
        raise IllidiaFabricError("executable inspector must return a metadata object")
    if not isinstance(info.get("file_size_bytes", source_stat.st_size), int):
        raise IllidiaFabricError("executable inspector returned an invalid file size")
    if info.get("file_size_bytes", source_stat.st_size) != source_stat.st_size:
        raise IllidiaFabricError("executable changed while its IGG metadata was being collected")
    executable_sha256 = _sha256_file(source)
    after_hash = source.stat()
    if (after_hash.st_size, after_hash.st_mtime_ns) != (
        source_stat.st_size, source_stat.st_mtime_ns
    ):
        raise IllidiaFabricError("executable changed while its IGG digest was being computed")
    pact_sha256 = hashlib.sha256(pact_bytes).hexdigest()
    nodes, edges = _build_graph_records(info, executable_sha256, pact_bytes, pact_sha256)
    string_table, string_offsets = _encode_string_table(nodes)

    node_offset = _HEADER.size
    edge_offset = node_offset + len(nodes) * _NODE.size
    strings_offset = edge_offset + len(edges) * _EDGE.size
    pact_offset = strings_offset + len(string_table)

    node_bytes = bytearray()
    for node, (name_offset, metadata_offset) in zip(nodes, string_offsets, strict=True):
        node_bytes.extend(_NODE.pack(
            node["id"], _NODE_KINDS[node["kind"]], node["flags"], 0,
            name_offset, metadata_offset, node["feature_flags"],
        ))
    edge_bytes = b"".join(_EDGE.pack(source_id, dependency_id)
                          for source_id, dependency_id in edges)
    body = bytes(node_bytes) + edge_bytes + string_table + pact_bytes
    if _HEADER.size + len(body) > MAX_GRAPH_BYTES:
        raise IllidiaFabricError("compiled IGG graph exceeds 8 MiB")
    graph_digest = _digest(body)
    header = _HEADER.pack(
        IGG_MAGIC, IGG_VERSION, len(nodes), len(edges),
        node_offset, edge_offset, strings_offset, pact_offset, graph_digest,
    )
    graph = header + body

    destination = Path(output).expanduser()
    if destination.is_symlink():
        raise IllidiaFabricError("IGG output must not be a symbolic link")
    protected_paths = (source, pact_file)
    try:
        if destination.resolve(strict=False) in protected_paths:
            raise IllidiaFabricError("IGG output must not overwrite the executable or RPR pact")
        if destination.exists() and any(
            os.path.samefile(destination, protected) for protected in protected_paths
        ):
            raise IllidiaFabricError("IGG output must not overwrite the executable or RPR pact")
    except OSError as error:
        raise IllidiaFabricError(f"cannot validate IGG output path: {error}") from error
    _atomic_write(destination, graph)
    verified = inspect_graph(destination)
    return {
        "schema": IGG_SCHEMA,
        "status": "compiled-and-structurally-verified",
        "graph": str(destination.resolve()),
        "bytes": len(graph),
        "nodes": len(nodes),
        "edges": len(edges),
        "content_hash": graph_digest.hex(),
        "hash_algorithm": "BLAKE3-256",
        "source_sha256": executable_sha256,
        "pact_sha256": pact_sha256,
        "verification": verified,
        "signature_verified": False,
        "reaper_pact_evaluated": False,
        "execution_performed": False,
        "launch_eligible": False,
    }


def _read_string(table: bytes, offset: int, *, label: str) -> str:
    if offset < 0 or offset >= len(table):
        raise IllidiaFabricError(f"{label} offset is outside the IGG string table")
    end = table.find(b"\x00", offset)
    if end < 0:
        raise IllidiaFabricError(f"{label} is not NUL-terminated")
    try:
        value = table[offset:end].decode("utf-8")
    except UnicodeError as error:
        raise IllidiaFabricError(f"{label} is not valid UTF-8") from error
    if not value:
        raise IllidiaFabricError(f"{label} must not be empty")
    return value


def _verify_acyclic(node_ids: set[int], edges: list[tuple[int, int]]) -> None:
    adjacency: dict[int, list[int]] = {node_id: [] for node_id in node_ids}
    indegree = {node_id: 0 for node_id in node_ids}
    for source_id, dependency_id in edges:
        if source_id == dependency_id:
            raise IllidiaFabricError("IGG dependency graph contains a self-cycle")
        if source_id not in node_ids or dependency_id not in node_ids:
            raise IllidiaFabricError("IGG edge references an unknown node")
        adjacency[source_id].append(dependency_id)
        indegree[dependency_id] += 1

    ready = deque(node_id for node_id, degree in indegree.items() if degree == 0)
    visited = 0
    while ready:
        node_id = ready.popleft()
        visited += 1
        for dependency_id in adjacency[node_id]:
            indegree[dependency_id] -= 1
            if indegree[dependency_id] == 0:
                ready.append(dependency_id)
    if visited != len(node_ids):
        raise IllidiaFabricError("IGG dependency graph contains a cycle")


def _verify_reachable(root_id: int, node_ids: set[int],
                      edges: list[tuple[int, int]]) -> None:
    adjacency: dict[int, list[int]] = {node_id: [] for node_id in node_ids}
    for source_id, dependency_id in edges:
        adjacency[source_id].append(dependency_id)
    visited: set[int] = set()
    pending = [root_id]
    while pending:
        node_id = pending.pop()
        if node_id in visited:
            continue
        visited.add(node_id)
        pending.extend(adjacency[node_id])
    if visited != node_ids:
        raise IllidiaFabricError("IGG contains nodes unreachable from its binary root")


def inspect_graph(value: str | Path) -> dict[str, Any]:
    """Verify an IGG1 file without executing it or evaluating its pact."""
    graph_path, metadata = _regular_file(
        value, label="IGG graph", limit=MAX_GRAPH_BYTES
    )
    if metadata.st_size < _HEADER.size:
        raise IllidiaFabricError("IGG graph is shorter than its fixed header")

    try:
        with graph_path.open("rb") as stream:
            with mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as mapped:
                if len(mapped) < _HEADER.size:
                    raise IllidiaFabricError("IGG graph changed or became truncated while opening")
                header = _HEADER.unpack(mapped[:_HEADER.size])
                (magic, version, node_count, edge_count, node_offset,
                 edge_offset, strings_offset, pact_offset, expected_digest) = header
                if magic != IGG_MAGIC or version != IGG_VERSION:
                    raise IllidiaFabricError("unsupported IGG magic or version")
                if not 1 <= node_count <= MAX_NODES or not 0 <= edge_count <= MAX_EDGES:
                    raise IllidiaFabricError("IGG node or edge count exceeds its bound")
                expected_node_offset = _HEADER.size
                expected_edge_offset = expected_node_offset + node_count * _NODE.size
                expected_strings_offset = expected_edge_offset + edge_count * _EDGE.size
                if (node_offset, edge_offset, strings_offset) != (
                    expected_node_offset, expected_edge_offset, expected_strings_offset
                ):
                    raise IllidiaFabricError("IGG table offsets are inconsistent")
                minimum_pact_offset = strings_offset
                if pact_offset < minimum_pact_offset or pact_offset > len(mapped):
                    raise IllidiaFabricError("IGG pact offset is outside the file")
                if pact_offset - strings_offset > MAX_STRING_TABLE_BYTES:
                    raise IllidiaFabricError("IGG string table exceeds 1 MiB")
                pact_size = len(mapped) - pact_offset
                if not 1 <= pact_size <= MAX_PACT_BYTES:
                    raise IllidiaFabricError("IGG embedded RPR pact has an invalid size")

                body = mapped[_HEADER.size:]
                actual_digest = _digest(body)
                if not hmac.compare_digest(expected_digest, actual_digest):
                    raise IllidiaFabricError("IGG BLAKE3 content hash mismatch")

                node_records: list[dict[str, Any]] = []
                node_ids: set[int] = set()
                strings = bytes(mapped[strings_offset:pact_offset])
                string_starts: set[int] = set()
                string_cursor = 0
                while string_cursor < len(strings):
                    string_end = strings.find(b"\x00", string_cursor)
                    if string_end < 0 or string_end == string_cursor:
                        raise IllidiaFabricError("IGG string table contains an empty or unterminated entry")
                    string_starts.add(string_cursor)
                    string_cursor = string_end + 1
                if string_cursor != len(strings):
                    raise IllidiaFabricError("IGG string table boundaries are inconsistent")
                for index in range(node_count):
                    start = node_offset + index * _NODE.size
                    (node_id, kind_id, flags, reserved, name_offset,
                     metadata_offset, feature_flags) = _NODE.unpack(
                        mapped[start:start + _NODE.size]
                    )
                    if node_id == 0 or node_id in node_ids:
                        raise IllidiaFabricError("IGG node IDs must be nonzero and unique")
                    if kind_id not in _NODE_KIND_NAMES:
                        raise IllidiaFabricError("IGG contains an unknown node kind")
                    if reserved != 0 or flags & ~_ALLOWED_NODE_FLAGS:
                        raise IllidiaFabricError("IGG node contains unsupported flags")
                    if name_offset not in string_starts or metadata_offset not in string_starts:
                        raise IllidiaFabricError("IGG node string offsets must reference entry boundaries")
                    name = _read_string(strings, name_offset, label="node name")
                    metadata_text = _read_string(strings, metadata_offset, label="node metadata")
                    try:
                        node_metadata = json.loads(metadata_text)
                    except json.JSONDecodeError as error:
                        raise IllidiaFabricError("IGG node metadata is invalid JSON") from error
                    if not isinstance(node_metadata, dict):
                        raise IllidiaFabricError("IGG node metadata must be an object")
                    node_ids.add(node_id)
                    node_records.append({
                        "id": node_id,
                        "kind": _NODE_KIND_NAMES[kind_id],
                        "name": name,
                        "flags": flags,
                        "feature_flags": feature_flags,
                        "metadata": node_metadata,
                    })

                edge_records: list[tuple[int, int]] = []
                seen_edges: set[tuple[int, int]] = set()
                for index in range(edge_count):
                    start = edge_offset + index * _EDGE.size
                    edge = _EDGE.unpack(mapped[start:start + _EDGE.size])
                    if edge in seen_edges:
                        raise IllidiaFabricError("IGG contains a duplicate dependency edge")
                    seen_edges.add(edge)
                    edge_records.append(edge)
                _verify_acyclic(node_ids, edge_records)

                kinds = [node["kind"] for node in node_records]
                if kinds.count("binary") != 1:
                    raise IllidiaFabricError("IGG must contain exactly one binary root")
                if kinds.count("sandbox") != 1 or kinds.count("pact-gate") != 1:
                    raise IllidiaFabricError("IGG must contain one mandatory sandbox and pact gate")
                binary_node = next(node for node in node_records if node["kind"] == "binary")
                sandbox_node = next(node for node in node_records if node["kind"] == "sandbox")
                pact_node = next(node for node in node_records if node["kind"] == "pact-gate")
                if not sandbox_node["flags"] & _NODE_FLAG_REQUIRED or not pact_node["flags"] & _NODE_FLAG_REQUIRED:
                    raise IllidiaFabricError("IGG sandbox and pact gates must be marked required")
                root_id = binary_node["id"]
                if (root_id, sandbox_node["id"]) not in seen_edges or (root_id, pact_node["id"]) not in seen_edges:
                    raise IllidiaFabricError("IGG binary root must depend on both mandatory gates")
                _verify_reachable(root_id, node_ids, edge_records)
                pact_bytes = bytes(mapped[pact_offset:])
                try:
                    pact_bytes.decode("utf-8")
                except UnicodeError as error:
                    raise IllidiaFabricError("embedded RPR pact is not valid UTF-8") from error
                pact_metadata = pact_node["metadata"]
                expected_pact_sha256 = pact_metadata.get("sha256")
                actual_pact_sha256 = hashlib.sha256(pact_bytes).hexdigest()
                if not isinstance(expected_pact_sha256, str) or not hmac.compare_digest(
                    expected_pact_sha256, actual_pact_sha256
                ):
                    raise IllidiaFabricError("embedded RPR pact SHA-256 does not match its pact-gate metadata")
                binary_metadata = binary_node["metadata"]
                executable_sha256 = binary_metadata.get("sha256")
                if (not isinstance(executable_sha256, str) or len(executable_sha256) != 64
                        or any(character not in "0123456789abcdef" for character in executable_sha256)):
                    raise IllidiaFabricError("IGG binary root has an invalid executable SHA-256")
    except OSError as error:
        raise IllidiaFabricError(f"cannot map IGG graph: {error}") from error

    return {
        "schema": IGG_SCHEMA,
        "status": "verified",
        "graph": str(graph_path),
        "bytes": metadata.st_size,
        "version": version,
        "nodes": node_records,
        "edges": [{"source": source_id, "dependency": dependency_id}
                  for source_id, dependency_id in edge_records],
        "content_hash": actual_digest.hex(),
        "hash_algorithm": "BLAKE3-256",
        "dag_acyclic": True,
        "embedded_pact_bytes": len(pact_bytes),
        "signature_verified": False,
        "reaper_pact_evaluated": False,
        "runtime_probe_performed": False,
        "kernel_monitoring_active": False,
        "sandbox_enforced": False,
        "execution_performed": False,
        "launch_eligible": False,
    }
