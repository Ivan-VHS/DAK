from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
ROOTFS = ROOT / "rootfs"


class GraphicalSessionContractTests(unittest.TestCase):
    def read(self, relative: str) -> str:
        return (ROOT / relative).read_text(encoding="utf-8")

    def test_lightdm_session_runs_native_supervisor(self) -> None:
        desktop = self.read("rootfs/usr/share/xsessions/duckos.desktop")
        self.assertIn("Exec=/usr/bin/duckos-session", desktop)
        self.assertIn("TryExec=/usr/bin/duckos-session", desktop)
        self.assertTrue((ROOTFS / "etc/lightdm/lightdm.conf.d/50-duckos.conf").is_file())

    def test_user_target_owns_all_desktop_services(self) -> None:
        target = self.read("rootfs/usr/lib/systemd/user/duckos-session.target")
        for unit in (
            "duckos-mora-web.service",
            "duckos-mora-compositor.service",
            "duckos-mora-browser.service",
        ):
            self.assertIn(unit, target)
            self.assertTrue((ROOTFS / "usr/lib/systemd/user" / unit).is_file())

    def test_mora_web_server_is_loopback_only_and_read_only(self) -> None:
        unit = self.read("rootfs/usr/lib/systemd/user/duckos-mora-web.service")
        self.assertIn("--bind 127.0.0.1", unit)
        self.assertIn("ProtectSystem=strict", unit)
        self.assertIn("NoNewPrivileges=yes", unit)
        self.assertIn("/usr/share/duckos/mora", unit)

    def test_browser_waits_for_compositor_and_web_shell(self) -> None:
        unit = self.read("rootfs/usr/lib/systemd/user/duckos-mora-browser.service")
        self.assertIn("Requires=duckos-mora-web.service duckos-mora-compositor.service", unit)
        self.assertIn("BindsTo=duckos-mora-web.service duckos-mora-compositor.service", unit)
        self.assertIn("launch-browser", unit)

    def test_graphical_boot_target_starts_display_manager(self) -> None:
        target = self.read("rootfs/usr/lib/systemd/system/duckos-graphical.target")
        self.assertIn("Requires=display-manager.service", target)
        self.assertIn("WantedBy=graphical.target", target)

    def test_live_build_installs_rootfs_and_compiles_session(self) -> None:
        hook = self.read("packaging/live-build/0500-install-duckos.hook.chroot")
        self.assertIn('cp -a "$SOURCE/rootfs/." /', hook)
        self.assertIn("session x11-compositor session-test", hook)
        self.assertIn("duckos-graphical.target", hook)
        self.assertIn('"$SOURCE/ecosystem/mora/."', hook)

    def test_live_image_installs_a_systemd_user_session_bus(self) -> None:
        packages = self.read("packaging/live-build/duckos.list.chroot")
        self.assertIn("libpam-systemd", packages)
        self.assertIn("dbus-user-session", packages)

    def test_session_supervisor_has_a_c_contract_and_regression_test(self) -> None:
        self.assertTrue((ROOT / "native/desktop/session/session_contract.c").is_file())
        self.assertTrue((ROOT / "native/tests/test_session_contract.c").is_file())
        makefile = self.read("native/Makefile")
        self.assertIn("session-test", makefile)
        self.assertIn("x11-compositor", makefile)

    def test_browser_launcher_executes_firefox_only_after_http_ready(self) -> None:
        launcher = self.read("rootfs/usr/libexec/duckos/launch-browser.py")
        self.assertIn("urlopen(URL", launcher)
        self.assertIn('os.execv(BROWSER, [BROWSER, "--kiosk", URL])', launcher)
        self.assertIn("DEADLINE_SECONDS", launcher)


if __name__ == "__main__":
    unittest.main()
