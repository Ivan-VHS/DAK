#!/usr/bin/env python3
"""Read-only, deterministic production-readiness audit for Duck OS."""
from __future__ import annotations

import argparse
import configparser
import csv
import json
import re
import sys
from dataclasses import asdict, dataclass
from pathlib import Path

EXPECTED_ITEMS = 222
SHA256 = re.compile(r"^[0-9a-fA-F]{64}$")
SHA1 = re.compile(r"^[0-9a-fA-F]{40}$")
REQUIRED = (
    "README.md", "AGENTS.md", "SECURITY.md", "CMakeLists.txt", "CMakePresets.json",
    "Makefile", "pyproject.toml", "package.json", ".gitmodules",
    "federation/repositories.v1.json", "boot/limine-toolchain.lock",
    "boot/build-release-iso.sh", "boot/test-qemu.sh", "scripts/verify_release_artifacts.py",
    "tools/realization_gate.c", ".realization/features.v1.tsv",
    ".github/workflows/realization-audit.yml",
    ".github/workflows/workflow-static-analysis.yml", ".github/workflows/secret-scan.yml",
    "native/production_readiness/CMakeLists.txt",
    "native/production_readiness/include/dak/production_readiness.h",
    "native/production_readiness/src/readiness.c", "native/production_readiness/src/main.c",
    "native/production_readiness/tests/test_readiness.c",
    "native/production_readiness/data/catalog.tsv",
    "native/production_readiness/data/evidence.template.tsv",
)


@dataclass(frozen=True)
class Finding:
    code: str
    severity: str
    title: str
    detail: str
    path: str = ""
    action: str = ""


class Auditor:
    def __init__(self, root: Path, profile: str, evidence: Path | None):
        self.root = root.resolve()
        self.profile = profile
        self.evidence = evidence
        self.findings: list[Finding] = []
        self.metrics: dict[str, int | bool | str] = {}
        self.catalog: list[dict[str, str]] = []

    def add(self, code: str, severity: str, title: str, detail: str,
            path: str = "", action: str = "") -> None:
        self.findings.append(Finding(code, severity, title, detail, path, action))

    def read(self, path: str) -> str:
        try:
            return (self.root / path).read_text(encoding="utf-8")
        except (OSError, UnicodeError):
            return ""

    def run(self) -> dict:
        self.required_files()
        self.build_contracts()
        self.boot_contracts()
        self.federation_contracts()
        self.readiness_contracts()
        self.realization_contracts()
        self.workflow_posture()
        self.security_disclosure()
        return self.report()

    def required_files(self) -> None:
        missing = [p for p in REQUIRED if not (self.root / p).is_file()]
        self.metrics["required_files"] = len(REQUIRED)
        self.metrics["missing_required_files"] = len(missing)
        for path in missing:
            self.add("REPO_FILE_MISSING", "error", "Required repository file is missing",
                     "Required by the production-audit contract.", path,
                     "Restore the file or update the audit contract in a reviewed change.")

    def build_contracts(self) -> None:
        cmake = self.read("CMakeLists.txt")
        for token in ("CMAKE_C_STANDARD 11", "CMAKE_C_STANDARD_REQUIRED ON",
                      "include(CTest)", "if(BUILD_TESTING)"):
            if token not in cmake:
                self.add("BUILD_CMAKE_CONTRACT", "error", "Root CMake contract is incomplete",
                         "Missing required token: " + token, "CMakeLists.txt",
                         "Preserve explicit C11 and CTest contracts.")
        self.metrics["root_ctest_tests"] = len(re.findall(r"\badd_test\s*\(", cmake))
        if not self.metrics["root_ctest_tests"]:
            self.add("BUILD_NO_CTEST", "error", "Root CMake has no registered tests",
                     "No add_test() calls were found.", "CMakeLists.txt",
                     "Register native contract tests under BUILD_TESTING.")
        try:
            presets = json.loads(self.read("CMakePresets.json"))
            groups = {
                "configure": {x.get("name") for x in presets.get("configurePresets", [])},
                "build": {x.get("name") for x in presets.get("buildPresets", [])},
                "test": {x.get("name") for x in presets.get("testPresets", [])},
            }
            expected = {"configure": {"dak-stage1"},
                        "build": {"dak-stage1-host", "dak-stage1-iso"},
                        "test": {"dak-stage1-tests"}}
            missing = sorted(set().union(*(expected[k] - groups[k] for k in expected)))
            if missing:
                self.add("BUILD_PRESET_MISSING", "error", "Canonical CMake preset is missing",
                         ", ".join(missing), "CMakePresets.json",
                         "Keep the Stage 1 configure, build and test presets executable.")
        except (json.JSONDecodeError, TypeError, AttributeError) as exc:
            self.add("BUILD_PRESET_INVALID", "error", "CMakePresets.json is invalid",
                     str(exc), "CMakePresets.json", "Repair the JSON and validate it in CI.")
        makefile = self.read("Makefile")
        for target in ("test-native", "test-kernel", "test-python", "test-browser"):
            if not re.search(rf"(?m)^{target}\s*:", makefile):
                self.add("BUILD_TARGET_MISSING", "error", "Unified Make target is missing",
                         target, "Makefile", "Restore the documented test target.")
        match = re.search(r"(?m)^check\s*:\s*(.*)$", makefile)
        if not match or any(x not in match.group(1) for x in
                            ("test-native", "test-kernel", "test-python", "test-browser")):
            self.add("BUILD_CHECK_INCOMPLETE", "warning", "make check omits a test layer",
                     "The check target should cover native, kernel, Python and browser tests.",
                     "Makefile", "Include all maintained test layers in make check.")

    def boot_contracts(self) -> None:
        values = {}
        for line in self.read("boot/limine-toolchain.lock").splitlines():
            if "=" in line and not line.lstrip().startswith("#"):
                key, value = line.split("=", 1)
                values[key.strip()] = value.strip()
        for key in ("LIMINE_VERSION", "LIMINE_BINARY_URL", "LIMINE_BINARY_SHA256",
                    "LIMINE_PROTOCOL_COMMIT", "LIMINE_PROTOCOL_HEADER_BLOB"):
            if not values.get(key):
                self.add("BOOT_PIN_MISSING", "error", "Boot dependency pin is missing",
                         key, "boot/limine-toolchain.lock", "Pin every boot input.")
        digest = values.get("LIMINE_BINARY_SHA256", "")
        if digest and not SHA256.fullmatch(digest):
            self.add("BOOT_PIN_DIGEST_INVALID", "error", "Boot archive digest is malformed",
                     "Expected 64 hexadecimal SHA-256 characters.", "boot/limine-toolchain.lock",
                     "Review and pin the upstream archive checksum.")
        version, url = values.get("LIMINE_VERSION", ""), values.get("LIMINE_BINARY_URL", "")
        if version and url and version not in url:
            self.add("BOOT_PIN_URL_MISMATCH", "error", "Boot version and URL disagree",
                     "Pinned version is absent from the archive URL.", "boot/limine-toolchain.lock",
                     "Update version, URL and checksum atomically.")
        release = self.read("boot/build-release-iso.sh")
        for token in ("set -Eeuo pipefail", "git submodule update --init --recursive",
                      'federate_repositories.py" validate', "boot/build-iso.sh"):
            if token not in release:
                self.add("BOOT_RELEASE_CONTRACT", "error", "Release ISO script lacks a safety step",
                         token, "boot/build-release-iso.sh", "Preserve fail-fast, pinned-source release assembly.")
        if "git submodule update --remote" in release:
            self.add("BOOT_FLOATING_SUBMODULE", "error", "Release script advances floating submodules",
                     "Release builds must use the superproject's recorded gitlinks.",
                     "boot/build-release-iso.sh", "Remove remote-tracking submodule updates.")
        qemu = self.read("boot/test-qemu.sh")
        for token in ("DAK_BOOT_OK stage=1", "capability-ledger-v1", "exceptions=0..31 idt=loaded"):
            if token not in qemu:
                self.add("BOOT_QEMU_ASSERTION", "error", "QEMU smoke assertion is missing",
                         token, "boot/test-qemu.sh", "Assert boot handoff, exception setup and ledger initialization.")

    def federation_contracts(self) -> None:
        cfg = configparser.ConfigParser()
        try:
            cfg.read_string(self.read(".gitmodules"))
            sections = cfg.sections()
            invalid = [s for s in sections if not cfg.get(s, "path", fallback="").strip()
                       or not cfg.get(s, "url", fallback="").startswith("https://")]
            self.metrics["submodule_count"] = len(sections)
            if not sections:
                self.add("FEDERATION_EMPTY", "error", "No submodules are declared",
                         ".gitmodules contains no peer repositories.", ".gitmodules",
                         "Declare peer repositories and pin their gitlinks.")
            for section in invalid:
                self.add("FEDERATION_SUBMODULE_INVALID", "error", "Submodule declaration is incomplete",
                         section, ".gitmodules", "Require a path and HTTPS URL for every peer.")
        except (configparser.Error, ValueError) as exc:
            self.add("FEDERATION_CONFIG_INVALID", "error", "Submodule configuration is invalid",
                     str(exc), ".gitmodules", "Repair the INI-style submodule configuration.")
        try:
            data = json.loads(self.read("federation/repositories.v1.json"))
            if not isinstance(data, (dict, list)):
                raise ValueError("expected object or array")
        except (json.JSONDecodeError, ValueError) as exc:
            self.add("FEDERATION_REGISTRY_INVALID", "error", "Federation registry is invalid",
                     str(exc), "federation/repositories.v1.json", "Repair the versioned registry.")

    def readiness_contracts(self) -> None:
        path = self.root / "native/production_readiness/data/catalog.tsv"
        try:
            with path.open(encoding="utf-8", newline="") as stream:
                reader = csv.DictReader(stream, delimiter="\t")
                self.catalog = list(reader)
                header = reader.fieldnames or []
            ids = [x.get("id", "").strip() for x in self.catalog]
            if header != ["id", "section_id", "section_title", "scope", "description"]:
                self.add("READINESS_CATALOG_HEADER", "error", "Readiness catalog schema changed",
                         str(header), "native/production_readiness/data/catalog.tsv",
                         "Keep the versioned catalog header stable.")
            if len(self.catalog) != EXPECTED_ITEMS or set(ids) != {str(x) for x in range(1, 223)} or len(ids) != len(set(ids)):
                self.add("READINESS_CATALOG_INVALID", "error", "Readiness catalog must contain IDs 1..222",
                         f"Found {len(self.catalog)} rows.", "native/production_readiness/data/catalog.tsv",
                         "Review catalog edits together with the C contract and tests.")
            bad_scopes = [x.get("id", "?") for x in self.catalog
                          if x.get("scope", "").strip().casefold() not in {"os", "app", "both"}]
            if bad_scopes:
                self.add("READINESS_SCOPE_INVALID", "error", "Readiness catalog has invalid scopes",
                         ", ".join(bad_scopes[:15]), "native/production_readiness/data/catalog.tsv",
                         "Use only OS, APP or BOTH.")
            self.metrics["readiness_catalog_items"] = len(self.catalog)
        except (OSError, UnicodeError, csv.Error) as exc:
            self.add("READINESS_CATALOG_UNREADABLE", "error", "Readiness catalog cannot be parsed",
                     str(exc), "native/production_readiness/data/catalog.tsv", "Restore a valid UTF-8 TSV file.")
        header_text = self.read("native/production_readiness/include/dak/production_readiness.h")
        if f"DAK_READINESS_EXPECTED_ITEMS {EXPECTED_ITEMS}U" not in header_text:
            self.add("READINESS_C_HEADER_MISMATCH", "error", "C readiness header disagrees with catalog",
                     "Expected DAK_READINESS_EXPECTED_ITEMS 222U.", "native/production_readiness/include/dak/production_readiness.h",
                     "Update the C parser contract and tests with the catalog.")
        if not re.search(r"(?m)^add_subdirectory\(\s*native/production_readiness\s*\)", self.read("CMakeLists.txt")):
            self.add("READINESS_TOOL_NOT_IN_ROOT_BUILD", "warning", "C readiness tool is outside the root build",
                     "The standalone dak-readiness CLI and its C tests are not registered in root CMake; make check does not exercise them.",
                     "native/production_readiness/CMakeLists.txt",
                     "Register this subproject or call its own CMake/CTest suite from the unified check.")
        self.check_evidence()

    def check_evidence(self) -> None:
        path = self.evidence or Path("native/production_readiness/data/evidence.tsv")
        path = path if path.is_absolute() else self.root / path
        label = str(path.relative_to(self.root)) if path.is_relative_to(self.root) else str(path)
        severity = "error" if self.profile == "release" else "warning"
        required_pairs = set()
        for item in self.catalog:
            scope, item_id = item.get("scope", "").casefold(), item.get("id", "")
            if scope in ("os", "both"):
                required_pairs.add((item_id, "os"))
            if scope in ("app", "both"):
                required_pairs.add((item_id, "app"))
        self.metrics["readiness_evidence_required_pairs"] = len(required_pairs)
        if not path.is_file():
            self.add("READINESS_EVIDENCE_MISSING", severity, "No populated evidence ledger was supplied",
                     "The evidence template is not release evidence. Supply evidence.tsv with VERIFIED records for every catalog/profile pair.",
                     label, "Collect CI, integration and target-hardware evidence before release.")
            self.metrics["readiness_evidence_records"] = 0
            self.metrics["readiness_evidence_verified_pairs"] = 0
            self.metrics["readiness_evidence_complete"] = False
            return
        try:
            with path.open(encoding="utf-8", newline="") as stream:
                reader = csv.DictReader(stream, delimiter="\t")
                rows = list(reader)
                header = reader.fieldnames or []
            expected_header = ["item_id", "profile", "status", "command", "artifact", "target", "revision"]
            if header != expected_header:
                self.add("READINESS_EVIDENCE_HEADER", "error", "Evidence ledger schema is invalid",
                         str(header), label, "Use the seven-column evidence TSV schema.")
            # expected item/profile pairs were derived before checking file presence.
            seen, verified, malformed = set(), set(), 0
            for row in rows:
                pair = (row.get("item_id", "").strip(), row.get("profile", "").strip().casefold())
                if pair not in required_pairs or pair in seen:
                    malformed += 1
                    continue
                seen.add(pair)
                if row.get("status", "").strip().casefold() == "verified" and all(
                    row.get(k, "").strip() not in ("", "-") for k in ("command", "artifact", "target", "revision")
                ):
                    verified.add(pair)
            if malformed:
                self.add("READINESS_EVIDENCE_ROWS_INVALID", "error", "Evidence contains duplicate or out-of-scope rows",
                         f"{malformed} malformed record(s).", label, "Use one valid record per applicable item/profile pair.")
            complete = bool(required_pairs) and required_pairs == verified and malformed == 0
            self.metrics["readiness_evidence_records"] = len(rows)
            self.metrics["readiness_evidence_required_pairs"] = len(required_pairs)
            self.metrics["readiness_evidence_verified_pairs"] = len(verified)
            self.metrics["readiness_evidence_complete"] = complete
            if not complete:
                self.add("READINESS_EVIDENCE_INCOMPLETE", severity, "Production evidence ledger is incomplete",
                         f"{len(verified)}/{len(required_pairs)} applicable item/profile pairs are VERIFIED with command, artifact, target and revision.",
                         label, "Attach immutable CI, integration and target-hardware evidence for each applicable requirement.")
            self.add("READINESS_EVIDENCE_LIMITATION", "info", "Evidence is not independent certification",
                     "This check validates ledger coverage and fields only; it does not authenticate artifacts, rerun tests or certify hardware.",
                     label, "Verify CI identities, artifact hashes/signatures and hardware logs during release review.")
        except (OSError, UnicodeError, csv.Error) as exc:
            self.add("READINESS_EVIDENCE_UNREADABLE", "error", "Evidence ledger cannot be parsed",
                     str(exc), label, "Restore a valid UTF-8 TSV ledger.")

    def realization_contracts(self) -> None:
        source = self.read("tools/realization_gate.c")
        workflow = self.read(".github/workflows/realization-audit.yml")
        for token in ("--self-test", "--audit", "--queue"):
            if token not in workflow:
                self.add("REALIZATION_STEP_MISSING", "error", "Realization workflow step is missing",
                         token, ".github/workflows/realization-audit.yml",
                         "Keep regression, claim-audit and remediation-queue stages.")
        if not all(token in source for token in ("IMPLEMENTED", "VERIFIED", "evidence reference is missing")):
            self.add("REALIZATION_EVIDENCE_GATE_WEAK", "error", "Realization gate lacks evidence-backed states",
                     "Expected lifecycle and evidence-path checks were not found.", "tools/realization_gate.c",
                     "Reject unverified implementation claims.")

    def workflow_posture(self) -> None:
        folder = self.root / ".github/workflows"
        files = sorted([*folder.glob("*.yml"), *folder.glob("*.yaml")]) if folder.is_dir() else []
        unpinned = implicit_permissions = 0
        privileged_checkout = []
        for path in files:
            try:
                source = path.read_text(encoding="utf-8")
            except (OSError, UnicodeError):
                self.add("WORKFLOW_UNREADABLE", "error", "Workflow file is unreadable",
                         "Unable to read as UTF-8.", str(path.relative_to(self.root)),
                         "Restore valid UTF-8 and run actionlint.")
                continue
            if not re.search(r"(?m)^permissions\s*:", source):
                implicit_permissions += 1
            for match in re.finditer(r"(?m)^\s*uses:\s*([^\s#]+)", source):
                ref = match.group(1).strip("\"'")
                if ref.startswith(("./", "docker://")) or "@" not in ref:
                    continue
                if not SHA1.fullmatch(ref.rsplit("@", 1)[1]):
                    unpinned += 1
            if re.search(r"(?m)^\s{0,2}pull_request_target\s*:", source) and re.search(
                r"(?m)^\s*uses:\s*actions/checkout@", source
            ):
                privileged_checkout.append(str(path.relative_to(self.root)))
        self.metrics.update({
            "workflow_count": len(files),
            "workflow_actions_not_sha_pinned": unpinned,
            "workflows_without_top_level_permissions": implicit_permissions,
            "pull_request_target_with_checkout": len(privileged_checkout),
        })
        if len(files) > 120:
            self.add("WORKFLOW_FLEET_LARGE", "warning", "Workflow fleet is unusually large",
                     f"Found {len(files)} workflows; overlapping checks can increase queue pressure and required-check complexity.",
                     ".github/workflows", "Consolidate duplicate gates into reusable workflows.")
        if unpinned:
            self.add("WORKFLOW_ACTIONS_UNPINNED", "warning", "Some Actions use mutable tags or branches",
                     f"{unpinned} external action references are not pinned to 40-character commit SHAs.",
                     ".github/workflows", "Pin third-party Actions to reviewed immutable commit SHAs.")
        if implicit_permissions:
            self.add("WORKFLOW_PERMISSIONS_IMPLICIT", "warning", "Some workflows rely on implicit token permissions",
                     f"{implicit_permissions} workflows omit top-level permissions.", ".github/workflows",
                     "Declare least-privilege permissions at workflow or job level.")
        for path in privileged_checkout:
            self.add("WORKFLOW_PR_TARGET_CHECKOUT_REVIEW", "warning", "Review checkout in pull_request_target workflow",
                     "Confirm untrusted PR code is not executed with privileged token context.", path,
                     "Keep privileged workflows metadata-only; run PR code in an unprivileged workflow.")
        if "actionlint" not in self.read(".github/workflows/workflow-static-analysis.yml"):
            self.add("WORKFLOW_ACTIONLINT_MISSING", "error", "actionlint gate is missing",
                     "Workflow static analysis does not call actionlint.",
                     ".github/workflows/workflow-static-analysis.yml", "Lint workflow changes.")
        if "gitleaks" not in self.read(".github/workflows/secret-scan.yml").casefold():
            self.add("WORKFLOW_SECRET_SCAN_MISSING", "error", "Gitleaks secret scan is missing",
                     "The expected history scan workflow was not found.", ".github/workflows/secret-scan.yml",
                     "Scan complete history and working tree.")

    def security_disclosure(self) -> None:
        text = self.read("SECURITY.md").casefold()
        if "experimental" not in text or "not a production os" not in text:
            self.add("SECURITY_MATURITY_DISCLOSURE", "error", "Experimental maturity disclosure is missing",
                     "SECURITY.md must state that Stage 1 is experimental and not a production OS.",
                     "SECURITY.md", "Do not claim production readiness without verified release evidence.")

    def report(self) -> dict:
        counts = {x: sum(1 for f in self.findings if f.severity == x) for x in ("error", "warning", "info")}
        status = "BLOCKED" if counts["error"] else ("REVIEW" if counts["warning"] else "PASS")
        return {
            "schema": "duck.production-audit.report.v1",
            "profile": self.profile,
            "status": status,
            "summary": {"errors": counts["error"], "warnings": counts["warning"], "info": counts["info"]},
            "metrics": self.metrics,
            "findings": [asdict(x) for x in sorted(self.findings, key=lambda f: (f.severity, f.code, f.path))],
            "limitations": [
                "Audit logic is read-only: no network access or arbitrary command execution; only an explicitly requested --output report path is written.",
                "A passing report is not an OS security certification or a substitute for booting supported target hardware.",
                "Evidence-ledger coverage does not independently authenticate artifacts or reproduce a claimed test run.",
            ],
        }


def markdown(report: dict) -> str:
    s = report["summary"]
    lines = [f"# Duck OS production audit — {report['profile']}", "",
             f"**Status: {report['status']}** · {s['errors']} error(s) · {s['warnings']} warning(s) · {s['info']} note(s)",
             "", "## Metrics", "", "| Metric | Value |", "|---|---:|"]
    lines.extend(f"| {k} | {v} |" for k, v in report["metrics"].items())
    lines.extend(["", "## Findings", ""])
    for f in report["findings"]:
        location = f" ({f['path']})" if f["path"] else ""
        lines.append(f"- **{f['severity'].upper()} · {f['code']}** — {f['title']}{location}")
        lines.append(f"  {f['detail']}")
        if f["action"]:
            lines.append(f"  Action: {f['action']}")
    lines.extend(["", "## Limitations", ""])
    lines.extend(f"- {x}" for x in report["limitations"])
    return "\n".join(lines) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--profile", choices=("development", "release"), default="development")
    parser.add_argument("--evidence", type=Path, help="populated evidence.tsv; defaults to data/evidence.tsv")
    parser.add_argument("--format", choices=("text", "markdown", "json"), default="text")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--strict", action="store_true", help="fail when warnings remain")
    args = parser.parse_args()
    report = Auditor(args.root, args.profile, args.evidence).run()
    if args.format == "json":
        output = json.dumps(report, ensure_ascii=False, indent=2, sort_keys=True) + "\n"
    elif args.format == "markdown":
        output = markdown(report)
    else:
        output = (f"Duck OS production audit [{report['profile']}]: {report['status']}\n"
                  f"Errors: {report['summary']['errors']} | Warnings: {report['summary']['warnings']} | Notes: {report['summary']['info']}\n")
        output += "".join(f"[{f['severity'].upper()}] {f['code']}: {f['title']} — {f['detail']}\n"
                          for f in report["findings"])
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(output, encoding="utf-8")
    else:
        sys.stdout.write(output)
    if report["summary"]["errors"]:
        return 1
    if args.strict and report["summary"]["warnings"]:
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
