#!/usr/bin/env python3
"""Audit DAK OS readiness from the canonical roadmap, progress ledger and component inventory.

This is a read-only audit tool. It never changes the host system or the source registry.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import re
import sys
from collections import Counter
from datetime import datetime, timezone
from pathlib import Path
from typing import Any
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parents[1]
ROADMAP_PATH = Path(".architecture/full-system-roadmap.v1.json")
PROGRESS_PATH = Path(".architecture/os-readiness-progress.v1.json")
INVENTORY_PATH = Path("contracts/os/os_component_inventory.v1.csv")
INVENTORY_META_PATH = Path("contracts/os/os_component_inventory.v1.meta.json")

MATURITY_VALUES = {
    "native_partially_verified",
    "policy_only",
    "host_only",
    "planned",
}
QUALIFICATION_STAGES = (
    "planned",
    "specified",
    "host_tested",
    "native_partial",
    "native_implemented",
    "qemu_verified",
    "hardware_qualified",
)
VERIFICATION_METHODS = {"host", "native", "qemu", "hardware", "security", "ci"}
VERIFIED_STAGES = {"native_implemented", "qemu_verified", "hardware_qualified"}
COMMIT_RE = re.compile(r"^[0-9a-fA-F]{7,40}$")
REPOSITORY = "Ivan-VHS/DAK"

RELEASE_GATES = (
    {
        "id": "boot_to_native_session",
        "title": "Boot to a native interactive session",
        "detail": "A clean boot reaches a kernel-launched native login/session and Mora desktop without a host browser or host desktop process.",
    },
    {
        "id": "persistent_storage_reboot",
        "title": "Persistent storage survives reboot",
        "detail": "Create, write, sync, rename and read user data after a full reboot; verify integrity and profile isolation.",
    },
    {
        "id": "device_baseline",
        "title": "Supported device baseline",
        "detail": "Firmware and PCI enumeration plus the documented baseline display, input and storage devices pass QEMU and target-specific tests.",
    },
    {
        "id": "installer_bios_uefi",
        "title": "Installer on BIOS and UEFI test disks",
        "detail": "Install into disposable disks with explicit target selection, destructive-operation preview, cancellation and post-write verification.",
    },
    {
        "id": "secure_boot_chain",
        "title": "Authenticated boot chain",
        "detail": "Verify signed boot artifacts, key enrollment/rotation and rejection of tampered or revoked artifacts.",
    },
    {
        "id": "atomic_update_rollback",
        "title": "Atomic update and rollback",
        "detail": "Interrupt updates at each phase and prove automatic fallback to the last known-good system slot.",
    },
    {
        "id": "recovery_data_preservation",
        "title": "Recovery preserves user data",
        "detail": "Recover or repair a damaged system while validating that user-data hashes remain unchanged by default.",
    },
    {
        "id": "hardware_qualification",
        "title": "Hardware and firmware qualification",
        "detail": "Publish a reproducible Intel/AMD device and firmware matrix with pass/fail, limitations and recovery evidence.",
    },
    {
        "id": "release_provenance",
        "title": "Reproducible release provenance",
        "detail": "Pin inputs and toolchains; publish hashes, SBOM, license notices and verifiable build provenance for the release image.",
    },
)

class ReadinessError(ValueError):
    """Raised when readiness input data is incomplete or internally inconsistent."""


def _read_json(root: Path, relative_path: Path) -> dict[str, Any]:
    path = root / relative_path
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except OSError as error:
        raise ReadinessError(f"cannot read {relative_path.as_posix()}: {error}") from error
    except json.JSONDecodeError as error:
        raise ReadinessError(f"invalid JSON in {relative_path.as_posix()}: {error}") from error
    if not isinstance(value, dict):
        raise ReadinessError(f"{relative_path.as_posix()} must contain a JSON object")
    return value


def _safe_existing_file(root: Path, value: Any, label: str) -> Path:
    if not isinstance(value, str) or not value.strip():
        raise ReadinessError(f"{label} must be a non-empty repository-relative path")
    if "\\" in value or "\x00" in value or value.startswith("/"):
        raise ReadinessError(f"{label} is not a safe repository-relative path: {value!r}")
    parts = value.split("/")
    if any(part in ("", ".", "..") or ":" in part for part in parts):
        raise ReadinessError(f"{label} contains an unsafe path segment: {value!r}")
    base = root.resolve()
    target = (root / value).resolve()
    try:
        target.relative_to(base)
    except ValueError as error:
        raise ReadinessError(f"{label} resolves outside the repository: {value!r}") from error
    if not target.is_file():
        raise ReadinessError(f"{label} does not point to an existing file: {value}")
    return target


def _validate_verification(
    root: Path,
    evidence: Any,
    verification: Any,
    label: str,
) -> list[str]:
    if not isinstance(evidence, list) or not evidence:
        raise ReadinessError(f"{label}: verified state requires at least one evidence file")
    checked: list[str] = []
    for index, item in enumerate(evidence):
        _safe_existing_file(root, item, f"{label}.evidence[{index}]")
        if item in checked:
            raise ReadinessError(f"{label}: duplicate evidence path: {item}")
        checked.append(item)

    if not isinstance(verification, dict):
        raise ReadinessError(f"{label}: verified state requires a verification record")
    method = verification.get("method")
    if method not in VERIFICATION_METHODS:
        raise ReadinessError(f"{label}: verification.method must be one of {sorted(VERIFICATION_METHODS)}")
    if verification.get("result") != "pass":
        raise ReadinessError(f"{label}: verification.result must be 'pass'")
    commit = verification.get("commit")
    if not isinstance(commit, str) or not COMMIT_RE.fullmatch(commit):
        raise ReadinessError(f"{label}: verification.commit must be a 7-40 character Git commit SHA")

    run_url = verification.get("run_url")
    if run_url is not None:
        if not isinstance(run_url, str):
            raise ReadinessError(f"{label}: verification.run_url must be a string")
        parsed = urlsplit(run_url)
        expected_prefix = f"/{REPOSITORY}/actions/runs/"
        if parsed.scheme != "https" or parsed.netloc != "github.com" or not parsed.path.startswith(expected_prefix):
            raise ReadinessError(f"{label}: verification.run_url must link to this repository's GitHub Actions run")
    return checked


def _validate_dependency_graph(domains: list[dict[str, Any]]) -> None:
    by_id = {domain["id"]: domain for domain in domains}
    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(domain_id: str) -> None:
        if domain_id in visiting:
            raise ReadinessError(f"dependency cycle detected at {domain_id}")
        if domain_id in visited:
            return
        visiting.add(domain_id)
        for dependency in by_id[domain_id].get("depends_on", []):
            if dependency not in by_id:
                raise ReadinessError(f"{domain_id}: unknown dependency {dependency}")
            visit(dependency)
        visiting.remove(domain_id)
        visited.add(domain_id)

    for domain_id in by_id:
        visit(domain_id)


def _load_inventory(root: Path) -> dict[str, Any]:
    csv_path = root / INVENTORY_PATH
    meta = _read_json(root, INVENTORY_META_PATH)
    try:
        with csv_path.open("r", encoding="utf-8-sig", newline="") as stream:
            reader = csv.DictReader(stream)
            required = {"id", "source_index", "domain", "owner_layer", "kernel_boundary", "name"}
            if not required.issubset(set(reader.fieldnames or [])):
                raise ReadinessError("OS component inventory is missing required CSV columns")
            rows = list(reader)
    except OSError as error:
        raise ReadinessError(f"cannot read {INVENTORY_PATH.as_posix()}: {error}") from error

    ids = [row.get("id", "") for row in rows]
    if any(not item for item in ids) or len(ids) != len(set(ids)):
        raise ReadinessError("OS component inventory contains missing or duplicate IDs")
    if meta.get("item_count") != len(rows):
        raise ReadinessError(
            f"OS component inventory count mismatch: metadata={meta.get('item_count')} CSV={len(rows)}"
        )

    layer_counts = Counter(row["owner_layer"] for row in rows)
    declared_counts = meta.get("owner_layer_counts", {})
    if declared_counts and dict(layer_counts) != declared_counts:
        raise ReadinessError("OS component inventory owner-layer counts do not match metadata")

    return {
        "item_count": len(rows),
        "unique_names": len({row["name"] for row in rows}),
        "owner_layer_counts": dict(sorted(layer_counts.items())),
        "domain_counts": meta.get("domain_counts", {}),
        "maturity": meta.get("maturity", "not declared"),
        "metadata_sha256": meta.get("source_sha256"),
    }


def load_inputs(root: Path = ROOT) -> tuple[dict[str, Any], dict[str, Any], dict[str, Any]]:
    roadmap = _read_json(root, ROADMAP_PATH)
    progress = _read_json(root, PROGRESS_PATH)
    inventory = _load_inventory(root)

    if roadmap.get("version") != 1 or not isinstance(roadmap.get("domains"), list):
        raise ReadinessError("unsupported full-system roadmap schema/version")
    domains = roadmap["domains"]
    if not domains:
        raise ReadinessError("full-system roadmap has no domains")

    domain_ids: set[str] = set()
    for index, domain in enumerate(domains):
        label = f"roadmap.domains[{index}]"
        if not isinstance(domain, dict):
            raise ReadinessError(f"{label} must be an object")
        domain_id = domain.get("id")
        if not isinstance(domain_id, str) or not re.fullmatch(r"[a-z0-9][a-z0-9-]*", domain_id):
            raise ReadinessError(f"{label}.id is invalid")
        if domain_id in domain_ids:
            raise ReadinessError(f"duplicate roadmap domain id: {domain_id}")
        domain_ids.add(domain_id)
        if domain.get("maturity") not in MATURITY_VALUES:
            raise ReadinessError(f"{domain_id}: unsupported maturity {domain.get('maturity')!r}")
        for field in ("title", "current_boundary", "next_gate"):
            if not isinstance(domain.get(field), str) or not domain[field].strip():
                raise ReadinessError(f"{domain_id}: {field} is required")
        if not isinstance(domain.get("acceptance"), list) or not domain["acceptance"]:
            raise ReadinessError(f"{domain_id}: acceptance must be a non-empty array")
        for field in ("current_evidence", "verification", "depends_on"):
            if not isinstance(domain.get(field), list):
                raise ReadinessError(f"{domain_id}: {field} must be an array")
        for field in ("current_evidence", "verification"):
            for path_index, value in enumerate(domain[field]):
                _safe_existing_file(root, value, f"{domain_id}.{field}[{path_index}]")

    _validate_dependency_graph(domains)

    if progress.get("schema") != "ivan-vhs.dak-os-readiness-progress.v1" or progress.get("version") != 1:
        raise ReadinessError("unsupported OS readiness progress schema/version")
    progress_domains = progress.get("domains")
    if not isinstance(progress_domains, dict):
        raise ReadinessError("progress.domains must be an object")
    unknown_domains = set(progress_domains) - domain_ids
    if unknown_domains:
        raise ReadinessError(f"progress contains unknown domains: {', '.join(sorted(unknown_domains))}")

    domain_by_id = {domain["id"]: domain for domain in domains}
    for domain_id, record in progress_domains.items():
        if not isinstance(record, dict):
            raise ReadinessError(f"progress.domains.{domain_id} must be an object")
        qualification = record.get("qualification", "planned")
        if qualification not in QUALIFICATION_STAGES:
            raise ReadinessError(f"{domain_id}: invalid qualification stage {qualification!r}")
        qualification_evidence = record.get("qualification_evidence", [])
        qualification_verification = record.get("qualification_verification")
        if qualification in VERIFIED_STAGES:
            _validate_verification(
                root, qualification_evidence, qualification_verification,
                f"{domain_id}.qualification",
            )
        criteria = record.get("criteria", {})
        if not isinstance(criteria, dict):
            raise ReadinessError(f"{domain_id}.criteria must be an object")
        known_criteria = set(domain_by_id[domain_id]["acceptance"])
        for criterion, entry in criteria.items():
            if criterion not in known_criteria:
                raise ReadinessError(f"{domain_id}: progress references an unknown acceptance criterion")
            if not isinstance(entry, dict):
                raise ReadinessError(f"{domain_id}: criterion progress must be an object")
            status = entry.get("status")
            if status not in {"in_progress", "verified"}:
                raise ReadinessError(f"{domain_id}: criterion status must be in_progress or verified")
            if status == "verified":
                _validate_verification(
                    root, entry.get("evidence"), entry.get("verification"),
                    f"{domain_id}.criteria[{criterion!r}]",
                )
            else:
                evidence = entry.get("evidence", [])
                if not isinstance(evidence, list):
                    raise ReadinessError(f"{domain_id}: in-progress evidence must be an array")
                for evidence_index, path in enumerate(evidence):
                    _safe_existing_file(root, path, f"{domain_id}.criteria[{criterion!r}].evidence[{evidence_index}]")

        blockers = record.get("blockers", [])
        if not isinstance(blockers, list) or any(not isinstance(item, str) or not item.strip() for item in blockers):
            raise ReadinessError(f"{domain_id}.blockers must be an array of non-empty strings")
        if not isinstance(record.get("notes", ""), str):
            raise ReadinessError(f"{domain_id}.notes must be a string")

    release_progress = progress.get("release_gates")
    if not isinstance(release_progress, dict):
        raise ReadinessError("progress.release_gates must be an object")
    known_release_ids = {gate["id"] for gate in RELEASE_GATES}
    unknown_release_ids = set(release_progress) - known_release_ids
    if unknown_release_ids:
        raise ReadinessError(f"progress contains unknown release gates: {', '.join(sorted(unknown_release_ids))}")
    for gate_id, entry in release_progress.items():
        if not isinstance(entry, dict):
            raise ReadinessError(f"release_gates.{gate_id} must be an object")
        status = entry.get("status", "not_started")
        if status not in {"not_started", "in_progress", "verified"}:
            raise ReadinessError(f"release_gates.{gate_id}.status must be not_started, in_progress or verified")
        if status == "verified":
            _validate_verification(
                root, entry.get("evidence"), entry.get("verification"),
                f"release_gates.{gate_id}",
            )
        else:
            evidence = entry.get("evidence", [])
            if not isinstance(evidence, list):
                raise ReadinessError(f"release_gates.{gate_id}.evidence must be an array")
            for evidence_index, path in enumerate(evidence):
                _safe_existing_file(root, path, f"release_gates.{gate_id}.evidence[{evidence_index}]")

    return roadmap, progress, inventory


def build_report(root: Path = ROOT) -> dict[str, Any]:
    roadmap, progress, inventory = load_inputs(root)
    progress_domains = progress.get("domains", {})
    domain_rows: list[dict[str, Any]] = []
    total_criteria = Counter()
    open_items: list[dict[str, str]] = []

    for domain in roadmap["domains"]:
        domain_id = domain["id"]
        state = progress_domains.get(domain_id, {})
        criteria_state = state.get("criteria", {})
        criteria_rows = []
        counts = Counter()
        for requirement in domain["acceptance"]:
            entry = criteria_state.get(requirement, {})
            status = entry.get("status", "not_started")
            counts[status] += 1
            criteria_rows.append({
                "requirement": requirement,
                "status": status,
                "evidence": entry.get("evidence", []),
            })
            if status != "verified":
                open_items.append({
                    "domain_id": domain_id,
                    "domain": domain["title"],
                    "kind": "acceptance",
                    "item": requirement,
                })
        for status, count in counts.items():
            total_criteria[status] += count

        qualification = state.get("qualification", {
            "native_partially_verified": "native_partial",
            "policy_only": "specified",
            "host_only": "host_tested",
            "planned": "planned",
        }[domain["maturity"]])
        domain_rows.append({
            "id": domain_id,
            "title": domain["title"],
            "maturity": domain["maturity"],
            "qualification": qualification,
            "current_boundary": domain["current_boundary"],
            "current_evidence": domain["current_evidence"],
            "verification": domain["verification"],
            "depends_on": domain["depends_on"],
            "next_gate": domain["next_gate"],
            "criteria": criteria_rows,
            "criteria_counts": {
                "total": len(criteria_rows),
                "not_started": counts["not_started"],
                "in_progress": counts["in_progress"],
                "verified": counts["verified"],
            },
            "blockers": state.get("blockers", []),
            "notes": state.get("notes", ""),
        })

    release_rows = []
    for gate in RELEASE_GATES:
        state = progress.get("release_gates", {}).get(gate["id"], {})
        status = state.get("status", "not_started")
        release_rows.append({
            **gate,
            "status": status,
            "evidence": state.get("evidence", []),
        })
        if status != "verified":
            open_items.append({
                "domain_id": "release",
                "domain": "Final release qualification",
                "kind": "release_gate",
                "item": gate["title"],
            })

    all_domains_qemu_or_better = all(
        row["qualification"] in {"qemu_verified", "hardware_qualified"} for row in domain_rows
    )
    all_acceptance_verified = total_criteria["verified"] == sum(
        row["criteria_counts"]["total"] for row in domain_rows
    )
    all_release_verified = all(gate["status"] == "verified" for gate in release_rows)
    release_ready = all_domains_qemu_or_better and all_acceptance_verified and all_release_verified

    maturity_counts = Counter(domain["maturity"] for domain in roadmap["domains"])
    qualification_counts = Counter(row["qualification"] for row in domain_rows)
    return {
        "schema": "ivan-vhs.dak-os-readiness-report.v1",
        "generated_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "project": "DAK",
        "repository": REPOSITORY,
        "release_state": "RELEASE_READY" if release_ready else "NOT_RELEASE_READY",
        "release_ready": release_ready,
        "target": roadmap.get("baseline", {}).get("architecture", {}),
        "component_inventory": inventory,
        "summary": {
            "domain_count": len(domain_rows),
            "acceptance_total": sum(row["criteria_counts"]["total"] for row in domain_rows),
            "acceptance_verified": total_criteria["verified"],
            "acceptance_in_progress": total_criteria["in_progress"],
            "acceptance_open": total_criteria["not_started"],
            "release_gates_total": len(release_rows),
            "release_gates_verified": sum(gate["status"] == "verified" for gate in release_rows),
            "release_gates_open": sum(gate["status"] != "verified" for gate in release_rows),
            "maturity_counts": dict(sorted(maturity_counts.items())),
            "qualification_counts": dict(sorted(qualification_counts.items())),
            "catalogue_only_components": inventory["item_count"],
        },
        "domains": domain_rows,
        "release_gates": release_rows,
        "open_items": open_items,
        "methodology": {
            "evidence_rule": "A source file, policy, mockup or host test does not prove native OS behavior.",
            "acceptance_rule": "A criterion is verified only with existing repository evidence plus a passing verification record tied to a Git commit.",
            "release_rule": "All domains must be QEMU-verified or hardware-qualified, all acceptance criteria must be verified, and every final release gate must be verified.",
            "inventory_rule": "The component catalogue is a scope register only; its entries are not counted as implemented capabilities.",
        },
    }


def render_markdown(report: dict[str, Any]) -> str:
    summary = report["summary"]
    lines = [
        "# DAK OS readiness report",
        "",
        f"- Generated: {report['generated_at']}",
        f"- Release state: **{report['release_state']}**",
        f"- Critical domains: {summary['domain_count']}",
        f"- Acceptance criteria verified: {summary['acceptance_verified']}/{summary['acceptance_total']}",
        f"- Final release gates verified: {summary['release_gates_verified']}/{summary['release_gates_total']}",
        f"- Catalogue-only components: {summary['catalogue_only_components']}",
        "",
        "> The component catalogue describes scope, not implementation. A capability is not complete until its evidence and verification record satisfy the release policy.",
        "",
        "## Critical domains",
        "",
        "| Domain | Current maturity | Qualification | Verified / total | Next gate |",
        "|---|---|---|---:|---|",
    ]
    for domain in report["domains"]:
        counts = domain["criteria_counts"]
        lines.append(
            f"| {domain['title']} | {domain['maturity']} | {domain['qualification']} | "
            f"{counts['verified']}/{counts['total']} | {domain['next_gate']} |"
        )
    lines.extend(["", "## Final release gates", ""])
    for gate in report["release_gates"]:
        marker = "x" if gate["status"] == "verified" else " "
        lines.append(f"- [{marker}] **{gate['title']}** — {gate['detail']}")
    lines.extend(["", "## Remaining acceptance work", ""])
    for domain in report["domains"]:
        remaining = [item for item in domain["criteria"] if item["status"] != "verified"]
        if not remaining:
            continue
        lines.append(f"### {domain['title']}")
        lines.append(f"Next implementation gate: {domain['next_gate']}")
        for item in remaining:
            lines.append(f"- [{item['status']}] {item['requirement']}")
        if domain["blockers"]:
            lines.append("Recorded blockers:")
            lines.extend(f"- {blocker}" for blocker in domain["blockers"])
        lines.append("")
    lines.extend(["## Method", "", report["methodology"]["evidence_rule"], report["methodology"]["acceptance_rule"], report["methodology"]["release_rule"], report["methodology"]["inventory_rule"], ""])
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT, help="DAK repository root")
    parser.add_argument("--json-out", type=Path, help="write a machine-readable report")
    parser.add_argument("--markdown-out", type=Path, help="write a Markdown report")
    parser.add_argument("--require-release-ready", action="store_true", help="return non-zero until every release gate is satisfied")
    args = parser.parse_args(argv)

    try:
        report = build_report(args.root.resolve())
    except ReadinessError as error:
        print(f"OS readiness audit failed: {error}", file=sys.stderr)
        return 2

    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    if args.markdown_out:
        args.markdown_out.parent.mkdir(parents=True, exist_ok=True)
        args.markdown_out.write_text(render_markdown(report), encoding="utf-8")

    summary = report["summary"]
    print(f"DAK OS readiness: {report['release_state']}")
    print(f"Domains: {summary['domain_count']}; acceptance verified: {summary['acceptance_verified']}/{summary['acceptance_total']}")
    print(f"Release gates verified: {summary['release_gates_verified']}/{summary['release_gates_total']}")
    print(f"Catalogue scope: {summary['catalogue_only_components']} components (not implementation evidence)")
    for domain in report["domains"]:
        counts = domain["criteria_counts"]
        print(f"- {domain['id']}: {domain['maturity']} / {domain['qualification']} — {counts['verified']}/{counts['total']} verified")
    return 0 if report["release_ready"] or not args.require_release_ready else 3


if __name__ == "__main__":
    raise SystemExit(main())
