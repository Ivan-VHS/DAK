"""Native launcher and read-only workflow bridge for the Reaper source checkout.

Dak does not import Reaper into the OS process. It discovers the pinned
specialist repository and invokes its Python CLI with an explicit argument
vector, bounded output, a timeout and no shell interpretation.
"""
from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

MAX_OUTPUT_CHARS = 1_000_000
MAX_APPLICATION_INPUT_BYTES = 4 * 1024 * 1024
MAX_APPLICATION_OUTPUT_BYTES = 16 * 1024 * 1024
COMMAND_TIMEOUT_SECONDS = 30
JORA_TIMEOUT_SECONDS = 120
SOURCE_SUFFIXES = {".rpr", ".most"}
APPLICATION_ID_CHARS = frozenset("abcdefghijklmnopqrstuvwxyz0123456789_")


class ReaperIntegrationError(ValueError):
    """Raised when the Reaper checkout or a selected source file is invalid."""


class ReaperWorkbench:
    def __init__(
        self,
        repository_root: str | Path | None = None,
        *,
        python_executable: str | None = None,
    ) -> None:
        self.python_executable = python_executable or sys.executable
        self.repository_root = self._find_repository(repository_root)

    @staticmethod
    def _is_repository(path: Path) -> bool:
        return (
            path.is_dir()
            and (path / "pyproject.toml").is_file()
            and (path / "reaper" / "__main__.py").is_file()
            and (path / "reaper" / "cli.py").is_file()
        )

    @classmethod
    def _validated_repository(cls, candidate: str | Path) -> Path | None:
        try:
            resolved = Path(candidate).expanduser().resolve(strict=True)
        except OSError:
            return None
        return resolved if cls._is_repository(resolved) else None

    @classmethod
    def _find_repository(cls, explicit: str | Path | None) -> Path | None:
        # Explicit configuration is authoritative. Never silently switch to a
        # different checkout when a caller supplied a missing or invalid path.
        if explicit is not None:
            return cls._validated_repository(explicit)

        configured = os.environ.get("DAK_REAPER_ROOT")
        if configured:
            return cls._validated_repository(configured)

        module_path = Path(__file__).resolve()
        package_root = next(
            (ancestor for ancestor in module_path.parents if (ancestor / ".gitmodules").is_file()),
            module_path.parents[4] if len(module_path.parents) > 4 else module_path.parents[2],
        )
        candidates = (
            # Prefer the managed Reaper ecosystem checkout. The projects/reaper
            # tree is a compatibility snapshot and may lag the live language.
            package_root / "ecosystem" / "Reaper",
            package_root / "federation" / "Reaper",
            Path.cwd() / "ecosystem" / "Reaper",
            Path.cwd() / "federation" / "Reaper",
            package_root / "projects" / "reaper",
            Path.cwd() / "projects" / "reaper",
            Path.cwd(),
        )

        seen: set[Path] = set()
        for candidate in candidates:
            try:
                resolved = candidate.resolve(strict=True)
            except OSError:
                continue
            if resolved in seen:
                continue
            seen.add(resolved)
            if cls._is_repository(resolved):
                return resolved
        return None

    @property
    def available(self) -> bool:
        return self.repository_root is not None

    def inspect(self) -> dict[str, Any]:
        root = self.repository_root
        if root is None:
            return {
                "schema": "dakos.reaper-workbench.v1",
                "available": False,
                "status": "not_found",
                "repository": None,
                "python": self.python_executable,
                "capabilities": [],
                "message": (
                    "Reaper source checkout was not found. Initialize the "
                    "projects/reaper submodule or set DAK_REAPER_ROOT."
                ),
            }

        typecheck_file = root / "reaper" / "typecheck.py"
        cli_file = root / "reaper" / "cli.py"
        try:
            cli_source = cli_file.read_text(encoding="utf-8")
        except (OSError, UnicodeError):
            cli_source = ""

        capabilities = ["reference_runtime", "cli"]
        if (root / "reaper" / "desktop.py").is_file():
            capabilities.append("native_studio")
        if typecheck_file.is_file() and '"typecheck"' in cli_source:
            capabilities.append("static_typecheck")
        if (root / "reaper" / "native_compiler.py").is_file():
            capabilities.append("native_aot_subset")
        jora_source = root / "reaper" / "jora.py"
        jora_quality_source = root / "reaper" / "jora_quality.py"
        try:
            jora_cli_source = jora_source.read_text(encoding="utf-8")
        except (OSError, UnicodeError):
            jora_cli_source = ""
        if jora_source.is_file() and 'arguments[0] == "jora"' in cli_source:
            capabilities.append("jora_app_factory")
            if (
                jora_quality_source.is_file()
                and 'in {"audit", "repair"}' in jora_cli_source
            ):
                capabilities.append("jora_completeness_engine")

        return {
            "schema": "dakos.reaper-workbench.v1",
            "available": True,
            "status": "ready",
            "repository": str(root),
            "python": self.python_executable,
            "capabilities": capabilities,
            "message": "Reaper is available as a local Dak developer tool.",
        }

    def _require_repository(self) -> Path:
        if self.repository_root is None or not self._is_repository(self.repository_root):
            raise ReaperIntegrationError(
                "Reaper checkout is unavailable; initialize projects/reaper or set DAK_REAPER_ROOT"
            )
        return self.repository_root

    @staticmethod
    def _source_path(source: str | Path) -> Path:
        path = Path(source).expanduser()
        if path.is_symlink():
            raise ReaperIntegrationError("source files selected for checking must not be symbolic links")
        try:
            resolved = path.resolve(strict=True)
        except OSError as error:
            raise ReaperIntegrationError(f"cannot open Reaper source file: {error}") from error
        if not resolved.is_file() or resolved.suffix.lower() not in SOURCE_SUFFIXES:
            raise ReaperIntegrationError("select an existing .rpr or .most source file")
        return resolved

    def _run(
        self,
        arguments: list[str],
        *,
        timeout: int = COMMAND_TIMEOUT_SECONDS,
        input_text: str | None = None,
    ) -> dict[str, Any]:
        root = self._require_repository()
        command = [self.python_executable, "-m", "reaper", *arguments]
        try:
            completed = subprocess.run(
                command,
                cwd=root,
                capture_output=True,
                input=input_text,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=timeout,
                shell=False,
                check=False,
            )
        except subprocess.TimeoutExpired as error:
            raise ReaperIntegrationError(
                f"Reaper command exceeded the {timeout}-second time limit"
            ) from error
        except OSError as error:
            raise ReaperIntegrationError(f"cannot start Reaper: {error}") from error

        stdout = (completed.stdout or "")[:MAX_OUTPUT_CHARS]
        stderr = (completed.stderr or "")[:MAX_OUTPUT_CHARS]
        payload: Any = None
        if stdout.strip():
            try:
                payload = json.loads(stdout)
            except json.JSONDecodeError:
                payload = None
        return {
            "ok": completed.returncode == 0,
            "exit_code": completed.returncode,
            "command": command,
            "stdout": stdout,
            "stderr": stderr,
            "result": payload,
            "truncated": len(completed.stdout or "") > MAX_OUTPUT_CHARS
            or len(completed.stderr or "") > MAX_OUTPUT_CHARS,
        }

    def check(self, source: str | Path) -> dict[str, Any]:
        path = self._source_path(source)
        return self._run(["--check", "--json", str(path)])

    def typecheck(self, source: str | Path) -> dict[str, Any]:
        path = self._source_path(source)
        state = self.inspect()
        if "static_typecheck" not in state["capabilities"]:
            raise ReaperIntegrationError(
                "this Reaper checkout predates the integrated static type checker; update the projects/reaper submodule"
            )
        return self._run(["typecheck", str(path), "--json"])


    def application_catalog(self) -> dict[str, Any]:
        """Read the installed first-party app manifest without executing handlers."""
        root = self._require_repository()
        manifest_path = root / "reaper" / "apps" / "manifest.json"
        if manifest_path.is_symlink():
            raise ReaperIntegrationError("Reaper application manifest must not be a symbolic link")
        try:
            if not manifest_path.is_file() or manifest_path.stat().st_size > MAX_APPLICATION_INPUT_BYTES:
                raise ReaperIntegrationError("Reaper application manifest is missing or exceeds the size limit")
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        except (OSError, UnicodeError, json.JSONDecodeError) as error:
            raise ReaperIntegrationError(f"cannot read Reaper application manifest: {error}") from error
        if not isinstance(manifest, dict) or manifest.get("schema") != "reaper.application-suite.v1":
            raise ReaperIntegrationError("Reaper application manifest has an unsupported schema")
        applications = manifest.get("applications")
        if not isinstance(applications, list):
            raise ReaperIntegrationError("Reaper application manifest has no applications array")
        identifiers: set[str] = set()
        for item in applications:
            if not isinstance(item, dict):
                raise ReaperIntegrationError("Reaper application manifest contains an invalid record")
            app_id = item.get("id")
            if (
                not isinstance(app_id, str)
                or not app_id
                or len(app_id) > 64
                or any(char not in APPLICATION_ID_CHARS for char in app_id)
                or app_id[0] not in "abcdefghijklmnopqrstuvwxyz"
                or app_id in identifiers
            ):
                raise ReaperIntegrationError("Reaper application manifest contains an invalid or duplicate application id")
            identifiers.add(app_id)
        return manifest

    def run_application(self, app_id: str, payload: dict[str, Any]) -> dict[str, Any]:
        """Run one registered Reaper JSON application through the bounded CLI bridge."""
        if (
            not isinstance(app_id, str)
            or not app_id
            or len(app_id) > 64
            or any(char not in APPLICATION_ID_CHARS for char in app_id)
            or app_id[0] not in "abcdefghijklmnopqrstuvwxyz"
        ):
            raise ReaperIntegrationError("application id has an invalid format")
        manifest = self.application_catalog()
        known_ids = {item["id"] for item in manifest["applications"]}
        if app_id not in known_ids:
            raise ReaperIntegrationError(f"Reaper application is not installed in this checkout: {app_id}")
        if not isinstance(payload, dict) or any(not isinstance(key, str) for key in payload):
            raise ReaperIntegrationError("application payload must be a JSON object with text keys")
        try:
            encoded = json.dumps(payload, ensure_ascii=False, allow_nan=False, separators=(",", ":"))
        except (TypeError, ValueError, OverflowError) as error:
            raise ReaperIntegrationError(f"application payload is not valid finite JSON: {error}") from error
        if len(encoded.encode("utf-8")) > MAX_APPLICATION_INPUT_BYTES:
            raise ReaperIntegrationError(
                f"application payload exceeds {MAX_APPLICATION_INPUT_BYTES} bytes"
            )

        # Keep potentially large application results out of the bounded stdout
        # channel. Reaper's own CLI writes the result atomically to this private
        # temporary file and prints only a small completion envelope.
        with tempfile.TemporaryDirectory(prefix="dak-reaper-app-") as temporary:
            output_path = Path(temporary) / "result.json"
            response = self._run(
                ["apps", "run", app_id, "--input", "-", "--output", str(output_path)],
                input_text=encoded,
            )
            if not response["ok"]:
                detail = response["stderr"].strip() or response["stdout"].strip() or "no diagnostic output"
                raise ReaperIntegrationError(f"Reaper application {app_id} failed: {detail[:2000]}")
            completion = response["result"]
            if (
                not isinstance(completion, dict)
                or completion.get("ok") is not True
                or completion.get("app_id") != app_id
                or completion.get("written") != str(output_path.resolve())
            ):
                raise ReaperIntegrationError(f"Reaper application {app_id} returned an invalid CLI completion envelope")
            if output_path.is_symlink() or not output_path.is_file():
                raise ReaperIntegrationError(f"Reaper application {app_id} did not create its result file")
            if output_path.stat().st_size > MAX_APPLICATION_OUTPUT_BYTES:
                raise ReaperIntegrationError(
                    f"Reaper application {app_id} result exceeds {MAX_APPLICATION_OUTPUT_BYTES} bytes"
                )
            try:
                result = json.loads(output_path.read_text(encoding="utf-8"))
            except (OSError, UnicodeError, json.JSONDecodeError) as error:
                raise ReaperIntegrationError(f"Reaper application {app_id} returned invalid JSON: {error}") from error
            if (
                not isinstance(result, dict)
                or result.get("schema") != "reaper.application-result.v1"
                or result.get("app_id") != app_id
                or result.get("ok") is not True
                or not isinstance(result.get("result"), dict)
            ):
                raise ReaperIntegrationError(f"Reaper application {app_id} returned an invalid result envelope")
            return result

    def run_application_forge(self, payload: dict[str, Any]) -> dict[str, Any]:
        """Invoke Application Forge; generated files are returned, never written by this bridge."""
        return self.run_application("application_forge", payload)

    def open_studio(self) -> subprocess.Popen[str]:
        root = self._require_repository()
        command = [self.python_executable, "-m", "reaper.desktop"]
        try:
            return subprocess.Popen(
                command,
                cwd=root,
                stdin=subprocess.DEVNULL,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                shell=False,
                text=True,
            )
        except OSError as error:
            raise ReaperIntegrationError(f"cannot open Reaper Studio: {error}") from error
