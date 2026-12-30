"""Cross-platform Tk launcher for supported DAK ANTHEM Android device ports."""

from __future__ import annotations

import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from bundle import BundleError, BundleInfo, verify_bundle
from download_manager import (
    DownloadError as ReleaseDownloadError,
    ReleaseAsset,
    download_asset,
    load_release_catalog,
)
from platform_tools import (
    DeviceError,
    DeviceInfo,
    check_install_eligibility,
    discover_devices,
    flash_inactive_slot,
    load_device_profiles,
    locate_tool,
)

APP_DIR = Path(__file__).resolve().parent
DEVICE_MATRIX = APP_DIR / "devices.v1.json"
TRUST_STORE = APP_DIR / "trusted-keys.v1.json"

BG = "#08090A"
SURFACE = "#111214"
PANEL = "#191A1B"
PANEL_RAISED = "#242527"
TEXT = "#F0ECE4"
MUTED = "#999791"
RED = "#E12C28"
OLIVE = "#A0A672"
AMBER = "#D2A34C"


class AnthemInstaller(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("DAK ANTHEM · PC INSTALLER")
        self.geometry("920x700")
        self.minsize(780, 600)
        self.configure(bg=BG)

        self.adb = locate_tool("adb")
        self.fastboot = locate_tool("fastboot")
        self.devices: list[DeviceInfo] = []
        self.selected_device: DeviceInfo | None = None
        self.bundle_path: str | None = None
        self.bundle: BundleInfo | None = None
        self.install_ready = False

        self._build_style()
        self._build_ui()
        self.after(250, self.refresh_devices)

    def _build_style(self) -> None:
        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure("TFrame", background=BG)
        style.configure("Panel.TFrame", background=PANEL)
        style.configure("TLabel", background=BG, foreground=TEXT, font=("Segoe UI", 10))
        style.configure("Muted.TLabel", background=BG, foreground=MUTED, font=("Consolas", 9))
        style.configure("Panel.TLabel", background=PANEL, foreground=TEXT, font=("Segoe UI", 10))
        style.configure("Signal.TLabel", background=BG, foreground=RED, font=("Segoe UI", 10, "bold"))
        style.configure("Title.TLabel", background=BG, foreground=TEXT, font=("Segoe UI Semibold", 24, "bold"))
        style.configure("TButton", background=PANEL_RAISED, foreground=TEXT, padding=(14, 10), borderwidth=1)
        style.map("TButton", background=[("active", "#333438"), ("disabled", "#17181A")])
        style.configure("Accent.TButton", background=RED, foreground="#FFFFFF", padding=(16, 11))
        style.map("Accent.TButton", background=[("active", "#B8221F"), ("disabled", "#4B2423")])
        style.configure("Treeview", background=SURFACE, fieldbackground=SURFACE, foreground=TEXT, rowheight=30)
        style.configure("Treeview.Heading", background=PANEL_RAISED, foreground=TEXT, font=("Segoe UI", 9, "bold"))
        style.map("Treeview", background=[("selected", "#49302F")], foreground=[("selected", TEXT)])

    def _build_ui(self) -> None:
        outer = ttk.Frame(self, padding=24)
        outer.pack(fill="both", expand=True)

        header = ttk.Frame(outer)
        header.pack(fill="x")
        ttk.Label(header, text="DAK ANTHEM", style="Title.TLabel").pack(anchor="w")
        ttk.Label(header, text="PC DEVICE INSTALLER  /  ANDROID PORTS ONLY  /  SIGNED BUILDS", style="Muted.TLabel").pack(anchor="w", pady=(3, 0))
        ttk.Label(header, text="A controlled installer for explicitly supported phones — not a universal flasher.", style="Signal.TLabel").pack(anchor="w", pady=(12, 16))

        tools_row = ttk.Frame(outer)
        tools_row.pack(fill="x", pady=(0, 14))
        ttk.Button(tools_row, text="REFRESH DEVICES", command=self.refresh_devices).pack(side="left")
        ttk.Button(tools_row, text="DOWNLOAD DAK / ANTHEM", command=self.open_download_center).pack(side="left", padx=(8, 0))
        ttk.Button(tools_row, text="OPEN SIGNED BUNDLE", command=self.choose_bundle).pack(side="left", padx=(8, 0))
        ttk.Button(tools_row, text="ENTER FASTBOOT", command=self.enter_fastboot).pack(side="left", padx=(8, 0))
        self.tool_state = ttk.Label(tools_row, text=self._tool_summary(), style="Muted.TLabel")
        self.tool_state.pack(side="right")

        ttk.Label(outer, text="CONNECTED DEVICE", font=("Segoe UI", 10, "bold")).pack(anchor="w")
        device_frame = ttk.Frame(outer, style="Panel.TFrame", padding=10)
        device_frame.pack(fill="x", pady=(6, 14))
        self.device_tree = ttk.Treeview(device_frame, columns=("transport", "state", "codename"), show="headings", height=4, selectmode="browse")
        self.device_tree.heading("transport", text="TRANSPORT")
        self.device_tree.heading("state", text="STATE")
        self.device_tree.heading("codename", text="DEVICE / PRODUCT")
        self.device_tree.column("transport", width=110, stretch=False)
        self.device_tree.column("state", width=110, stretch=False)
        self.device_tree.column("codename", width=520)
        self.device_tree.pack(fill="x")
        self.device_tree.bind("<<TreeviewSelect>>", self._on_device_selected)

        ttk.Label(outer, text="INSTALL PACKAGE", font=("Segoe UI", 10, "bold")).pack(anchor="w")
        bundle_frame = ttk.Frame(outer, style="Panel.TFrame", padding=14)
        bundle_frame.pack(fill="x", pady=(6, 14))
        self.bundle_label = ttk.Label(bundle_frame, text="No package selected. Choose a signed .dakbundle archive.", style="Panel.TLabel")
        self.bundle_label.pack(anchor="w")
        ttk.Label(bundle_frame, text="The exact manifest is signature-checked against the out-of-band trust store; every image is SHA-256 checked.", background=PANEL, foreground=MUTED, font=("Consolas", 8)).pack(anchor="w", pady=(7, 0))

        ttk.Label(outer, text="COMPATIBILITY GATE", font=("Segoe UI", 10, "bold")).pack(anchor="w")
        gate_frame = ttk.Frame(outer, style="Panel.TFrame", padding=14)
        gate_frame.pack(fill="both", expand=True, pady=(6, 14))
        self.gate_title = ttk.Label(gate_frame, text="WAITING FOR A VERIFIED DEVICE PORT", style="Panel.TLabel", font=("Segoe UI", 11, "bold"))
        self.gate_title.pack(anchor="w")
        self.gate_detail = ttk.Label(gate_frame, text="No release-qualified device profile is published yet. Installation is disabled until a phone-specific boot menu, recovery path and partition map have passed validation.", style="Panel.TLabel", wraplength=820, justify="left")
        self.gate_detail.pack(anchor="w", pady=(7, 0))
        self.gate_status = ttk.Label(gate_frame, text="FLASHING DISABLED", background=PANEL, foreground=AMBER, font=("Consolas", 9, "bold"))
        self.gate_status.pack(anchor="w", pady=(12, 0))

        footer = ttk.Frame(outer)
        footer.pack(fill="x")
        ttk.Label(footer, text="No bootloader unlock, data wipe, erase, slot activation or automatic reboot is performed.", style="Muted.TLabel").pack(side="left")
        self.install_button = ttk.Button(footer, text="INSTALL TO INACTIVE SLOT", style="Accent.TButton", command=self.start_install, state="disabled")
        self.install_button.pack(side="right")

        self.status = tk.StringVar(value="Ready. Connect an Android phone with USB debugging enabled.")
        status_bar = tk.Label(outer, textvariable=self.status, bg="#151618", fg=MUTED, anchor="w", padx=10, pady=8, font=("Consolas", 9))
        status_bar.pack(fill="x", pady=(12, 0))


    def open_download_center(self) -> None:
        window = tk.Toplevel(self)
        window.title("DAK · RELEASE DOWNLOADS")
        window.geometry("880x480")
        window.minsize(680, 360)
        window.configure(bg=BG)
        self._download_window = window
        self._download_assets: list[ReleaseAsset] = []

        ttk.Label(
            window,
            text="OFFICIAL DAK RELEASES",
            style="Title.TLabel",
            font=("Segoe UI Semibold", 18, "bold"),
        ).pack(anchor="w", padx=20, pady=(18, 4))
        ttk.Label(
            window,
            text="Downloads only · SHA-256 verified · no disk or phone writes",
            style="Muted.TLabel",
        ).pack(anchor="w", padx=20, pady=(0, 12))

        frame = ttk.Frame(window, style="Panel.TFrame", padding=10)
        frame.pack(fill="both", expand=True, padx=20, pady=(0, 10))
        tree = ttk.Treeview(
            frame,
            columns=("kind", "release", "size", "status"),
            show="headings",
            selectmode="browse",
        )
        tree.heading("kind", text="PRODUCT")
        tree.heading("release", text="RELEASE")
        tree.heading("size", text="SIZE")
        tree.heading("status", text="CHANNEL")
        tree.column("kind", width=190, stretch=False)
        tree.column("release", width=300)
        tree.column("size", width=110, anchor="e", stretch=False)
        tree.column("status", width=130, stretch=False)
        tree.pack(fill="both", expand=True)
        self._download_tree = tree

        self._download_status = tk.StringVar(
            value="Reading the official GitHub Releases catalog…"
        )
        tk.Label(
            window,
            textvariable=self._download_status,
            bg=BG,
            fg=MUTED,
            anchor="w",
            justify="left",
            wraplength=820,
            padx=20,
            pady=6,
            font=("Consolas", 9),
        ).pack(fill="x")

        actions = ttk.Frame(window, padding=(20, 8, 20, 16))
        actions.pack(fill="x")
        ttk.Button(
            actions,
            text="REFRESH",
            command=self._refresh_release_catalog,
        ).pack(side="left")
        self._download_button = ttk.Button(
            actions,
            text="DOWNLOAD SELECTED",
            style="Accent.TButton",
            command=self._download_selected_release,
            state="disabled",
        )
        self._download_button.pack(side="right")
        tree.bind("<<TreeviewSelect>>", self._on_release_selected)
        self._refresh_release_catalog()

    def _refresh_release_catalog(self) -> None:
        if not hasattr(self, "_download_window") or not self._download_window.winfo_exists():
            return
        self._download_button.configure(state="disabled")
        self._download_status.set("Reading the official GitHub Releases catalog…")

        def worker() -> None:
            try:
                assets = load_release_catalog()
            except ReleaseDownloadError as exc:
                self.after(0, lambda: self._download_catalog_failed(str(exc)))
                return
            self.after(0, lambda: self._show_release_catalog(assets))

        threading.Thread(
            target=worker,
            daemon=True,
            name="dak-release-catalog",
        ).start()

    def _download_catalog_failed(self, reason: str) -> None:
        self._download_assets = []
        self._download_tree.delete(*self._download_tree.get_children())
        self._download_status.set(f"Release catalog unavailable: {reason}")

    def _show_release_catalog(self, assets: list[ReleaseAsset]) -> None:
        self._download_assets = assets
        self._download_tree.delete(*self._download_tree.get_children())
        for index, asset in enumerate(assets):
            size_mib = asset.size / (1024 * 1024)
            status = "ARCHIVAL" if asset.archival else "LATEST"
            label = (
                "DAK desktop image" if asset.kind == "dak-desktop-image"
                else "DAK ANTHEM Android bundle"
            )
            self._download_tree.insert(
                "",
                "end",
                iid=str(index),
                values=(
                    label,
                    asset.release_name,
                    f"{size_mib:.1f} MiB",
                    status,
                ),
            )
        if not assets:
            self._download_status.set(
                "No downloadable DAK images are attached to published releases yet."
            )
        else:
            archival_count = sum(1 for asset in assets if asset.archival)
            self._download_status.set(
                f"Found {len(assets)} asset(s). "
                f"{archival_count} belong to older releases and require a separate confirmation."
            )
        self._download_button.configure(state="disabled")

    def _on_release_selected(self, _event: object) -> None:
        selected = self._download_tree.selection()
        self._download_button.configure(
            state="normal" if selected else "disabled"
        )

    def _download_selected_release(self) -> None:
        selected = self._download_tree.selection()
        if not selected:
            return
        try:
            asset = self._download_assets[int(selected[0])]
        except (IndexError, ValueError):
            self._download_status.set("Selection changed. Refresh the release catalog.")
            return

        allow_archival = False
        if asset.archival:
            allow_archival = messagebox.askyesno(
                "Older release asset",
                f"{asset.name} belongs to older release {asset.tag_name}, not the newest published release.\n\n"
                "Download this archival preview anyway? It is not presented as a current installer.",
                icon="warning",
                parent=self._download_window,
            )
            if not allow_archival:
                return

        destination = filedialog.askdirectory(
            title="Choose a folder for the verified DAK download",
            parent=self._download_window,
        )
        if not destination:
            return

        self._download_button.configure(state="disabled")
        self._download_status.set(f"Downloading and verifying {asset.name}…")

        def worker() -> None:
            try:
                saved = download_asset(
                    asset,
                    destination,
                    allow_archival=allow_archival,
                )
            except ReleaseDownloadError as exc:
                self.after(0, lambda: self._release_download_failed(str(exc)))
            else:
                self.after(0, lambda: self._release_download_succeeded(saved))

        threading.Thread(
            target=worker,
            daemon=True,
            name="dak-release-download",
        ).start()

    def _release_download_failed(self, reason: str) -> None:
        self._download_status.set(f"Download rejected: {reason}")
        self._download_button.configure(state="normal")

    def _release_download_succeeded(self, saved: Path) -> None:
        self._download_status.set(
            f"Verified SHA-256 and saved {saved}. No disk or phone was modified."
        )
        self._download_button.configure(state="normal")

    def _tool_summary(self) -> str:
        adb_text = "ADB OK" if self.adb else "ADB MISSING"
        fastboot_text = "FASTBOOT OK" if self.fastboot else "FASTBOOT MISSING"
        return f"{adb_text}  ·  {fastboot_text}"

    def refresh_devices(self) -> None:
        self.adb = locate_tool("adb")
        self.fastboot = locate_tool("fastboot")
        self.tool_state.configure(text=self._tool_summary())
        self.status.set("Scanning connected devices…")
        self.install_button.configure(state="disabled")

        def worker() -> None:
            try:
                found = discover_devices(self.adb, self.fastboot)
                self.after(0, lambda: self._show_devices(found))
            except DeviceError as exc:
                self.after(0, lambda: self.status.set(f"Device scan failed: {exc}"))

        threading.Thread(target=worker, daemon=True, name="dak-device-scan").start()

    def _show_devices(self, found: list[DeviceInfo]) -> None:
        self.devices = found
        self.device_tree.delete(*self.device_tree.get_children())
        self.selected_device = None
        for index, device in enumerate(found):
            product = device.codename or device.product or "not reported"
            self.device_tree.insert("", "end", iid=str(index), values=(device.transport.upper(), device.state.upper(), product))
        if not found:
            self.status.set("No phone detected. Install Android Platform Tools and reconnect the device.")
        else:
            self.status.set(f"Detected {len(found)} device(s). Select one to inspect its compatibility state.")
        self._refresh_gate()

    def _on_device_selected(self, _event: object) -> None:
        selected = self.device_tree.selection()
        if not selected:
            return
        self.selected_device = self.devices[int(selected[0])]
        self._refresh_gate()

    def choose_bundle(self) -> None:
        path = filedialog.askopenfilename(
            title="Select a signed DAK ANTHEM bundle",
            filetypes=[("DAK ANTHEM bundle", "*.dakbundle *.zip"), ("All files", "*.*")],
        )
        if not path:
            return
        self.bundle_path = path
        try:
            self.bundle = verify_bundle(path, str(TRUST_STORE))
        except BundleError as exc:
            self.bundle = None
            self.bundle_label.configure(text=f"REJECTED · {Path(path).name}")
            self.status.set(str(exc))
            messagebox.showerror("Bundle rejected", str(exc), parent=self)
        else:
            self.bundle_label.configure(text=f"{self.bundle.release} · {self.bundle.device_codename} · {len(self.bundle.images)} image(s) · key {self.bundle.key_id}")
            self.status.set("Signed bundle verified. Checking the selected phone and device profile.")
        self._refresh_gate()

    def _refresh_gate(self) -> None:
        self.install_ready = False
        self.install_button.configure(state="disabled")
        if self.bundle is None:
            self.gate_title.configure(text="SIGNED PACKAGE REQUIRED")
            self.gate_detail.configure(text="Select a .dakbundle signed by a release key already present in trusted-keys.v1.json. Untrusted or unsigned packages are rejected.")
            self.gate_status.configure(text="FLASHING DISABLED", foreground=AMBER)
            return
        if self.selected_device is None:
            self.gate_title.configure(text="SELECT A CONNECTED PHONE")
            self.gate_detail.configure(text=f"Verified package targets {self.bundle.device_codename} / {self.bundle.soc}. Connect that exact device and select its ADB or fastboot entry.")
            self.gate_status.configure(text="FLASHING DISABLED", foreground=AMBER)
            return
        try:
            profiles = load_device_profiles(str(DEVICE_MATRIX))
        except DeviceError as exc:
            self.gate_title.configure(text="DEVICE MATRIX ERROR")
            self.gate_detail.configure(text=str(exc))
            self.gate_status.configure(text="FLASHING DISABLED", foreground=RED)
            return
        eligible, reason, profile = check_install_eligibility(self.selected_device, self.bundle, profiles)
        self.gate_title.configure(text="DEVICE QUALIFIED" if eligible else "DEVICE NOT QUALIFIED")
        detail = reason
        if profile:
            detail += f"\nProfile: {profile.get('manufacturer', 'unknown')} {profile.get('model', 'unknown')} · SoC {profile.get('soc', 'unknown')}"
        else:
            detail += "\nThe device support matrix currently contains no release-verified phone profiles."
        self.gate_detail.configure(text=detail)
        self.gate_status.configure(text="READY FOR EXPLICIT INSTALL CONFIRMATION" if eligible else "FLASHING DISABLED", foreground=OLIVE if eligible else AMBER)
        self.install_ready = eligible
        if eligible:
            self.install_button.configure(state="normal")

    def enter_fastboot(self) -> None:
        device = self.selected_device
        if not self.adb or device is None or device.transport != "adb" or device.state != "device":
            messagebox.showinfo("Fastboot mode", "Select a phone connected through ADB first.", parent=self)
            return
        if not messagebox.askyesno(
            "Restart phone",
            "Restart the selected phone into its bootloader? This does not unlock it or erase data.",
            parent=self,
        ):
            return

        def worker() -> None:
            from platform_tools import _run
            result = _run([self.adb, "-s", device.serial, "reboot", "bootloader"])
            if result.returncode != 0:
                detail = (result.stdout + result.stderr).strip()[-1000:]
                self.after(0, lambda: self.status.set(f"Could not enter fastboot: {detail}"))
            else:
                self.after(0, lambda: self.status.set("Phone is restarting into bootloader. Refresh after fastboot enumerates it."))

        threading.Thread(target=worker, daemon=True, name="dak-enter-fastboot").start()

    def start_install(self) -> None:
        if not self.install_ready or not self.selected_device or not self.bundle or not self.bundle_path or not self.fastboot:
            return
        device = self.selected_device
        bundle = self.bundle
        try:
            profiles = load_device_profiles(str(DEVICE_MATRIX))
            profile = profiles[bundle.device_codename]
        except (DeviceError, KeyError) as exc:
            messagebox.showerror("Install unavailable", str(exc), parent=self)
            return

        inactive = "b" if device.current_slot == "a" else "a"
        warning = (
            f"Install DAK ANTHEM to inactive slot {inactive.upper()} on {device.display_name}?\n\n"
            "The current active slot will not be changed. This installer will not unlock the bootloader, wipe user data, erase partitions or reboot the phone.\n\n"
            "A device-specific boot selector and recovery route must already be qualified. Keep a verified backup before proceeding."
        )
        if not messagebox.askyesno("Confirm dual-boot installation", warning, icon="warning", parent=self):
            return

        self.install_button.configure(state="disabled")
        self.status.set("Installing to the inactive slot…")

        def report(line: str) -> None:
            self.after(0, lambda: self.status.set(line))

        def worker() -> None:
            try:
                # Close the file-replacement window between review and write.
                current_bundle = verify_bundle(self.bundle_path, str(TRUST_STORE))
                if current_bundle != bundle:
                    raise DeviceError("The selected bundle changed after review. Select and verify it again.")
                target = flash_inactive_slot(
                    self.fastboot, device.serial, device, self.bundle_path,
                    current_bundle, profile, report,
                )
            except (BundleError, DeviceError, OSError) as exc:
                self.after(0, lambda: self._install_failed(str(exc)))
            else:
                self.after(0, lambda: self._install_succeeded(target))

        threading.Thread(target=worker, daemon=True, name="dak-install-worker").start()

    def _install_failed(self, reason: str) -> None:
        self.status.set(f"Install stopped: {reason}")
        messagebox.showerror("Installation stopped", reason, parent=self)
        self._refresh_gate()

    def _install_succeeded(self, target_slot: str) -> None:
        self.status.set(f"Images written to inactive slot {target_slot.upper()}. Active slot remains unchanged.")
        messagebox.showinfo(
            "Images staged",
            f"DAK ANTHEM images were written to inactive slot {target_slot.upper()}. The current slot was not changed. Use only the device's qualified boot selector to choose an OS.",
            parent=self,
        )
        self._refresh_gate()


def main() -> None:
    AnthemInstaller().mainloop()


if __name__ == "__main__":
    main()
