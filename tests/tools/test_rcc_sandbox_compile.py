import importlib.util
import pathlib
import platform
import shutil
import tempfile
import unittest
from unittest import mock

SCRIPT = pathlib.Path(__file__).resolve().parents[2] / "tools" / "rcc" / "rcc_sandbox_compile.py"
SPEC = importlib.util.spec_from_file_location("rcc_sandbox_compile", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
rcc = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(rcc)


class RccSandboxCompilerTests(unittest.TestCase):
    def test_rejects_parent_traversal_and_absolute_paths(self):
        for value in ("../outside.c", "/tmp/module.c", "src/../../outside.c", "C:/module.c", ""):
            with self.subTest(value=value):
                with self.assertRaises(rcc.SandboxError):
                    rcc.safe_relative_path(value)

    def test_accepts_plain_workspace_relative_paths(self):
        self.assertEqual(
            rcc.safe_relative_path("src/headphones/module.c").as_posix(),
            "src/headphones/module.c",
        )

    def test_rejects_workspace_symlink(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = pathlib.Path(temporary)
            workspace = root / "real"
            workspace.mkdir()
            alias = root / "alias"
            try:
                alias.symlink_to(workspace, target_is_directory=True)
            except (OSError, NotImplementedError):
                self.skipTest("symlink creation is unavailable")
            with self.assertRaises(rcc.SandboxError):
                rcc.resolve_workspace(str(alias))

    def test_rejects_source_symlink(self):
        with tempfile.TemporaryDirectory() as temporary:
            workspace = pathlib.Path(temporary) / "work"
            workspace.mkdir()
            real = workspace / "real.c"
            real.write_text("int value(void) { return 1; }", encoding="utf-8")
            alias = workspace / "alias.c"
            try:
                alias.symlink_to(real)
            except (OSError, NotImplementedError):
                self.skipTest("symlink creation is unavailable")
            with self.assertRaises(rcc.SandboxError):
                rcc.resolve_regular_workspace_file(workspace, "alias.c", must_exist=True)

    @unittest.skipUnless(platform.system() == "Linux", "bubblewrap compiler backend is Linux-only")
    def test_bwrap_command_is_network_isolated_and_has_fixed_c_flags(self):
        if not pathlib.Path("/usr").is_dir():
            self.skipTest("host toolchain layout is unavailable")
        with tempfile.TemporaryDirectory() as temporary:
            workspace = pathlib.Path(temporary).resolve()
            source = workspace / "module.c"
            source.write_text("int value(void) { return 1; }", encoding="utf-8")
            compiler = pathlib.Path(shutil.which("cc") or "/usr/bin/cc")
            if not compiler.exists():
                self.skipTest("C compiler is unavailable")
            compiler_root = pathlib.Path("/usr").resolve()
            resolved_compiler = compiler.resolve()
            if not rcc._inside(compiler_root, resolved_compiler):
                self.skipTest("compiler is outside /usr")
            command = rcc.build_bwrap_command(
                bwrap="/usr/bin/bwrap",
                workspace=workspace,
                toolchain_root=compiler_root,
                compiler=resolved_compiler,
                source=source,
                output=workspace / "module.so",
            )
            self.assertIn("--unshare-all", command)
            self.assertIn("--clearenv", command)
            self.assertIn("--die-with-parent", command)
            self.assertIn("--tmpfs", command)
            self.assertIn("/workspace", command)
            self.assertIn("-std=c11", command)
            self.assertIn("-fPIC", command)
            self.assertIn("-shared", command)
            self.assertIn("-Wl,-z,relro,-z,now,-z,noexecstack,-z,defs", command)

    def test_unsupported_platform_is_denied_before_compiler_launch(self):
        with tempfile.TemporaryDirectory() as temporary:
            workspace = pathlib.Path(temporary)
            with mock.patch.object(rcc.platform, "system", return_value="Windows"):
                with self.assertRaisesRegex(rcc.SandboxError, "linux-bubblewrap-only"):
                    rcc.compile_module(
                        workspace_path=str(workspace),
                        source_relative="module.c",
                        output_relative="module.so",
                        compiler_path="cc",
                        toolchain_root_path="/usr",
                        sdk_root_path=None,
                        cpu_seconds=2,
                        memory_bytes=64 * 1024 * 1024,
                        wall_seconds=5,
                        max_output_bytes=4096,
                    )

    def test_missing_bubblewrap_fails_closed(self):
        with tempfile.TemporaryDirectory() as temporary:
            workspace = pathlib.Path(temporary)
            source = workspace / "module.c"
            source.write_text("int value(void) { return 1; }", encoding="utf-8")
            with mock.patch.object(rcc.platform, "system", return_value="Linux"), \
                 mock.patch.object(rcc.shutil, "which", return_value=None):
                with self.assertRaisesRegex(rcc.SandboxError, "bubblewrap-required"):
                    rcc.compile_module(
                        workspace_path=str(workspace),
                        source_relative="module.c",
                        output_relative="module.so",
                        compiler_path="cc",
                        toolchain_root_path="/usr",
                        sdk_root_path=None,
                        cpu_seconds=2,
                        memory_bytes=64 * 1024 * 1024,
                        wall_seconds=5,
                        max_output_bytes=4096,
                    )


if __name__ == "__main__":
    unittest.main()
