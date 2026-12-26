#!/usr/bin/env python3
"""White-and-yellow graphical Duck OS dual-boot installer for the Live desktop."""
from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

HERE = Path(__file__).resolve().parent
BACKEND = HERE / "duck_installer_backend.py"
IMAGE_CANDIDATES = [
    Path("/run/live/medium/live/filesystem.squashfs"),
    Path("/lib/live/mount/medium/live/filesystem.squashfs"),
]
BG = "#F6F7F8"
PANEL = "#FFFFFF"
INK = "#17191D"
MUTED = "#68717E"
LINE = "#E3E6EA"
YELLOW = "#FFD400"
GREEN = "#21865B"
RED = "#B83A37"


class DuckInstallerApp:
    def __init__(self, root: tk.Tk, *, auto_inventory: bool = True):
        self.root = root
        self.root.title("Duck OS Installer")
        self.root.geometry("1080x760")
        self.root.minsize(900, 640)
        self.root.configure(bg=BG)
        self.disks: list[dict] = []
        self.plan: dict | None = None
        self.plan_path: Path | None = None
        self.disk_by_label: dict[str, dict] = {}
        self.extent_by_label: dict[str, dict] = {}
        self._style()
        self._build()
        if auto_inventory:
            self.refresh_inventory()
        else:
            self._set_review("Duck Installer graphical session initialized successfully.")

    def _style(self) -> None:
        style = ttk.Style()
        style.theme_use("clam")
        style.configure("TCombobox", padding=8, fieldbackground=PANEL,
                        background=PANEL, foreground=INK, arrowsize=14)
        style.configure("TCheckbutton", background=PANEL, foreground=INK,
                        font=("Arial", 10))
        style.configure("TButton", padding=(14, 9), font=("Arial", 10, "bold"))
        style.configure("Primary.TButton", background=YELLOW, foreground=INK)
        style.map("Primary.TButton",
                  background=[("active", "#F2C900"), ("disabled", "#E5E6E8")],
                  foreground=[("disabled", "#8C929A")])
        style.configure("Secondary.TButton", background="#F0F1F3", foreground=INK)

    def _build(self) -> None:
        header = tk.Frame(self.root, bg=YELLOW, height=76)
        header.pack(fill="x")
        header.pack_propagate(False)
        tk.Label(header, text="DUCK", bg=YELLOW, fg=INK,
                 font=("Arial", 18, "bold")).pack(side="left", padx=(28, 8))
        tk.Label(header, text="OS  /  INSTALLER", bg=YELLOW, fg=INK,
                 font=("Arial", 10, "bold")).pack(side="left", pady=(5, 0))
        tk.Label(header, text="SAFE DUAL BOOT", bg=YELLOW, fg=INK,
                 font=("Arial", 9, "bold")).pack(side="right", padx=28)

        shell = tk.Frame(self.root, bg=BG)
        shell.pack(fill="both", expand=True, padx=26, pady=22)

        rail = tk.Frame(shell, bg=BG, width=210)
        rail.pack(side="left", fill="y", padx=(0, 22))
        rail.pack_propagate(False)
        tk.Label(rail, text="Install Duck OS", bg=BG, fg=INK,
                 font=("Arial", 20, "bold"), anchor="w").pack(fill="x", pady=(0, 6))
        tk.Label(rail, text="Alongside your current system.", bg=BG, fg=MUTED,
                 font=("Arial", 10), anchor="w", wraplength=200,
                 justify="left").pack(fill="x", pady=(0, 28))
        for index, title in enumerate(("01  Storage", "02  Free space", "03  Review", "04  Install")):
            color = YELLOW if index == 0 else "#ECEEF0"
            item = tk.Frame(rail, bg=color, height=42)
            item.pack(fill="x", pady=4)
            item.pack_propagate(False)
            tk.Label(item, text=title, bg=color, fg=INK,
                     font=("Arial", 10, "bold"), anchor="w").pack(fill="both", padx=12)

        content = tk.Frame(shell, bg=PANEL, highlightbackground=LINE,
                           highlightthickness=1)
        content.pack(side="left", fill="both", expand=True)

        title_bar = tk.Frame(content, bg=PANEL)
        title_bar.pack(fill="x", padx=24, pady=(22, 4))
        tk.Label(title_bar, text="Choose where Duck OS will live",
                 bg=PANEL, fg=INK, font=("Arial", 17, "bold")).pack(anchor="w")
        tk.Label(content,
                 text="The installer uses existing unallocated space only. It will not resize, move, erase, or format Windows partitions.",
                 bg=PANEL, fg=MUTED, font=("Arial", 10), wraplength=770,
                 justify="left").pack(anchor="w", padx=24, pady=(0, 18))

        tk.Label(content, text="TARGET DISK", bg=PANEL, fg=MUTED,
                 font=("Arial", 9, "bold")).pack(anchor="w", padx=24)
        self.disk_var = tk.StringVar()
        self.disk_combo = ttk.Combobox(content, textvariable=self.disk_var,
                                       state="readonly")
        self.disk_combo.pack(fill="x", padx=24, pady=(7, 16))
        self.disk_combo.bind("<<ComboboxSelected>>", self._disk_changed)

        tk.Label(content, text="AVAILABLE UNALLOCATED SPACE", bg=PANEL, fg=MUTED,
                 font=("Arial", 9, "bold")).pack(anchor="w", padx=24)
        self.extent_var = tk.StringVar()
        self.extent_combo = ttk.Combobox(content, textvariable=self.extent_var,
                                         state="readonly")
        self.extent_combo.pack(fill="x", padx=24, pady=(7, 16))
        self.extent_combo.bind("<<ComboboxSelected>>", self._invalidate_plan)

        tk.Label(content, text="BACKUP DESTINATION  ·  SEPARATE DRIVE REQUIRED",
                 bg=PANEL, fg=MUTED, font=("Arial", 9, "bold")).pack(anchor="w", padx=24)
        backup_row = tk.Frame(content, bg=PANEL)
        backup_row.pack(fill="x", padx=24, pady=(7, 16))
        self.backup_var = tk.StringVar(value=str(Path.home()))
        tk.Entry(backup_row, textvariable=self.backup_var, relief="solid",
                 bd=1, highlightthickness=0, font=("Arial", 10)).pack(
                     side="left", fill="x", expand=True, ipady=8)
        tk.Button(backup_row, text="Browse", command=self.pick_backup,
                  bg="#F0F1F3", fg=INK, bd=0, padx=14,
                  font=("Arial", 9, "bold")).pack(side="left", padx=(8, 0))

        self.os_frame = tk.Frame(content, bg="#F7F8F9",
                                 highlightbackground=LINE, highlightthickness=1)
        self.os_frame.pack(fill="x", padx=24, pady=(0, 18))
        tk.Label(self.os_frame, text="SYSTEMS THAT WILL REMAIN AVAILABLE",
                 bg="#F7F8F9", fg=MUTED, font=("Arial", 9, "bold")).pack(
                     anchor="w", padx=14, pady=(12, 5))
        self.os_text = tk.Label(self.os_frame, text="Select a disk to inspect existing operating systems.",
                                bg="#F7F8F9", fg=INK, font=("Arial", 10),
                                justify="left", anchor="w", wraplength=760)
        self.os_text.pack(fill="x", padx=14, pady=(0, 12))

        self.review = tk.Text(content, height=7, wrap="word", bg="#FBFBFC",
                              fg=INK, relief="solid", bd=1, highlightthickness=0,
                              font=("Courier New", 9), padx=12, pady=10)
        self.review.pack(fill="both", expand=True, padx=24, pady=(0, 14))
        self.review.insert("1.0", "Choose a disk and a free extent, then generate the installation plan.\n")
        self.review.configure(state="disabled")

        self.reviewed_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(content,
                        text="I reviewed the exact operations and confirmed my backup is on another drive.",
                        variable=self.reviewed_var,
                        command=self._update_install_state).pack(anchor="w", padx=24, pady=(0, 8))

        confirm_label = tk.Label(content, text="TYPE THE PLAN CONFIRMATION TO ENABLE INSTALL",
                                 bg=PANEL, fg=MUTED, font=("Arial", 9, "bold"))
        confirm_label.pack(anchor="w", padx=24)
        self.confirm_var = tk.StringVar()
        self.confirm_entry = tk.Entry(content, textvariable=self.confirm_var,
                                      relief="solid", bd=1, font=("Arial", 10))
        self.confirm_entry.pack(fill="x", padx=24, pady=(7, 16), ipady=8)
        self.confirm_entry.bind("<KeyRelease>", self._update_install_state)

        footer = tk.Frame(content, bg=PANEL)
        footer.pack(fill="x", padx=24, pady=(0, 22))
        ttk.Button(footer, text="Refresh disks", style="Secondary.TButton",
                   command=self.refresh_inventory).pack(side="left")
        ttk.Button(footer, text="Recover from backup", style="Secondary.TButton",
                   command=self.recover).pack(side="left", padx=(8, 0))
        self.plan_button = ttk.Button(footer, text="Review installation plan",
                                      style="Secondary.TButton", command=self.make_plan)
        self.plan_button.pack(side="right", padx=(8, 0))
        self.install_button = ttk.Button(footer, text="Install Duck OS",
                                         style="Primary.TButton",
                                         command=self.install, state="disabled")
        self.install_button.pack(side="right")

        self.status_var = tk.StringVar(value="Ready · read-only storage scan")
        tk.Label(self.root, textvariable=self.status_var, bg="#ECEEF0",
                 fg=MUTED, anchor="w", padx=18, pady=8,
                 font=("Arial", 9)).pack(fill="x", side="bottom")

    def _backend(self, *args: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, str(BACKEND), *args],
            text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            check=False,
        )

    def _set_review(self, text: str) -> None:
        self.review.configure(state="normal")
        self.review.delete("1.0", "end")
        self.review.insert("1.0", text)
        self.review.configure(state="disabled")

    def refresh_inventory(self) -> None:
        self.plan = None
        self.plan_path = None
        self.confirm_var.set("")
        self.reviewed_var.set(False)
        self.install_button.configure(state="disabled")
        self.status_var.set("Scanning storage devices…")
        self.root.update_idletasks()
        result = self._backend("inventory")
        if result.returncode != 0:
            self._set_review(result.stderr or "Storage inventory failed.")
            self.status_var.set("Storage scan failed")
            return
        try:
            self.disks = json.loads(result.stdout)
        except json.JSONDecodeError:
            self._set_review("Storage inventory returned invalid data.")
            self.status_var.set("Storage scan failed")
            return
        self.disk_by_label.clear()
        labels = []
        for disk in self.disks:
            label = f'{disk["model"]}  ·  {disk["size_bytes"] / (1024 ** 3):.1f} GB  ·  {disk["id"]}'
            self.disk_by_label[label] = disk
            labels.append(label)
        self.disk_combo["values"] = labels
        if labels:
            self.disk_combo.current(0)
            self._disk_changed()
            self.status_var.set(f"{len(labels)} storage device(s) found")
        else:
            self.extent_combo["values"] = []
            self.os_text.configure(text="No stable-ID storage device was found.")
            self._set_review("No disks are available for safe installation.")
            self.status_var.set("No eligible storage devices")

    def _disk_changed(self, _event=None) -> None:
        self._invalidate_plan()
        disk = self.disk_by_label.get(self.disk_var.get())
        self.extent_by_label.clear()
        if not disk:
            return
        extents = []
        for extent in disk["free_extents"]:
            gib = (extent["end"] - extent["start"] + 1) * disk["sector_size"] / (1024 ** 3)
            label = f'{gib:.1f} GiB  ·  sectors {extent["start"]}–{extent["end"]}'
            self.extent_by_label[label] = extent
            extents.append(label)
        self.extent_combo["values"] = extents
        if extents:
            self.extent_combo.current(0)
        existing = disk["existing_os"]
        if existing:
            lines = [f'✓ {entry["name"]}' for entry in existing]
            self.os_text.configure(text="\n".join(lines))
        else:
            self.os_text.configure(text="No bootable existing operating system was detected.")
        if not disk.get("eligible"):
            self.status_var.set("This disk is not eligible for the current firmware/backend profile")

    def _invalidate_plan(self, _event=None) -> None:
        self.plan = None
        self.plan_path = None
        self.confirm_var.set("")
        self.reviewed_var.set(False)
        self.install_button.configure(state="disabled")
        self._set_review("The disk selection changed. Generate a fresh plan to continue.")

    def pick_backup(self) -> None:
        selected = filedialog.askdirectory(title="Choose a folder on a separate backup drive")
        if selected:
            self.backup_var.set(selected)
            self._invalidate_plan()

    def make_plan(self) -> None:
        disk = self.disk_by_label.get(self.disk_var.get())
        extent = self.extent_by_label.get(self.extent_var.get())
        if not disk or not extent:
            messagebox.showerror("Choose storage", "Select a target disk and a free extent.")
            return
        image = next((path for path in IMAGE_CANDIDATES if path.is_file()), None)
        if image is None:
            messagebox.showerror("Live image missing", "The Live ISO filesystem.squashfs was not found.")
            return
        self.status_var.set("Building and revalidating the installation plan…")
        result = self._backend(
            "plan", "--disk", disk["id"], "--extent", extent["extent_id"],
            "--backup-dir", self.backup_var.get(), "--image", str(image),
        )
        if result.returncode != 0:
            self._set_review(result.stderr or "Could not create a safe plan.")
            self.status_var.set("Plan rejected")
            return
        try:
            self.plan = json.loads(result.stdout)
        except json.JSONDecodeError:
            self.status_var.set("Plan error")
            self._set_review("The plan returned invalid data.")
            return
        fd, name = tempfile.mkstemp(prefix="duck-install-plan-", suffix=".json")
        os.close(fd)
        self.plan_path = Path(name)
        self.plan_path.write_text(json.dumps(self.plan, indent=2), encoding="utf-8")
        lines = [
            "REVIEWED TARGET",
            f'Disk: {self.plan["disk_model"]}',
            f'Stable ID: {self.plan["disk_id"]}',
            f'Firmware: {self.plan["firmware"].upper()}  /  Partition table: GPT',
            f'New partition: {self.plan["partition_bytes"] / (1024 ** 3):.1f} GiB',
            f'Minimum for this image: {self.plan["minimum_install_bytes"] / (1024 ** 3):.1f} GiB',
            f'Extent: {self.plan["extent_id"]}  [{self.plan["start_lba"]}–{self.plan["end_lba"]}]',
            "",
            "OPERATIONS",
        ]
        lines.extend(f"  {index}. {operation}" for index, operation in enumerate(self.plan["operations"], 1))
        lines.extend([
            "",
            "PROTECTED",
            "  • Existing Windows/Linux partitions are not resized, moved, deleted or formatted.",
            "  • The EFI System Partition and Microsoft loader are backed up and preserved.",
            "  • UEFI starts Duck GRUB first; the existing Windows entry remains in the menu.",
            "  • Only the newly created Duck partition is formatted as ext4.",
            "",
            "REQUIRED CONFIRMATION",
            self.plan["confirmation"],
        ])
        self._set_review("\n".join(lines))
        self.reviewed_var.set(False)
        self.status_var.set("Plan ready · review every operation and confirm the backup")
        self._update_install_state()

    def _update_install_state(self, _event=None) -> None:
        enabled = bool(
            self.plan and self.plan_path and self.reviewed_var.get()
            and self.confirm_var.get() == self.plan.get("confirmation")
        )
        self.install_button.configure(state="normal" if enabled else "disabled")

    def install(self) -> None:
        if not self.plan or not self.plan_path:
            return
        confirm = self.plan["confirmation"]
        if not self.reviewed_var.get() or self.confirm_var.get() != confirm:
            messagebox.showerror("Confirmation required", "Review the plan and enter the exact confirmation.")
            return
        message = (
            "The installer will add one partition inside the selected unallocated extent.\n\n"
            "No existing partition will be resized, moved, deleted or formatted.\n\n"
            "Continue with the reviewed operation?"
        )
        if not messagebox.askyesno("Final installation confirmation", message, icon="warning"):
            return
        plan_path = self.plan_path
        self.install_button.configure(state="disabled")
        self.plan_button.configure(state="disabled")
        self.status_var.set("Installing Duck OS · the window remains responsive")
        threading.Thread(
            target=self._install_worker,
            args=(plan_path, confirm),
            daemon=True,
        ).start()

    def _install_worker(self, plan_path: Path, confirm: str) -> None:
        result = self._backend(
            "install", "--plan-file", str(plan_path), "--confirm", confirm
        )
        self.root.after(0, lambda: self._install_finished(result))

    def _install_finished(self, result: subprocess.CompletedProcess[str]) -> None:
        if result.returncode == 0:
            self._set_review("INSTALLATION COMPLETE\n\n" + result.stdout)
            self.status_var.set("Duck OS installation completed")
            messagebox.showinfo(
                "Duck OS installed",
                "The installation was completed. Restart and choose Duck OS from the firmware boot menu.",
            )
        else:
            self._set_review("INSTALLATION DID NOT COMPLETE\n\n" + (result.stderr or result.stdout))
            self.status_var.set("Installation stopped · review recovery status")
            messagebox.showerror(
                "Installation stopped",
                result.stderr or "The installer stopped. Keep the backup drive connected and use Recover from backup if needed.",
            )
        self.plan = None
        self.plan_path = None
        self.confirm_var.set("")
        self.reviewed_var.set(False)
        self.plan_button.configure(state="normal")
        self.install_button.configure(state="disabled")

    def recover(self) -> None:
        selected = filedialog.askdirectory(
            title="Select a DuckOS-<transaction-id> recovery folder on the backup drive"
        )
        if not selected:
            return
        if not messagebox.askyesno(
            "Restore previous boot state",
            "This will remove only the failed Duck partition and restore the backed-up bootloader state. Continue?",
            icon="warning",
        ):
            return
        self.status_var.set("Verifying backup and restoring boot state…")
        self.install_button.configure(state="disabled")
        self.plan_button.configure(state="disabled")
        threading.Thread(
            target=self._recover_worker, args=(selected,), daemon=True
        ).start()

    def _recover_worker(self, backup_dir: str) -> None:
        result = self._backend("recover", "--backup-dir", backup_dir)
        self.root.after(0, lambda: self._recover_finished(result))

    def _recover_finished(self, result: subprocess.CompletedProcess[str]) -> None:
        if result.returncode == 0:
            self._set_review("RECOVERY VERIFIED\n\n" + result.stdout)
            self.status_var.set("Previous boot state restored")
            messagebox.showinfo(
                "Recovery complete",
                "The failed Duck partition was removed and the previous boot state was restored.",
            )
        else:
            self._set_review("RECOVERY NEEDS ATTENTION\n\n" + (result.stderr or result.stdout))
            self.status_var.set("Recovery could not be independently verified")
            messagebox.showerror(
                "Recovery required",
                result.stderr or "Keep the backup drive connected and seek recovery assistance.",
            )
        self.plan_button.configure(state="normal")
        self.install_button.configure(state="disabled")


def main(argv: list[str] | None = None) -> int:
    import argparse
    parser = argparse.ArgumentParser(description="Duck OS graphical installer")
    parser.add_argument("--smoke-test", action="store_true",
                        help="open and close the GUI without scanning or modifying storage")
    args = parser.parse_args(argv)
    if os.geteuid() != 0:
        print("Duck Installer must be started through the authenticated desktop launcher.", file=sys.stderr)
        return 1
    root = tk.Tk()
    DuckInstallerApp(root, auto_inventory=not args.smoke_test)
    if args.smoke_test:
        root.after(1200, root.destroy)
    root.mainloop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
