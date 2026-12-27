from __future__ import annotations

import hashlib
import json
import os
import sys
import tarfile
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools"
sys.path.insert(0, str(TOOLS))

import apply_overlay
import release_preflight
import validate_ecosystem


class EcosystemCalibrationTests(unittest.TestCase):
    def test_checked_in_registry_covers_all_peer_repositories(self) -> None:
        manifest = validate_ecosystem.load_json(validate_ecosystem.DEFAULT_MANIFEST)
        validate_ecosystem.validate_manifest(manifest)
        self.assertEqual(
            {item["name"] for item in manifest["repositories"]},
            validate_ecosystem.EXPECTED,
        )

    def test_sam_and_kungen_use_sha256_object_ids(self) -> None:
        manifest = validate_ecosystem.load_json(validate_ecosystem.DEFAULT_MANIFEST)
        by_name = {item["name"]: item for item in manifest["repositories"]}
        for name in ("SAM", "Kungen"):
            self.assertEqual(by_name[name]["object_format"], "sha256")
            self.assertEqual(len(by_name[name]["revision"]), 64)
        for name, item in by_name.items():
            if name not in {"SAM", "Kungen"}:
                self.assertEqual(item["object_format"], "sha1")
                self.assertEqual(len(item["revision"]), 40)

    def test_local_product_and_dak_boundaries_are_calibrated(self) -> None:
        manifest = validate_ecosystem.load_json(validate_ecosystem.DEFAULT_MANIFEST)
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            project = {
                "schema": "potreby.project.v1",
                "version": "0.4.0",
                "canonical_runtime": {"language": "Reaper", "simulation_rate_hz": 60},
                "content_policy": {
                    "allow_audio_production_modules": False,
                    "runtime_audio_claimed": False,
                    "online_pvp_claimed": False,
                },
            }
            dak = {
                "execution": {
                    "requires_user_consent": True,
                    "privileged_access": False,
                    "native_process_launch": "not-implemented",
                },
                "maturity": {
                    "native_session_service": "not-implemented",
                    "renderer": "not-implemented",
                    "online_services": "not-implemented",
                },
            }
            project_path = root / "02-Current-Source/v0.4.0/project.json"
            dak_path = root / "03-DAK-Integration/manifest.v1.json"
            project_path.parent.mkdir(parents=True)
            dak_path.parent.mkdir(parents=True)
            project_path.write_text(json.dumps(project), encoding="utf-8")
            dak_path.write_text(json.dumps(dak), encoding="utf-8")
            validate_ecosystem.validate_local_contracts(root, manifest)

            project["content_policy"]["runtime_audio_claimed"] = True
            project_path.write_text(json.dumps(project), encoding="utf-8")
            with self.assertRaises(validate_ecosystem.CalibrationError):
                validate_ecosystem.validate_local_contracts(root, manifest)

    def test_repository_paths_reject_traversal(self) -> None:
        for unsafe in ("../outside", "/absolute/path", "folder\\file"):
            with self.subTest(path=unsafe):
                with self.assertRaises(validate_ecosystem.CalibrationError):
                    validate_ecosystem.safe_relative_path(unsafe)

    def test_pinned_source_verification_checks_mixed_git_object_formats(self) -> None:
        import shutil
        import subprocess

        if shutil.which("git") is None:
            self.skipTest("git is required for the source checkout verification test")

        source = validate_ecosystem.load_json(validate_ecosystem.DEFAULT_MANIFEST)
        manifest = json.loads(json.dumps(source))
        with tempfile.TemporaryDirectory() as temporary:
            sources = Path(temporary)
            for item in manifest["repositories"]:
                checkout = sources / item["name"]
                checkout.mkdir()
                subprocess.run(
                    ["git", "init", "--quiet", f"--object-format={item['object_format']}", str(checkout)],
                    check=True,
                )
                subprocess.run(["git", "-C", str(checkout), "config", "user.name", "Potreby Test"], check=True)
                subprocess.run(["git", "-C", str(checkout), "config", "user.email", "potreby-test@example.invalid"], check=True)
                for relative in item["required_paths"]:
                    target = checkout / relative.rstrip("/")
                    if relative.endswith("/"):
                        target.mkdir(parents=True, exist_ok=True)
                        (target / "contract.txt").write_text("fixture\n", encoding="utf-8")
                    else:
                        target.parent.mkdir(parents=True, exist_ok=True)
                        target.write_text("fixture\n", encoding="utf-8")
                subprocess.run(["git", "-C", str(checkout), "add", "."], check=True)
                subprocess.run(["git", "-C", str(checkout), "commit", "--quiet", "-m", "fixture"], check=True)
                item["revision"] = subprocess.run(
                    ["git", "-C", str(checkout), "rev-parse", "HEAD"],
                    check=True, capture_output=True, text=True,
                ).stdout.strip()

            verified = validate_ecosystem.verify_sources(sources, manifest)
            self.assertEqual(len(verified), 8)
            self.assertEqual({item["object_format"] for item in verified}, {"sha1", "sha256"})
            self.assertTrue(all(item["module_path_count"] > 0 for item in verified))
            self.assertTrue(all(item["module_path_sha256"] for item in verified))
            self.assertTrue(all(item["capability_domains"] for item in verified))
            self.assertTrue(all(item["integration_rules"] for item in verified))


class OverlayApplyTests(unittest.TestCase):
    def test_overlay_dry_run_and_backup_preserving_apply(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            required = (
                "CMakeLists.txt",
                "02-Current-Source/v0.4.0/CMakeLists.txt",
                "02-Current-Source/v0.4.0/project.json",
                "03-DAK-Integration/manifest.v1.json",
                "tools/install_transaction.py",
            )
            for relative in required:
                path = root / relative
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("base checkout fixture\n", encoding="utf-8")

            existing = root / ".github/workflows/ci.yml"
            existing.parent.mkdir(parents=True, exist_ok=True)
            existing.write_text("original CI\n", encoding="utf-8")

            planned = apply_overlay.apply(root, dry_run=True)
            self.assertIn(".github/workflows/ci.yml", planned)
            self.assertEqual(existing.read_text(encoding="utf-8"), "original CI\n")

            changed = apply_overlay.apply(root)
            self.assertEqual(set(changed), set(planned))
            self.assertNotEqual(existing.read_text(encoding="utf-8"), "original CI\n")
            backups = list((root / ".potreby-calibration-backup").rglob("ci.yml"))
            self.assertEqual(len(backups), 1)
            self.assertEqual(backups[0].read_text(encoding="utf-8"), "original CI\n")
            self.assertTrue((root / "Manifests/ecosystem-calibration.v1.json").is_file())


class ReleasePreflightTests(unittest.TestCase):
    def test_version_is_read_from_explicit_project_and_cmake_files(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            project = root / "project.json"
            root_cmake = root / "root-CMakeLists.txt"
            nested_cmake = root / "nested-CMakeLists.txt"
            project.write_text(json.dumps({"version": "0.4.0"}), encoding="utf-8")
            declaration = "cmake_minimum_required(VERSION 3.20)\nproject(Potreby VERSION 0.4.0 LANGUAGES CXX)\n"
            root_cmake.write_text(declaration, encoding="utf-8")
            nested_cmake.write_text(declaration, encoding="utf-8")
            old_project, old_cmake = release_preflight.PROJECT_FILE, release_preflight.CMAKE_FILES
            try:
                release_preflight.PROJECT_FILE = project
                release_preflight.CMAKE_FILES = (root_cmake, nested_cmake)
                self.assertEqual(release_preflight.get_version(), "0.4.0")
                nested_cmake.write_text(declaration.replace("0.4.0", "0.3.0"), encoding="utf-8")
                with self.assertRaises(release_preflight.PreflightError):
                    release_preflight.get_version()
            finally:
                release_preflight.PROJECT_FILE = old_project
                release_preflight.CMAKE_FILES = old_cmake

    def test_archive_paths_reject_traversal(self) -> None:
        release_preflight.safe_member("./bin/potreby")
        for unsafe in ("../outside", "/etc/passwd", "C:/Windows/system.ini", "..\\escape"):
            with self.subTest(path=unsafe):
                with self.assertRaises(release_preflight.PreflightError):
                    release_preflight.safe_member(unsafe)

    def test_validate_stage_requires_tested_binary_identity(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            stage = root / "stage"
            binary = root / "build-potreby"
            staged_binary = stage / "bin/potreby"
            docs = stage / "share/doc/potreby"
            docs.mkdir(parents=True)
            staged_binary.parent.mkdir(parents=True, exist_ok=True)
            binary.write_bytes(b"tested executable")
            staged_binary.write_bytes(b"tested executable")
            (docs / "README.md").write_text("Potreby", encoding="utf-8")
            (docs / "LICENSE").write_text("Apache-2.0", encoding="utf-8")
            release_preflight.validate_stage(stage, binary)
            staged_binary.write_bytes(b"different binary")
            with self.assertRaises(release_preflight.PreflightError):
                release_preflight.validate_stage(stage, binary)

    def test_archive_accepts_only_verified_binary_and_docs(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            binary = root / "potreby"
            binary.write_bytes(b"tested executable")
            os.chmod(binary, 0o755)
            package = root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            with tarfile.open(package, "w:gz") as archive:
                for relative, mode, payload in (
                    ("Potreby/bin/potreby", 0o755, b"tested executable"),
                    ("Potreby/share/doc/potreby/README.md", 0o644, b"Potreby"),
                    ("Potreby/share/doc/potreby/LICENSE", 0o644, b"Apache-2.0"),
                ):
                    info = tarfile.TarInfo(relative)
                    info.mode = mode
                    info.size = len(payload)
                    import io
                    archive.addfile(info, io.BytesIO(payload))
            result = release_preflight.inspect_archive(package, binary)
            self.assertEqual(result["unapproved_media_count"], 0)
            self.assertEqual(result["binary_sha256"], release_preflight.sha256(binary))

    def test_release_set_attaches_peer_inventory_and_checksums(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            binary = root / "potreby"
            package = root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            report_path = root / "calibration.json"
            output = root / "dist"
            binary.write_bytes(b"tested binary")
            package.write_bytes(b"synthetic package bytes")
            names = sorted(validate_ecosystem.EXPECTED)
            module_paths = ["src/contract.py"]
            module_digest = hashlib.sha256("\n".join(module_paths).encode("utf-8")).hexdigest()
            report = {
                "schema": "potreby.ecosystem-calibration-report.v1",
                "target": {"repository": "Ivan-VHS/Potreby"},
                "repositories": [
                    {
                        "repository": name,
                        "revision": "a" * (64 if name in {"SAM", "Kungen"} else 40),
                        "object_format": "sha256" if name in {"SAM", "Kungen"} else "sha1",
                        "status": "verified",
                        "capability_domains": ["fixture-domain"],
                        "module_surfaces": ["src/"],
                        "integration_rules": ["verify fixture module boundary"],
                        "module_path_count": len(module_paths),
                        "module_path_sha256": module_digest,
                        "module_paths": module_paths,
                    }
                    for name in names
                ],
                "source_checkout_verification": "complete",
                "status": "pass",
            }
            report_path.write_text(json.dumps(report), encoding="utf-8")
            release_preflight.write_release_set(
                binary, package, output, "0.4.0", "refs/tags/v0.4.0", "c" * 64,
                {"member_count": 3, "unapproved_media_count": 0}, report_path,
            )
            manifest = json.loads((output / "RELEASE-MANIFEST.json").read_text(encoding="utf-8"))
            self.assertEqual(manifest["ecosystem_calibration"]["repository_count"], 8)
            sums = (output / "SHA256SUMS").read_text(encoding="utf-8")
            self.assertIn("ECOSYSTEM-CALIBRATION.json", sums)
            self.assertTrue((output / "ECOSYSTEM-CALIBRATION.json").is_file())

    def test_self_test_entrypoints(self) -> None:
        validate_ecosystem.self_test()
        release_preflight.self_test()


if __name__ == "__main__":
    unittest.main()
