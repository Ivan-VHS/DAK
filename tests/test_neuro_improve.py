from __future__ import annotations

import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPOSITORY_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPOSITORY_ROOT / "agent"))
import neuro_improve  # noqa: E402


class NeuroImproveTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        compiler = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
        if not compiler:
            raise unittest.SkipTest("a C compiler is required for the native-gate integration tests")
        cls.temp_root = Path(tempfile.mkdtemp(prefix="dak-neuro-tests-"))
        if os.name == "nt":
            cls.library = cls.temp_root / "dak_neuro_policy.dll"
            command = [compiler, "-shared", "-DDAK_NEURO_POLICY_BUILD", "-I", str(REPOSITORY_ROOT / "include"), str(REPOSITORY_ROOT / "src" / "neuro_policy.c"), "-o", str(cls.library)]
        elif sys.platform == "darwin":
            cls.library = cls.temp_root / "libdak_neuro_policy.dylib"
            command = [compiler, "-dynamiclib", "-fPIC", "-DDAK_NEURO_POLICY_BUILD", "-I", str(REPOSITORY_ROOT / "include"), str(REPOSITORY_ROOT / "src" / "neuro_policy.c"), "-o", str(cls.library)]
        else:
            cls.library = cls.temp_root / "libdak_neuro_policy.so"
            command = [compiler, "-shared", "-fPIC", "-DDAK_NEURO_POLICY_BUILD", "-I", str(REPOSITORY_ROOT / "include"), str(REPOSITORY_ROOT / "src" / "neuro_policy.c"), "-o", str(cls.library)]
        built = subprocess.run(command, capture_output=True, text=True, check=False)
        if built.returncode != 0:
            raise RuntimeError(f"native policy test library did not build: {built.stderr}")
        cls.gate = neuro_improve.NativeGate(cls.library)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.temp_root, ignore_errors=True)

    def test_native_gate_distinguishes_safe_and_protected_code(self):
        safe = self.gate.check("agent/neuro_improve.py", 100, 1)
        protected = self.gate.check("kernel/core/page.c", 100, 1)
        rejected = self.gate.check("../secrets.py", 100, 1)
        self.assertEqual(safe.decision, 1)
        self.assertEqual(protected.decision, 2)
        self.assertEqual(rejected.decision, 0)

    def test_secret_redaction(self):
        source = 'API_KEY = "sk-example-secret-value"\nAuthorization: Bearer ghp_abcdefghijklmnopqrstuvwxyz123456\n'
        safe = neuro_improve.redact_secrets(source)
        self.assertNotIn("sk-example-secret-value", safe)
        self.assertNotIn("ghp_abcdefghijklmnopqrstuvwxyz123456", safe)
        self.assertIn("[REDACTED]", safe)

    def test_endpoint_requires_tls_for_remote_provider(self):
        with self.assertRaises(RuntimeError):
            neuro_improve.validate_endpoint("http://example.com/v1/chat/completions")
        self.assertEqual(neuro_improve.validate_endpoint("http://127.0.0.1:9000/v1/chat/completions"), "http://127.0.0.1:9000/v1/chat/completions")

    def test_patch_validator_accepts_only_existing_safe_source(self):
        with tempfile.TemporaryDirectory(prefix="dak-neuro-repo-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            subprocess.run(["git", "config", "user.email", "neuro-test@example.invalid"], cwd=root, check=True)
            subprocess.run(["git", "config", "user.name", "DAK Neuro Tests"], cwd=root, check=True)
            (root / "src").mkdir()
            source = root / "src" / "sample.py"
            source.write_text("value = 1\n", encoding="utf-8")
            subprocess.run(["git", "add", "src/sample.py"], cwd=root, check=True)
            subprocess.run(["git", "commit", "-qm", "baseline"], cwd=root, check=True)
            patch = (
                "diff --git a/src/sample.py b/src/sample.py\n"
                "index 4d8b3b2..2d8b4be 100644\n"
                "--- a/src/sample.py\n"
                "+++ b/src/sample.py\n"
                "@@ -1 +1 @@\n"
                "-value = 1\n"
                "+value = 2\n"
            )
            patch = patch.replace("index 4d8b3b2..2d8b4be 100644\n", "")
            paths = neuro_improve.validate_patch(patch, root, self.gate)
            self.assertEqual(paths, ["src/sample.py"])

    def test_patch_headers_cannot_redirect_to_another_file(self):
        with tempfile.TemporaryDirectory(prefix="dak-neuro-repo-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            patch = (
                "diff --git a/src/safe.py b/src/safe.py\n"
                "--- a/kernel/protected.c\n"
                "+++ b/kernel/protected.c\n"
                "@@ -1 +1 @@\n-old\n+new\n"
            )
            with self.assertRaises(RuntimeError):
                neuro_improve.validate_patch(patch, root, self.gate)

    def test_patch_headers_cannot_redirect_to_another_path(self):
        with tempfile.TemporaryDirectory(prefix="dak-neuro-repo-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            patch = (
                "diff --git a/src/safe.py b/src/safe.py\n"
                "--- a/kernel/protected.c\n+++ b/kernel/protected.c\n@@ -1 +1 @@\n-old\n+new\n"
            )
            with self.assertRaises(RuntimeError):
                neuro_improve.validate_patch(patch, root, self.gate)

    def test_patch_validator_rejects_traversal_and_protected_areas(self):
        with tempfile.TemporaryDirectory(prefix="dak-neuro-repo-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            for path in ("../outside.py", "kernel/secret.c", ".github/workflows/ci.py"):
                patch = (
                    f"diff --git a/{path} b/{path}\n"
                    f"--- a/{path}\n+++ b/{path}\n@@ -1 +1 @@\n-old\n+new\n"
                )
                with self.subTest(path=path), self.assertRaises(RuntimeError):
                    neuro_improve.validate_patch(patch, root, self.gate)

    def test_patch_apply_requires_exact_hash_and_unchanged_head(self):
        with tempfile.TemporaryDirectory(prefix="dak-neuro-apply-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            subprocess.run(["git", "config", "user.email", "neuro-test@example.invalid"], cwd=root, check=True)
            subprocess.run(["git", "config", "user.name", "DAK Neuro Tests"], cwd=root, check=True)
            (root / "src").mkdir()
            (root / "src" / "sample.py").write_text("value = 1\n", encoding="utf-8")
            subprocess.run(["git", "add", "src/sample.py"], cwd=root, check=True)
            subprocess.run(["git", "commit", "-qm", "baseline"], cwd=root, check=True)
            head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=root, text=True, capture_output=True, check=True).stdout.strip()
            patch = (
                "diff --git a/src/sample.py b/src/sample.py\n"
                "--- a/src/sample.py\n+++ b/src/sample.py\n@@ -1 +1 @@\n-value = 1\n+value = 7\n"
            )
            digest = hashlib.sha256(patch.encode("utf-8")).hexdigest()
            proposal = {
                "schema": "dak.neuro-proposal.v1",
                "base_commit": head,
                "patch": patch,
                "patch_sha256": digest,
                "patch_paths": ["src/sample.py"],
            }
            with self.assertRaises(RuntimeError):
                neuro_improve.apply_proposal(root, proposal, "0" * 64, self.gate)
            changed_paths = neuro_improve.apply_proposal(root, proposal, digest, self.gate)
            self.assertEqual(changed_paths, ["src/sample.py"])
            self.assertEqual((root / "src" / "sample.py").read_text(encoding="utf-8"), "value = 7\n")


if __name__ == "__main__":
    unittest.main()
