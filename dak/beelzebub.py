"""Bounded host adapter for the DAK Beelzebub endpoint scanner.

This adapter launches only the checked-in Java application with fixed argv.
It does not grant kernel privileges or silently quarantine any file.
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
import sysconfig
import tempfile
from pathlib import Path
from typing import Any

APP_RELATIVE = Path("apps") / "beelzebub-av"
JAVA_SOURCE_RELATIVE = Path("src/main/java/ai/duckos/beelzebub")
RESOURCE_RELATIVE = Path("src/main/resources")
MAIN_CLASS = "ai.duckos.beelzebub.Main"
MAX_SOURCE_FILES = 32
MAX_SOURCE_BYTES = 8 * 1024 * 1024
MAX_REPORT_BYTES = 16 * 1024 * 1024
MAX_REPORT_FINDINGS = 100_000
DEFAULT_TIMEOUT_SECONDS = 600
MAX_TIMEOUT_SECONDS = 3600
ALLOWED_SEVERITIES = {"HIGH", "CRITICAL", "SUSPICIOUS"}


class BeelzebubError(RuntimeError):
    """The local BAV application could not be used safely."""


def _clean_environment() -> dict[str, str]:
    allowed = {
        "PATH", "HOME", "USERPROFILE", "TEMP", "TMP", "TMPDIR",
        "JAVA_HOME", "SystemRoot", "WINDIR", "LANG", "LC_ALL",
    }
    environment = {key: value for key, value in os.environ.items() if key in allowed}
    for key in ("JAVA_TOOL_OPTIONS", "JDK_JAVA_OPTIONS", "_JAVA_OPTIONS", "CLASSPATH"):
        environment.pop(key, None)
    environment.setdefault("PYTHONUTF8", "1")
    return environment


def _read_process_output(stream: Any, limit: int, label: str) -> str:
    stream.flush()
    stream.seek(0, os.SEEK_END)
    size = stream.tell()
    if size > limit:
        raise BeelzebubError(f"{label} exceeded the {limit}-byte output limit")
    stream.seek(0)
    return stream.read().decode("utf-8", errors="replace")


def _run_bounded(
    argv: list[str],
    *,
    cwd: Path,
    timeout: int,
    output_limit: int = 1024 * 1024,
) -> tuple[int, str, str]:
    if not argv or any(not isinstance(item, str) or not item for item in argv):
        raise BeelzebubError("invalid process argument vector")
    with tempfile.TemporaryFile(mode="w+b") as stdout, tempfile.TemporaryFile(mode="w+b") as stderr:
        try:
            completed = subprocess.run(
                argv,
                cwd=cwd,
                env=_clean_environment(),
                stdin=subprocess.DEVNULL,
                stdout=stdout,
                stderr=stderr,
                timeout=timeout,
                check=False,
                shell=False,
                close_fds=True,
            )
        except FileNotFoundError as error:
            raise BeelzebubError(f"required executable is unavailable: {argv[0]}") from error
        except subprocess.TimeoutExpired as error:
            raise BeelzebubError(f"process exceeded its {timeout}-second time limit") from error
        return (
            int(completed.returncode),
            _read_process_output(stdout, output_limit, "stdout"),
            _read_process_output(stderr, output_limit, "stderr"),
        )


class BeelzebubWorkbench:
    """Resolve, build, inspect and invoke the local Java BAV application."""

    def __init__(
        self,
        app_dir: Path | None = None,
        *,
        cache_dir: Path | None = None,
    ) -> None:
        self.app_dir = self._resolve_app_dir(app_dir)
        self.cache_dir = Path(cache_dir).expanduser() if cache_dir is not None else self._default_cache_dir()

    @staticmethod
    def _resolve_app_dir(explicit: Path | None) -> Path:
        if explicit is not None:
            candidate = Path(explicit).expanduser()
            if candidate.is_symlink() or not candidate.is_dir():
                raise BeelzebubError("BAV application directory must be a regular directory")
            return candidate.resolve(strict=True)

        repository_root = Path(__file__).resolve().parents[1]
        candidates = (
            repository_root / APP_RELATIVE,
            Path(sysconfig.get_path("data")) / "share" / "duckos" / "apps" / "beelzebub-av",
        )
        for candidate in candidates:
            if candidate.is_symlink() or not candidate.is_dir():
                continue
            if (candidate / JAVA_SOURCE_RELATIVE / "Main.java").is_file():
                return candidate.resolve(strict=True)
        return candidates[0]

    @staticmethod
    def _default_cache_dir() -> Path:
        if os.name == "nt":
            base = os.environ.get("LOCALAPPDATA")
            root = Path(base) if base else Path.home() / "AppData" / "Local"
        else:
            base = os.environ.get("XDG_CACHE_HOME")
            root = Path(base) if base else Path.home() / ".cache"
        return root / "duckos" / "beelzebub-av" / "build"

    def _sources(self) -> list[Path]:
        root = self.app_dir.resolve(strict=True)
        source_dir = root / JAVA_SOURCE_RELATIVE
        if source_dir.is_symlink() or not source_dir.is_dir():
            raise BeelzebubError("BAV Java source directory is missing or unsafe")
        sources: list[Path] = []
        total_bytes = 0
        for source in sorted(source_dir.glob("*.java")):
            if source.is_symlink() or not source.is_file():
                raise BeelzebubError(f"Java source is not a regular file: {source.name}")
            resolved = source.resolve(strict=True)
            if not resolved.is_relative_to(root):
                raise BeelzebubError("BAV source resolves outside the application directory")
            total_bytes += source.stat().st_size
            if total_bytes > MAX_SOURCE_BYTES:
                raise BeelzebubError("BAV Java source exceeds the configured byte limit")
            sources.append(resolved)
            if len(sources) > MAX_SOURCE_FILES:
                raise BeelzebubError("BAV Java source count exceeds the configured limit")
        if not any(path.name == "Main.java" for path in sources):
            raise BeelzebubError("BAV Java entry point is missing")
        return sources

    def _validate_build_paths(self) -> tuple[Path, Path]:
        if self.app_dir.is_symlink() or not self.app_dir.is_dir():
            raise BeelzebubError("BAV application directory is not available")
        self.cache_dir.mkdir(parents=True, exist_ok=True)
        if self.cache_dir.is_symlink() or not self.cache_dir.is_dir():
            raise BeelzebubError("BAV build cache must be a regular directory")
        jar = self.cache_dir / "beelzebub-av.jar"
        if jar.is_symlink():
            raise BeelzebubError("BAV build artifact must not be a symbolic link")
        return self.cache_dir, jar

    def inspect(self) -> dict[str, Any]:
        try:
            sources = self._sources()
            source_error = None
        except (OSError, BeelzebubError) as error:
            sources = []
            source_error = str(error)
        java = shutil.which("java")
        javac = shutil.which("javac")
        jar_tool = shutil.which("jar")
        jar_path = self.cache_dir / "beelzebub-av.jar"
        built = jar_path.is_file() and not jar_path.is_symlink()
        available = source_error is None and bool(sources) and java is not None and javac is not None and jar_tool is not None
        return {
            "schema": "dak.beelzebub.status.v1",
            "application": "Beelzebub AV",
            "available": available,
            "application_source": str(self.app_dir),
            "build_artifact": str(jar_path) if built else None,
            "built": built,
            "java_runtime": java is not None,
            "java_compiler": javac is not None,
            "jar_tool": jar_tool is not None,
            "source_files": len(sources),
            "source_error": source_error,
            "capabilities": {
                "on_demand_file_scan": available,
                "recursive_directory_scan": available,
                "directory_watch": available,
                "local_sha256_indicators": available,
                "explicit_quarantine_and_restore": available,
                "signed_feed_updates": False,
                "automatic_remediation": False,
                "on_access_interception": False,
                "kernel_enforcement": False,
                "process_memory_scan": False,
                "network_traffic_inspection": False,
            },
        }

    def build(self, *, timeout: int = 180) -> Path:
        if isinstance(timeout, bool) or not isinstance(timeout, int) or not 1 <= timeout <= 600:
            raise BeelzebubError("build timeout must be between 1 and 600 seconds")
        sources = self._sources()
        javac = shutil.which("javac")
        jar_tool = shutil.which("jar")
        if javac is None or jar_tool is None:
            raise BeelzebubError("JDK 17 or newer (javac and jar) is required to build BAV")
        cache, destination = self._validate_build_paths()
        with tempfile.TemporaryDirectory(prefix=".bav-build-", dir=cache) as temporary:
            work = Path(temporary)
            classes = work / "classes"
            classes.mkdir()
            compile_argv = [
                javac, "--release", "17", "-proc:none", "-encoding", "UTF-8",
                "-d", str(classes), *(str(source) for source in sources),
            ]
            code, _stdout, stderr = _run_bounded(
                compile_argv, cwd=self.app_dir, timeout=timeout, output_limit=1024 * 1024,
            )
            if code != 0:
                detail = stderr.strip().splitlines()
                raise BeelzebubError(
                    "BAV Java compilation failed: " +
                    (detail[-1][:240] if detail else f"javac exited {code}")
                )

            jar_temporary = work / "beelzebub-av.jar"
            jar_argv = [
                jar_tool, "--create", "--file", str(jar_temporary),
                "--main-class", MAIN_CLASS, "-C", str(classes), ".",
            ]
            resources = self.app_dir / RESOURCE_RELATIVE
            if resources.is_dir() and not resources.is_symlink():
                jar_argv.extend(["-C", str(resources.resolve(strict=True)), "."])
            code, _stdout, stderr = _run_bounded(
                jar_argv, cwd=self.app_dir, timeout=timeout, output_limit=1024 * 1024,
            )
            if code != 0 or not jar_temporary.is_file():
                detail = stderr.strip().splitlines()
                raise BeelzebubError(
                    "BAV JAR packaging failed: " +
                    (detail[-1][:240] if detail else f"jar exited {code}")
                )
            os.replace(jar_temporary, destination)
        return destination

    def _ensure_built(self) -> Path:
        _cache, jar = self._validate_build_paths()
        sources = self._sources()
        if jar.is_file():
            artifact_time = jar.stat().st_mtime_ns
            latest_source = max((source.stat().st_mtime_ns for source in sources), default=0)
            if artifact_time >= latest_source:
                return jar
        return self.build()

    @staticmethod
    def _validate_target(target: Path) -> Path:
        candidate = Path(target).expanduser()
        if candidate.is_symlink() or not candidate.is_dir():
            raise BeelzebubError("scan target must be an existing directory and must not be a symbolic link")
        resolved = candidate.resolve(strict=True)
        if not resolved.is_dir():
            raise BeelzebubError("scan target is not a directory")
        return resolved

    @staticmethod
    def _validate_report(report: Any) -> dict[str, Any]:
        if not isinstance(report, dict) or report.get("schema") != "beelzebub.scan-report.v1":
            raise BeelzebubError("Java scanner returned an unsupported scan-report schema")
        # v1 is intentionally flat: Main.java writes scan counters at the root.
        # Accept an optional nested form for future compatible emitters, but do
        # not accept a report whose metrics are missing or silently defaulted.
        scan = report.get("scan", report)
        findings = report.get("findings")
        if not isinstance(scan, dict) or not isinstance(findings, list) or len(findings) > MAX_REPORT_FINDINGS:
            raise BeelzebubError("Java scanner returned malformed or oversized report collections")
        for field in ("files_scanned", "bytes_scanned", "skipped", "failures", "duration_ms"):
            value = scan.get(field)
            if isinstance(value, bool) or not isinstance(value, int) or value < 0:
                raise BeelzebubError(f"Java scanner report has invalid {field}")
        if not isinstance(scan.get("cancelled"), bool):
            raise BeelzebubError("Java scanner report has invalid cancelled status")
        if scan["files_scanned"] > 100_000 or scan["bytes_scanned"] > (1 << 50):
            raise BeelzebubError("Java scanner report exceeds the configured resource bounds")
        if scan["cancelled"] or scan["skipped"] or scan["failures"]:
            raise BeelzebubError("Java scanner report is incomplete; partial results cannot be exported as complete evidence")
        for finding in findings:
            if not isinstance(finding, dict):
                raise BeelzebubError("Java scanner returned a malformed finding")
            if finding.get("severity") not in ALLOWED_SEVERITIES:
                raise BeelzebubError("Java scanner returned an unknown finding severity")
            rule_id = finding.get("rule_id")
            if rule_id is not None and (
                not isinstance(rule_id, str) or not rule_id.startswith("BAV-E-") or
                len(rule_id) != 9 or not rule_id[6:].isdigit()
            ):
                raise BeelzebubError("Java scanner returned an invalid BAV rule identifier")
            if not isinstance(finding.get("path"), str) or not finding["path"]:
                raise BeelzebubError("Java scanner finding is missing its path")
            if not isinstance(finding.get("reason"), str) or not isinstance(finding.get("name"), str):
                raise BeelzebubError("Java scanner finding is missing its explanation")
            digest = finding.get("sha256")
            if not isinstance(digest, str) or len(digest) != 64 or any(ch not in "0123456789abcdef" for ch in digest):
                raise BeelzebubError("Java scanner finding has an invalid SHA-256")
            size = finding.get("size")
            if isinstance(size, bool) or not isinstance(size, int) or size < 0:
                raise BeelzebubError("Java scanner finding has an invalid file size")
        return report

    @staticmethod
    def _write_report(destination: Path, report: dict[str, Any]) -> None:
        target = Path(destination).expanduser()
        if target.is_symlink() or not target.parent.is_dir():
            raise BeelzebubError("report output must be a non-symlink file in an existing directory")
        target = target.parent.resolve(strict=True) / target.name
        encoded = json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False) + "\n"
        temporary: Path | None = None
        try:
            with tempfile.NamedTemporaryFile(
                mode="w", encoding="utf-8", newline="\n", dir=target.parent,
                prefix=f".{target.name}.", suffix=".tmp", delete=False,
            ) as stream:
                temporary = Path(stream.name)
                stream.write(encoded)
                stream.flush()
                os.fsync(stream.fileno())
            if target.is_symlink():
                raise BeelzebubError("report destination became a symbolic link")
            os.replace(temporary, target)
        finally:
            if temporary is not None:
                temporary.unlink(missing_ok=True)

    def scan(
        self,
        target: Path,
        *,
        timeout: int = DEFAULT_TIMEOUT_SECONDS,
        report_path: Path | None = None,
        build: bool = True,
    ) -> tuple[int, dict[str, Any]]:
        if isinstance(timeout, bool) or not isinstance(timeout, int) or not 1 <= timeout <= MAX_TIMEOUT_SECONDS:
            raise BeelzebubError(f"scan timeout must be between 1 and {MAX_TIMEOUT_SECONDS} seconds")
        root = self._validate_target(target)
        jar = self._ensure_built() if build else self.cache_dir / "beelzebub-av.jar"
        if jar.is_symlink() or not jar.is_file():
            raise BeelzebubError("BAV is not built; run 'dak beelzebub build' first")
        java = shutil.which("java")
        if java is None:
            raise BeelzebubError("Java 17 or newer is required to scan files")
        with tempfile.TemporaryFile(mode="w+b") as stdout, tempfile.TemporaryFile(mode="w+b") as stderr:
            argv = [
                java, "-Xms16m", "-Xmx512m", "-Dfile.encoding=UTF-8",
                "-jar", str(jar.resolve(strict=True)), "--scan", str(root),
            ]
            try:
                completed = subprocess.run(
                    argv, cwd=self.app_dir, env=_clean_environment(),
                    stdin=subprocess.DEVNULL, stdout=stdout, stderr=stderr,
                    timeout=timeout, check=False, shell=False, close_fds=True,
                )
            except FileNotFoundError as error:
                raise BeelzebubError("Java runtime is unavailable") from error
            except subprocess.TimeoutExpired as error:
                raise BeelzebubError(f"BAV scan exceeded its {timeout}-second time limit") from error
            stdout_text = _read_process_output(stdout, MAX_REPORT_BYTES, "BAV scan report")
            stderr_text = _read_process_output(stderr, 1024 * 1024, "BAV scan diagnostics")
        if completed.returncode not in (0, 1):
            detail = stderr_text.strip().splitlines()
            raise BeelzebubError(
                "BAV scanner failed: " +
                (detail[-1][:240] if detail else f"java exited {completed.returncode}")
            )
        try:
            parsed = json.loads(stdout_text)
        except json.JSONDecodeError as error:
            raise BeelzebubError("BAV scanner did not return valid JSON") from error
        result = self._validate_report(parsed)
        has_findings = bool(result["findings"])
        if (completed.returncode == 1) != has_findings:
            raise BeelzebubError("BAV process status disagrees with the returned findings")
        if report_path is not None:
            self._write_report(report_path, result)
        return (1 if has_findings else 0), result

    def self_test(self, *, timeout: int = 60) -> dict[str, Any]:
        jar = self._ensure_built()
        java = shutil.which("java")
        if java is None:
            raise BeelzebubError("Java runtime is unavailable")
        code, stdout, stderr = _run_bounded(
            [java, "-Xms16m", "-Xmx256m", "-Dfile.encoding=UTF-8",
             "-jar", str(jar), "--self-test"],
            cwd=self.app_dir, timeout=timeout, output_limit=1024 * 1024,
        )
        if code != 0:
            detail = stderr.strip().splitlines()
            raise BeelzebubError(
                "BAV self-test failed: " +
                (detail[-1][:240] if detail else stdout.strip()[:240] or f"exit {code}")
            )
        return {"schema": "dak.beelzebub.self-test.v1", "passed": True, "output": stdout.strip()}

    def launch_gui(self) -> dict[str, Any]:
        jar = self._ensure_built()
        java = shutil.which("java")
        if java is None:
            raise BeelzebubError("Java runtime is unavailable")
        try:
            process = subprocess.Popen(
                [java, "-Xms16m", "-Xmx512m", "-Dfile.encoding=UTF-8", "-jar", str(jar)],
                cwd=self.app_dir, env=_clean_environment(),
                stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL, shell=False, close_fds=True,
            )
        except OSError as error:
            raise BeelzebubError(f"cannot launch Beelzebub AV GUI: {error}") from error
        return {
            "schema": "dak.beelzebub.gui-launch.v1",
            "started": True,
            "pid": process.pid,
            "kernel_enforcement": False,
        }
