import importlib.util
import os
import tempfile
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).resolve().parents[1] / "ops" / "sovereign-git" / "scripts" / "check-config.py"
SPEC = importlib.util.spec_from_file_location("ivhs_sovereign_git_config", MODULE_PATH)
if SPEC is None or SPEC.loader is None:
    raise RuntimeError("cannot load sovereign Git host configuration checker")
CONFIG = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CONFIG)


def valid_values():
    return {
        "FORGEJO_IMAGE": "codeberg.org/forgejo/forgejo:17-rootless@sha256:" + "a" * 64,
        "POSTGRES_IMAGE": "postgres:17-alpine@sha256:" + "b" * 64,
        "CADDY_IMAGE": "caddy:2-alpine@sha256:" + "c" * 64,
        "FORGEJO_DOMAIN": "git.internal.example",
        "FORGEJO_ROOT_URL": "https://git.internal.example/",
        "FORGEJO_ACTIONS_URL": "https://git.internal.example/",
        "POSTGRES_DB": "forgejo",
        "POSTGRES_USER": "forgejo",
        "POSTGRES_PASSWORD": "A" * 64,
        "FORGEJO_ADMIN_USER": "ivhs_admin",
        "FORGEJO_ADMIN_EMAIL": "admin@git.internal.example",
        "FORGEJO_ADMIN_PASSWORD": "B" * 64,
        "FORGEJO_SSH_PORT": "2222",
    }


class SovereignGitConfigTests(unittest.TestCase):
    def make_env_file(self, directory: str, mode: int = 0o600) -> Path:
        path = Path(directory) / ".env"
        path.write_text("FORGEJO_DOMAIN=git.internal.example\n", encoding="utf-8")
        if os.name != "nt":
            path.chmod(mode)
        return path

    def test_valid_pinned_and_secret_separated_configuration(self):
        with tempfile.TemporaryDirectory() as directory:
            env_file = self.make_env_file(directory)
            CONFIG.validate(valid_values(), env_file)

    def test_rejects_image_without_digest_pin(self):
        values = valid_values()
        values["FORGEJO_IMAGE"] = "codeberg.org/forgejo/forgejo:17-rootless"
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, "sha256 digest"):
                CONFIG.validate(values, self.make_env_file(directory))

    def test_rejects_weak_or_placeholder_secret(self):
        values = valid_values()
        values["POSTGRES_PASSWORD"] = "REPLACE_ME"
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, "64 characters"):
                CONFIG.validate(values, self.make_env_file(directory))

    def test_rejects_reused_database_and_admin_secrets(self):
        values = valid_values()
        values["FORGEJO_ADMIN_PASSWORD"] = values["POSTGRES_PASSWORD"]
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, "must be different"):
                CONFIG.validate(values, self.make_env_file(directory))

    def test_rejects_http_service_url(self):
        values = valid_values()
        values["FORGEJO_ROOT_URL"] = "http://git.internal.example/"
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, "HTTPS"):
                CONFIG.validate(values, self.make_env_file(directory))

    def test_rejects_mismatched_action_host(self):
        values = valid_values()
        values["FORGEJO_ACTIONS_URL"] = "https://actions.internal.example/"
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, "FORGEJO_DOMAIN"):
                CONFIG.validate(values, self.make_env_file(directory))

    @unittest.skipIf(os.name == "nt", "POSIX file mode bits are required")
    def test_rejects_world_readable_env_file(self):
        with tempfile.TemporaryDirectory() as directory:
            env_file = self.make_env_file(directory, 0o644)
            with self.assertRaisesRegex(ValueError, "chmod 600"):
                CONFIG.validate(valid_values(), env_file)

    def test_env_parser_rejects_duplicate_keys(self):
        with tempfile.TemporaryDirectory() as directory:
            env_file = Path(directory) / ".env"
            env_file.write_text("A=one\nA=two\n", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "duplicate key"):
                CONFIG.read_env(env_file)


if __name__ == "__main__":
    unittest.main()
