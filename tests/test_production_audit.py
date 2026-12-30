from __future__ import annotations

import csv
import json
import tempfile
import unittest
from pathlib import Path

from tools.production_audit import Auditor, EXPECTED_ITEMS


class ProductionAuditTests(unittest.TestCase):
    def make_repo(self, root: Path) -> None:
        files = {
            "README.md": "# Duck OS\n",
            "AGENTS.md": "Engineering agreement\n",
            "SECURITY.md": "Duck OS is experimental and not a production OS.\n",
            "CMakeLists.txt": "set(CMAKE_C_STANDARD 11)\nset(CMAKE_C_STANDARD_REQUIRED ON)\ninclude(CTest)\nadd_subdirectory(native/production_readiness)\nif(BUILD_TESTING)\nadd_test(NAME one COMMAND one)\nendif()\n",
            "CMakePresets.json": json.dumps({
                "configurePresets": [{"name": "dak-stage1"}],
                "buildPresets": [{"name": "dak-stage1-host"}, {"name": "dak-stage1-iso"}],
                "testPresets": [{"name": "dak-stage1-tests"}],
            }),
            "Makefile": "check: test-native test-kernel test-python test-browser\ntest-native:\ntest-kernel:\ntest-python:\ntest-browser:\n",
            "pyproject.toml": "[project]\nname = 'fixture'\n",
            "package.json": "{}\n",
            ".gitmodules": "[submodule \"projects/Reaper\"]\npath = projects/Reaper\nurl = https://github.com/example/Reaper.git\n",
            "federation/repositories.v1.json": "{}\n",
            "boot/limine-toolchain.lock": (
                "LIMINE_VERSION=v1.2.3\n"
                "LIMINE_BINARY_URL=https://example/v1.2.3.tar.xz\n"
                f"LIMINE_BINARY_SHA256={'a' * 64}\n"
                f"LIMINE_PROTOCOL_COMMIT={'b' * 40}\n"
                f"LIMINE_PROTOCOL_HEADER_BLOB={'c' * 40}\n"
            ),
            "boot/build-release-iso.sh": (
                "set -Eeuo pipefail\ngit submodule update --init --recursive\n"
                "federate_repositories.py\" validate\nboot/build-iso.sh\n"
            ),
            "boot/test-qemu.sh": "DAK_BOOT_OK stage=1 capability-ledger-v1 exceptions=0..31 idt=loaded\n",
            "scripts/verify_release_artifacts.py": "# artifact verifier\n",
            "tools/realization_gate.c": 'IMPLEMENTED VERIFIED "evidence reference is missing"\n',
            ".realization/features.v1.tsv": "header\n",
            ".github/workflows/realization-audit.yml": "--self-test --audit --queue\n",
            ".github/workflows/workflow-static-analysis.yml": "actionlint\npermissions:\n  contents: read\n",
            ".github/workflows/secret-scan.yml": "gitleaks\npermissions:\n  contents: read\n",
            "native/production_readiness/CMakeLists.txt": "",
            "native/production_readiness/include/dak/production_readiness.h": (
                f"#define DAK_READINESS_EXPECTED_ITEMS {EXPECTED_ITEMS}U\n"
            ),
            "native/production_readiness/src/readiness.c": "",
            "native/production_readiness/src/main.c": "",
            "native/production_readiness/tests/test_readiness.c": "",
            "native/production_readiness/data/evidence.template.tsv": (
                "item_id\tprofile\tstatus\tcommand\tartifact\ttarget\trevision\n"
            ),
        }
        for name, text in files.items():
            path = root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")
        catalog = root / "native/production_readiness/data/catalog.tsv"
        catalog.parent.mkdir(parents=True, exist_ok=True)
        with catalog.open("w", encoding="utf-8", newline="") as stream:
            writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
            writer.writerow(["id", "section_id", "section_title", "scope", "description"])
            for item_id in range(1, EXPECTED_ITEMS + 1):
                writer.writerow([item_id, 1, "Core", "BOTH", f"Requirement {item_id}"])

    def test_development_profile_reports_missing_evidence_as_warning(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self.make_repo(root)
            report = Auditor(root, "development", None).run()
            codes = {item["code"] for item in report["findings"]}
            self.assertEqual(report["status"], "REVIEW")
            self.assertNotIn("REPO_FILE_MISSING", codes)
            self.assertNotIn("READINESS_CATALOG_INVALID", codes)
            self.assertIn("READINESS_EVIDENCE_MISSING", codes)

    def test_missing_root_readiness_registration_is_reported(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self.make_repo(root)
            cmake = root / "CMakeLists.txt"
            cmake.write_text(cmake.read_text(encoding="utf-8").replace(
                "add_subdirectory(native/production_readiness)", ""
            ), encoding="utf-8")
            report = Auditor(root, "development", None).run()
            self.assertIn("READINESS_TOOL_NOT_IN_ROOT_BUILD",
                          {item["code"] for item in report["findings"]})

    def test_security_maturity_disclosure_is_a_required_invariant(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self.make_repo(root)
            (root / "SECURITY.md").write_text("Ready for production.\n", encoding="utf-8")
            report = Auditor(root, "development", None).run()
            self.assertEqual(report["status"], "BLOCKED")
            self.assertIn("SECURITY_MATURITY_DISCLOSURE",
                          {item["code"] for item in report["findings"]})

    def test_release_profile_blocks_empty_evidence(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self.make_repo(root)
            ledger = root / "evidence.tsv"
            ledger.write_text(
                "item_id\tprofile\tstatus\tcommand\tartifact\ttarget\trevision\n",
                encoding="utf-8",
            )
            report = Auditor(root, "release", Path("evidence.tsv")).run()
            finding = next(x for x in report["findings"]
                           if x["code"] == "READINESS_EVIDENCE_INCOMPLETE")
            self.assertEqual(finding["severity"], "error")
            self.assertFalse(report["metrics"]["readiness_evidence_complete"])

    def test_release_profile_accepts_complete_222_item_ledger(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self.make_repo(root)
            ledger = root / "evidence.tsv"
            with ledger.open("w", encoding="utf-8", newline="") as stream:
                writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
                writer.writerow(["item_id", "profile", "status", "command", "artifact", "target", "revision"])
                for item_id in range(1, EXPECTED_ITEMS + 1):
                    for profile in ("os", "app"):
                        writer.writerow([
                            item_id, profile, "VERIFIED", "ctest",
                            f"artifacts/{item_id}-{profile}.log", "qemu-x86_64", "a" * 40,
                        ])
            report = Auditor(root, "release", Path("evidence.tsv")).run()
            self.assertEqual(report["metrics"]["readiness_evidence_verified_pairs"], 444)
            self.assertTrue(report["metrics"]["readiness_evidence_complete"])
            self.assertNotIn("READINESS_EVIDENCE_INCOMPLETE",
                             {item["code"] for item in report["findings"]})

    def test_invalid_cmake_presets_are_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self.make_repo(root)
            (root / "CMakePresets.json").write_text("{invalid", encoding="utf-8")
            report = Auditor(root, "development", None).run()
            self.assertIn("BUILD_PRESET_INVALID",
                          {item["code"] for item in report["findings"]})


if __name__ == "__main__":
    unittest.main()
