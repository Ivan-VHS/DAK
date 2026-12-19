"""Klipot local-first security orchestration primitives."""
from __future__ import annotations

import base64
import datetime as dt
import hashlib
import json
import os
import platform
import re
import shutil
import subprocess
from pathlib import Path
from typing import Any, Iterable

REPORT_LIMIT = 2 * 1024 * 1024
MAX_FINDINGS = 1000
VERDICTS = {"clear", "review", "blocked", "unknown"}
KNOWN_REPORT_SCHEMAS = {
    "bav.security.report.v1",
    "beelzebul.report.v1",
    "beelzebul.security.report.v1",
    "oplague.evidence-case.v1",
    "oplague.evidence.case.v1",
    "oplage.device-snapshot.v1",
    "udrv.v1",
    "reaper.oplage-comparison.v1",
}


def utc_now() -> str:
    return dt.datetime.now(dt.timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")


def _component(name: str, provider: str, status: str, *,
               details: dict[str, Any] | None = None,
               findings: list[dict[str, Any]] | None = None) -> dict[str, Any]:
    return {
        "component": name,
        "provider": provider,
        "status": status,
        "verdict": "unknown",
        "checked_at": utc_now(),
        "details": details or {},
        "findings": findings or [],
    }


def _run(command: list[str], timeout: int = 10,
         env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
    """Run a fixed provider command without a shell or stdin."""
    return subprocess.run(
        command, shell=False, check=False, stdin=subprocess.DEVNULL,
        capture_output=True, text=True, encoding="utf-8", errors="replace",
        timeout=timeout, env=env,
    )


def _powershell(script: str, timeout: int = 12) -> subprocess.CompletedProcess[str]:
    executable = shutil.which("pwsh") or shutil.which("powershell.exe") or shutil.which("powershell")
    if not executable:
        raise FileNotFoundError("PowerShell is not available")
    encoded = base64.b64encode(script.encode("utf-16le")).decode("ascii")
    return _run([executable, "-NoLogo", "-NoProfile", "-NonInteractive", "-EncodedCommand", encoded],
                timeout=timeout)


def _json_from_stdout(output: str) -> Any:
    text = output.strip()
    if not text:
        raise ValueError("provider returned empty output")
    return json.loads(text)


def _windows_defender_status() -> dict[str, Any]:
    script = (
        "$ErrorActionPreference = 'Stop'; "
        "Get-MpComputerStatus | Select-Object AntivirusEnabled, "
        "RealTimeProtectionEnabled, AntivirusSignatureVersion, "
        "AntivirusSignatureLastUpdated | ConvertTo-Json -Compress"
    )
    try:
        result = _powershell(script)
        if result.returncode != 0:
            return _component("endpoint-antivirus", "Microsoft Defender", "unavailable",
                              details={"reason": "Defender status query failed",
                                       "return_code": result.returncode})
        data = _json_from_stdout(result.stdout)
        enabled = bool(data.get("AntivirusEnabled"))
        realtime = bool(data.get("RealTimeProtectionEnabled"))
        status = "ready" if enabled and realtime else "degraded"
        findings = []
        if not enabled:
            findings.append({"rule_id": "KLIPOT-AV-001", "severity": "high",
                             "message": "Antivirus protection is disabled."})
        if not realtime:
            findings.append({"rule_id": "KLIPOT-AV-002", "severity": "high",
                             "message": "Real-time protection is disabled."})
        return _component(
            "endpoint-antivirus", "Microsoft Defender", status,
            details={
                "antivirus_enabled": enabled,
                "real_time_protection_enabled": realtime,
                "signature_version": data.get("AntivirusSignatureVersion"),
                "signature_last_updated": str(data.get("AntivirusSignatureLastUpdated") or ""),
                "scope": "host_status_only",
            },
            findings=findings,
        )
    except (OSError, ValueError, subprocess.TimeoutExpired) as exc:
        return _component("endpoint-antivirus", "Microsoft Defender", "unavailable",
                          details={"reason": type(exc).__name__})


def _clamav_status() -> dict[str, Any]:
    executable = shutil.which("clamscan")
    if not executable:
        return _component("endpoint-antivirus", "ClamAV", "unavailable",
                          details={"reason": "clamscan was not found", "on_demand_scan": False})
    try:
        result = _run([executable, "--version"], timeout=8)
        if result.returncode != 0:
            return _component("endpoint-antivirus", "ClamAV", "unavailable",
                              details={"reason": "ClamAV version query failed",
                                       "return_code": result.returncode})
        return _component("endpoint-antivirus", "ClamAV", "ready",
                          details={"version": result.stdout.strip()[:200],
                                   "on_demand_scan": True, "real_time_protection": False})
    except (OSError, subprocess.TimeoutExpired) as exc:
        return _component("endpoint-antivirus", "ClamAV", "unavailable",
                          details={"reason": type(exc).__name__})


def antivirus_status() -> dict[str, Any]:
    """Report a provider's actual state; unavailable is never represented as clean."""
    if platform.system() == "Windows":
        return _windows_defender_status()
    return _clamav_status()


def _windows_firewall_status() -> dict[str, Any]:
    script = (
        "$ErrorActionPreference = 'Stop'; "
        "@(Get-NetFirewallProfile -PolicyStore ActiveStore | "
        "Select-Object Name, Enabled) | ConvertTo-Json -Compress"
    )
    try:
        result = _powershell(script)
        if result.returncode != 0:
            return _component("firewall", "Windows Defender Firewall", "unavailable",
                              details={"reason": "Firewall profile query failed",
                                       "return_code": result.returncode})
        data = _json_from_stdout(result.stdout)
        profiles = data if isinstance(data, list) else [data]
        normalized = [{"name": str(item.get("Name", "unknown")),
                       "enabled": bool(item.get("Enabled"))}
                      for item in profiles if isinstance(item, dict)]
        if not normalized:
            raise ValueError("provider returned malformed profiles")
        disabled = [item["name"] for item in normalized if not item["enabled"]]
        return _component(
            "firewall", "Windows Defender Firewall", "degraded" if disabled else "ready",
            details={"profiles": normalized, "read_only": True},
            findings=[
                {"rule_id": "KLIPOT-FW-001", "severity": "high",
                 "message": "Firewall profile disabled.", "profile": name}
                for name in disabled
            ],
        )
    except (OSError, ValueError, subprocess.TimeoutExpired) as exc:
        return _component("firewall", "Windows Defender Firewall", "unavailable",
                          details={"reason": type(exc).__name__})


def _linux_firewall_status() -> dict[str, Any]:
    ufw = shutil.which("ufw")
    if ufw:
        try:
            result = _run([ufw, "status", "verbose"], timeout=8)
            output = (result.stdout + "\n" + result.stderr).strip()
            match = re.search(r"(?im)^\s*Status:\s*(active|inactive)\s*$", output)
            if result.returncode == 0 and match:
                active = match.group(1).lower() == "active"
                return _component(
                    "firewall", "UFW", "ready" if active else "degraded",
                    details={"active": active, "read_only": True},
                    findings=[] if active else [
                        {"rule_id": "KLIPOT-FW-001", "severity": "high",
                         "message": "UFW is inactive."}
                    ],
                )
        except (OSError, subprocess.TimeoutExpired):
            pass

    firewalld = shutil.which("firewall-cmd")
    if firewalld:
        try:
            result = _run([firewalld, "--state"], timeout=8)
            if result.returncode == 0:
                active = result.stdout.strip().lower() == "running"
                return _component(
                    "firewall", "firewalld", "ready" if active else "degraded",
                    details={"active": active, "read_only": True},
                    findings=[] if active else [
                        {"rule_id": "KLIPOT-FW-001", "severity": "high",
                         "message": "firewalld is not running."}
                    ],
                )
        except (OSError, subprocess.TimeoutExpired):
            pass

    nft = shutil.which("nft")
    if nft:
        try:
            result = _run([nft, "list", "ruleset"], timeout=8)
            if result.returncode == 0:
                hooks = sorted(set(re.findall(r"\bhook\s+(input|forward|output)\b",
                                              result.stdout)))
                if hooks:
                    return _component("firewall", "nftables", "ready",
                                      details={"base_chain_hooks": hooks, "read_only": True})
                return _component(
                    "firewall", "nftables", "degraded",
                    details={"base_chain_hooks": [], "read_only": True},
                    findings=[{"rule_id": "KLIPOT-FW-002", "severity": "high",
                               "message": "No base input, forward or output chain was found."}],
                )
        except (OSError, subprocess.TimeoutExpired):
            pass

    return _component("firewall", "Linux firewall provider", "unavailable",
                      details={"reason": "No readable UFW, firewalld or nftables provider was found."})


def _macos_firewall_status() -> dict[str, Any]:
    pfctl = shutil.which("pfctl")
    if not pfctl:
        return _component("firewall", "PF", "unavailable",
                          details={"reason": "pfctl was not found"})
    try:
        result = _run([pfctl, "-s", "info"], timeout=8)
        output = result.stdout + "\n" + result.stderr
        match = re.search(r"(?im)^\s*Status:\s*(Enabled|Disabled)\s*$", output)
        if result.returncode == 0 and match:
            active = match.group(1).lower() == "enabled"
            return _component(
                "firewall", "PF", "ready" if active else "degraded",
                details={"active": active, "read_only": True},
                findings=[] if active else [
                    {"rule_id": "KLIPOT-FW-001", "severity": "high",
                     "message": "PF firewall is disabled."}
                ],
            )
        return _component("firewall", "PF", "unknown",
                          details={"reason": "PF status could not be parsed"})
    except (OSError, subprocess.TimeoutExpired) as exc:
        return _component("firewall", "PF", "unavailable",
                          details={"reason": type(exc).__name__})


def firewall_status() -> dict[str, Any]:
    """Read the host firewall state. No rule or profile is changed."""
    system = platform.system()
    if system == "Windows":
        return _windows_firewall_status()
    if system == "Darwin":
        return _macos_firewall_status()
    if system == "Linux":
        return _linux_firewall_status()
    return _component("firewall", "unsupported host", "unavailable",
                      details={"platform": system})


def center_status() -> dict[str, Any]:
    components = [antivirus_status(), firewall_status()]
    ready = sum(1 for item in components if item["status"] == "ready")
    degraded = any(item["status"] in {"degraded", "unavailable", "unknown"}
                   for item in components)
    return {
        "schema": "klipot.center-status.v1",
        "product": "Klipot",
        "generated_at": utc_now(),
        "overall_state": "partial" if ready else "not_ready",
        "coverage": {
            "ready_components": ready,
            "total_components": len(components),
            "degraded": degraded,
            "enforcement": "host-managed; Klipot v1 performs read-only observation",
        },
        "components": components,
        "notice": "A ready provider is not proof that the whole host is malware-free. Missing providers remain unknown.",
    }


def _defender_cli() -> str | None:
    candidates: list[Path] = []
    program_files = Path(os.environ.get("ProgramFiles", r"C:\Program Files"))
    program_data = Path(os.environ.get("ProgramData", r"C:\ProgramData"))
    candidates.append(program_files / "Windows Defender" / "MpCmdRun.exe")
    platform_dir = program_data / "Microsoft" / "Windows Defender" / "Platform"
    try:
        candidates.extend(sorted(platform_dir.glob("*/MpCmdRun.exe"), reverse=True))
    except OSError:
        pass
    for candidate in candidates:
        if candidate.is_file():
            return str(candidate)
    return shutil.which("MpCmdRun.exe")


def scan_path(target: str | Path, timeout: int = 600) -> dict[str, Any]:
    """Run a bounded, read-only on-demand scan using an installed host provider."""
    path = Path(target).expanduser()
    if path.is_symlink():
        raise ValueError("Refusing to scan a symbolic-link root")
    if not path.exists():
        raise FileNotFoundError(str(path))
    resolved = path.resolve(strict=True)
    if timeout < 5 or timeout > 3600:
        raise ValueError("timeout must be between 5 and 3600 seconds")

    if platform.system() == "Windows":
        executable = _defender_cli()
        if not executable:
            return {
                "schema": "klipot.scan-report.v1", "provider": "Microsoft Defender",
                "status": "unavailable", "verdict": "unknown", "findings": [],
                "message": "MpCmdRun.exe was not found. No scan was started.",
                "target": str(resolved), "generated_at": utc_now(),
            }
        try:
            result = _run([executable, "-Scan", "-ScanType", "3", "-File", str(resolved)],
                          timeout=timeout)
        except subprocess.TimeoutExpired:
            return {
                "schema": "klipot.scan-report.v1", "provider": "Microsoft Defender",
                "status": "timeout", "verdict": "unknown", "findings": [],
                "message": "Scan timed out; no clean verdict is available.",
                "target": str(resolved), "generated_at": utc_now(),
            }
        output = result.stdout + "\n" + result.stderr
        signals = [
            line.strip()[:500] for line in output.splitlines()
            if re.search(r"(?i)\b(threat|malware)\b.*\b(found|detected)\b", line)
        ]
        return {
            "schema": "klipot.scan-report.v1", "provider": "Microsoft Defender",
            "status": "completed" if result.returncode == 0 else "error",
            "verdict": "review" if signals else "unknown",
            "findings": [
                {"rule_id": "DEFENDER-RESULT", "severity": "high", "message": line}
                for line in signals[:MAX_FINDINGS]
            ],
            "return_code": result.returncode,
            "message": (
                "Defender completed the request, but its localized CLI output is not a portable proof of a clean result."
                if result.returncode == 0 else "Defender scan command failed; no clean verdict is available."
            ),
            "target": str(resolved), "generated_at": utc_now(),
        }

    executable = shutil.which("clamscan")
    if not executable:
        return {
            "schema": "klipot.scan-report.v1", "provider": "ClamAV",
            "status": "unavailable", "verdict": "unknown", "findings": [],
            "message": "ClamAV clamscan was not found. No scan was started.",
            "target": str(resolved), "generated_at": utc_now(),
        }

    command = [
        executable, "--infected", "--no-summary", "--recursive",
        "--follow-dir-symlinks=0", "--follow-file-symlinks=0",
        "--max-filesize=50M", "--max-scansize=200M",
        "--max-files=10000", "--max-recursion=16", str(resolved),
    ]
    try:
        result = _run(command, timeout=timeout)
    except subprocess.TimeoutExpired:
        return {
            "schema": "klipot.scan-report.v1", "provider": "ClamAV",
            "status": "timeout", "verdict": "unknown", "findings": [],
            "message": "Scan timed out; no clean verdict is available.",
            "target": str(resolved), "generated_at": utc_now(),
        }
    except OSError as exc:
        return {
            "schema": "klipot.scan-report.v1", "provider": "ClamAV",
            "status": "error", "verdict": "unknown", "findings": [],
            "message": type(exc).__name__, "target": str(resolved),
            "generated_at": utc_now(),
        }

    output = result.stdout + "\n" + result.stderr
    infected = [
        line.strip()[:1000] for line in output.splitlines()
        if line.rstrip().upper().endswith(" FOUND")
    ][:MAX_FINDINGS]
    if result.returncode == 0:
        status, verdict = "completed", "clear"
        message = "ClamAV completed the scan without reporting infected files."
    elif result.returncode == 1 and infected:
        status, verdict = "completed", "review"
        message = "ClamAV reported one or more infected files; review findings before taking action."
    else:
        status, verdict = "error", "unknown"
        message = "ClamAV did not produce a reliable scan result; no clean verdict is available."
    return {
        "schema": "klipot.scan-report.v1", "provider": "ClamAV",
        "status": status, "verdict": verdict,
        "findings": [
            {"rule_id": "CLAMAV-DETECTION", "severity": "high", "message": line}
            for line in infected
        ],
        "return_code": result.returncode, "message": message,
        "target": str(resolved), "generated_at": utc_now(),
    }


def _reject_duplicate_keys(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def load_external_report(path: str | Path) -> dict[str, Any]:
    """Read a bounded JSON report without executing or importing producer code."""
    report_path = Path(path).expanduser()
    if report_path.is_symlink():
        raise ValueError("Refusing to import a symbolic-link report")
    size = report_path.stat().st_size
    if size <= 0 or size > REPORT_LIMIT:
        raise ValueError(f"report size must be between 1 and {REPORT_LIMIT} bytes")
    raw = report_path.read_bytes()
    payload = json.loads(raw.decode("utf-8"), object_pairs_hook=_reject_duplicate_keys)
    if not isinstance(payload, dict):
        raise ValueError("report root must be a JSON object")

    schema = str(payload.get("schema") or payload.get("report_schema")
                 or payload.get("schema_version") or "unknown")
    component = str(payload.get("component") or payload.get("product")
                    or payload.get("scanner") or "external-report")
    verdict = payload.get("verdict")
    if verdict not in VERDICTS:
        summary = payload.get("summary")
        if isinstance(summary, dict):
            verdict = summary.get("verdict")
    if verdict not in VERDICTS:
        verdict = "unknown"

    findings = payload.get("findings", [])
    if not isinstance(findings, list):
        findings = []
    safe_findings: list[dict[str, Any]] = []
    for finding in findings[:MAX_FINDINGS]:
        if not isinstance(finding, dict):
            continue
        safe_findings.append({
            "rule_id": str(finding.get("rule_id") or finding.get("id") or "external-finding")[:120],
            "severity": str(finding.get("severity") or "unknown")[:40],
            "message": str(finding.get("message") or finding.get("title")
                           or "Finding imported from external report")[:1000],
            "path": str(finding.get("path") or "")[:1000],
        })

    try:
        risk_score = float(payload.get("risk_score", 0))
    except (TypeError, ValueError):
        risk_score = 0.0
    risk_score = min(100.0, max(0.0, risk_score))
    known_schema = schema in KNOWN_REPORT_SCHEMAS
    if not known_schema:
        verdict = "unknown"

    return {
        "component": component[:120], "provider": schema[:120],
        "status": "imported" if known_schema else "unknown_schema",
        "verdict": verdict, "risk_score": risk_score,
        "findings": safe_findings, "source_file": report_path.name,
        "source_sha256": hashlib.sha256(raw).hexdigest(), "generated_at": utc_now(),
    }


def aggregate_reports(reports: Iterable[dict[str, Any]]) -> dict[str, Any]:
    """Combine evidence without double-counting scores or hiding unknown providers."""
    items = list(reports)
    verdicts = [item.get("verdict", "unknown") for item in items]
    if "blocked" in verdicts:
        verdict = "blocked"
    elif "review" in verdicts:
        verdict = "review"
    elif not items or "unknown" in verdicts:
        verdict = "unknown"
    else:
        verdict = "clear"

    findings = []
    for item in items:
        for finding in item.get("findings", [])[:MAX_FINDINGS]:
            if len(findings) >= MAX_FINDINGS:
                break
            findings.append({
                **finding,
                "source_component": str(item.get("component", "unknown"))[:120],
                "source_provider": str(item.get("provider", "unknown"))[:120],
            })
    scores = []
    for item in items:
        try:
            scores.append(float(item.get("risk_score", 0)))
        except (TypeError, ValueError):
            continue
    return {
        "schema": "klipot.aggregate-report.v1", "product": "Klipot",
        "generated_at": utc_now(), "verdict": verdict,
        "risk_score": max(scores, default=0.0), "components": items,
        "findings": findings,
        "policy": {
            "verdict_precedence": ["blocked", "review", "unknown", "clear"],
            "risk_aggregation": "maximum_not_sum", "unknown_is_not_clear": True,
        },
    }
