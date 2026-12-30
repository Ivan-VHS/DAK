"""Builder-UPT — native local build and toolchain workbench."""
from __future__ import annotations

import os
import queue
import shutil
import subprocess
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

class BuilderUPT(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("Builder-UPT / Project Foundry")
        self.geometry("1380x860")
        self.minsize(1080, 700)
        self.configure(bg="#EAF0F8")
        self.project: Path | None = None
        self.project_kind = ""
        self.busy = False
        self.events: queue.Queue[tuple[str, str]] = queue.Queue()
        self._build()
        self._refresh_toolchains()
        self.after(100, self._poll_events)

    def _build(self) -> None:
        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure(".", font=("Segoe UI", 10), background="#F3F6FB", foreground="#182A45")
        style.configure("TFrame", background="#F3F6FB")
        style.configure("Panel.TFrame", background="#FFFFFF", relief="ridge", borderwidth=1)
        style.configure("TLabel", background="#FFFFFF", foreground="#182A45")
        style.configure("Muted.TLabel", foreground="#647A98")
        style.configure("Hero.TLabel", background="#102443", foreground="#F4F8FF", font=("Segoe UI Semibold", 23))
        style.configure("TButton", background="#DFE8F4", foreground="#173355", padding=(12, 9), bordercolor="#B8C9DE")
        style.map("TButton", background=[("active", "#CFDDF0"), ("pressed", "#BED0E7")])
        style.configure("Accent.TButton", background="#F0A64B", foreground="#211B13", padding=(14, 10), font=("Segoe UI Semibold", 10))
        style.map("Accent.TButton", background=[("active", "#FFC16F"), ("pressed", "#D78A32")])

        shell = ttk.Frame(self, padding=18)
        shell.pack(fill="both", expand=True)
        banner = tk.Canvas(shell, height=84, bg="#102443", highlightthickness=0)
        banner.pack(fill="x", pady=(0, 14))
        for x in range(0, 1400, 24):
            banner.create_line(x, 0, x-84, 84, fill="#1E3D64")
        banner.create_text(22, 22, text="BUILDER-UPT", anchor="nw", fill="#FFFFFF", font=("Segoe UI Semibold", 22))
        banner.create_text(24, 58, text="PROJECT FOUNDRY   /   LOCAL TOOLCHAIN · REPRODUCIBLE OUTPUT", anchor="nw", fill="#AFC7E5", font=("Cascadia Mono", 9))
        ttk.Button(shell, text="Open project folder", style="Accent.TButton", command=self.open_project).pack(anchor="e", pady=(0, 12))

        body = ttk.Frame(shell)
        body.pack(fill="both", expand=True)
        source = ttk.Frame(body, style="Panel.TFrame", padding=16)
        source.pack(side="left", fill="y")
        source.configure(width=310)
        source.pack_propagate(False)
        ttk.Label(source, text="SOURCE PACKAGE", font=("Segoe UI Semibold", 11)).pack(anchor="w")
        self.project_name = ttk.Label(source, text="No project selected", font=("Segoe UI Semibold", 15), wraplength=260)
        self.project_name.pack(anchor="w", pady=(16, 7))
        self.project_path = ttk.Label(source, text="Choose a local project folder containing CMakeLists.txt or Cargo.toml.", style="Muted.TLabel", wraplength=260)
        self.project_path.pack(anchor="w")
        ttk.Separator(source).pack(fill="x", pady=16)
        ttk.Label(source, text="DETECTED BUILD SYSTEM", style="Muted.TLabel").pack(anchor="w")
        self.kind_label = ttk.Label(source, text="—", font=("Segoe UI Semibold", 13))
        self.kind_label.pack(anchor="w", pady=(4, 12))
        ttk.Label(source, text="OUTPUT DESTINATION", style="Muted.TLabel").pack(anchor="w")
        self.output_label = ttk.Label(source, text="Per-user build cache", wraplength=260)
        self.output_label.pack(anchor="w", pady=(4, 12))
        self.build_button = ttk.Button(source, text="Configure + Build", style="Accent.TButton", command=self.start_build, state="disabled")
        self.build_button.pack(fill="x", pady=(12, 6))
        ttk.Button(source, text="Refresh toolchains", command=self._refresh_toolchains).pack(fill="x")
        ttk.Label(source, text="Source files are not rewritten. Build output is placed in the user's cache directory.",
                  style="Muted.TLabel", wraplength=260).pack(anchor="w", pady=(18, 0))

        centre = ttk.Frame(body, style="Panel.TFrame", padding=16)
        centre.pack(side="left", fill="both", expand=True, padx=12)
        ttk.Label(centre, text="BUILD MATRIX", font=("Segoe UI Semibold", 11)).pack(anchor="w")
        ttk.Label(centre, text="Choose the matching host toolchain; cross-compilers are reported separately.",
                  style="Muted.TLabel").pack(anchor="w", pady=(4, 12))
        matrix = ttk.Frame(centre)
        matrix.pack(fill="x")
        self.matrix_values = {}
        for name, detail in (("HOST", "Detected host architecture"), ("CMAKE", "Configure and compile"), ("CARGO", "Rust release profile")):
            card = ttk.Frame(matrix, style="Panel.TFrame", padding=12)
            card.pack(side="left", fill="x", expand=True, padx=(0, 8))
            ttk.Label(card, text=name, style="Muted.TLabel").pack(anchor="w")
            value = ttk.Label(card, text="Not checked", font=("Segoe UI Semibold", 12))
            value.pack(anchor="w", pady=(5, 2))
            ttk.Label(card, text=detail, style="Muted.TLabel", wraplength=145).pack(anchor="w")
            self.matrix_values[name] = value
        ttk.Label(centre, text="BUILD LOG", font=("Segoe UI Semibold", 11)).pack(anchor="w", pady=(22, 8))
        self.log = tk.Text(centre, bg="#0E1D31", fg="#DCE9FA", insertbackground="#F0A64B", relief="flat",
                           padx=12, pady=12, wrap="word", font=("Cascadia Mono", 9))
        self.log.pack(fill="both", expand=True)
        self.log.insert("1.0", "Builder-UPT is ready. Open a local CMake or Cargo project to inspect its build plan.\n")
        self.log.configure(state="disabled")

        tools = ttk.Frame(body, style="Panel.TFrame", padding=14)
        tools.pack(side="left", fill="y")
        tools.configure(width=230)
        tools.pack_propagate(False)
        ttk.Label(tools, text="TOOLCHAIN STATUS", font=("Segoe UI Semibold", 11)).pack(anchor="w")
        self.tool_list = tk.Listbox(tools, bg="#F5F8FD", fg="#1D3555", relief="flat", highlightthickness=0,
                                    font=("Cascadia Mono", 9), activestyle="none")
        self.tool_list.pack(fill="both", expand=True, pady=(12, 10))
        self.status = ttk.Label(shell, text="READY  ·  NO BUILD RUNNING", style="Muted.TLabel")
        self.status.pack(anchor="w", pady=(12, 0))

    def _refresh_toolchains(self) -> None:
        tools = ("cmake", "ninja", "clang", "gcc", "cargo", "rustc", "dotnet")
        found = {name: shutil.which(name) for name in tools}
        self.tool_list.delete(0, "end")
        for name, path in found.items():
            self.tool_list.insert("end", f"{'●' if path else '○'}  {name:<8} {'available' if path else 'not found'}")
        self.matrix_values["CMAKE"].configure(text="Available" if found["cmake"] else "Missing")
        self.matrix_values["CARGO"].configure(text="Available" if found["cargo"] else "Missing")
        self.matrix_values["HOST"].configure(text=os.environ.get("PROCESSOR_ARCHITECTURE", os.uname().machine if hasattr(os, "uname") else "Unknown"))

    def open_project(self) -> None:
        selected = filedialog.askdirectory(title="Select a local project folder")
        if not selected:
            return
        path = Path(selected)
        if (path / "CMakeLists.txt").is_file():
            kind = "CMake"
        elif (path / "Cargo.toml").is_file():
            kind = "Cargo"
        else:
            messagebox.showwarning("Unsupported project", "This first native profile accepts a CMakeLists.txt or Cargo.toml project.", parent=self)
            return
        self.project = path
        self.project_kind = kind
        self.project_name.configure(text=path.name)
        self.project_path.configure(text=str(path))
        self.kind_label.configure(text=kind)
        self.output_label.configure(text=str(self._build_root()))
        tool = shutil.which("cmake" if kind == "CMake" else "cargo")
        self.build_button.configure(state="normal" if tool else "disabled")
        self._append(f"\nPROJECT  {path}\nSYSTEM   {kind}\nOUTPUT   {self._build_root()}\n")
        self.status.configure(text="PROJECT INSPECTED  ·  READY TO BUILD" if tool else f"{kind.upper()} TOOLCHAIN MISSING")

    def _build_root(self) -> Path:
        if os.name == "nt":
            base = Path(os.environ.get("LOCALAPPDATA", Path.home() / "AppData" / "Local"))
        else:
            base = Path(os.environ.get("XDG_CACHE_HOME", Path.home() / ".cache"))
        return base / "Builder-UPT" / "builds" / (self.project.name if self.project else "unassigned")

    def _append(self, value: str) -> None:
        self.log.configure(state="normal")
        self.log.insert("end", value)
        self.log.see("end")
        self.log.configure(state="disabled")

    def start_build(self) -> None:
        if self.busy or not self.project:
            return
        command = "CMake configure + build" if self.project_kind == "CMake" else "Cargo release build"
        if not messagebox.askyesno("Confirm local build", f"Run {command}?\n\nBuild outputs are written outside the source tree.", parent=self):
            return
        self.busy = True
        self.build_button.configure(state="disabled")
        self.status.configure(text="BUILD RUNNING  ·  SOURCE TREE LEFT UNCHANGED")
        threading.Thread(target=self._build_worker, daemon=True).start()

    def _run_step(self, command: list[str], env: dict[str, str]) -> int:
        self.events.put(("line", "$ " + " ".join(command)))
        process = subprocess.Popen(command, cwd=str(self.project), env=env, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace")
        assert process.stdout is not None
        for line in process.stdout:
            self.events.put(("line", line.rstrip()))
        return process.wait()

    def _build_worker(self) -> None:
        assert self.project is not None
        ok = True
        try:
            output = self._build_root()
            output.mkdir(parents=True, exist_ok=True)
            env = os.environ.copy()
            if self.project_kind == "CMake":
                steps = [
                    ["cmake", "-S", str(self.project), "-B", str(output), "-DCMAKE_BUILD_TYPE=Release"],
                    ["cmake", "--build", str(output), "--config", "Release", "--parallel"],
                ]
            else:
                env["CARGO_TARGET_DIR"] = str(output / "target")
                steps = [["cargo", "build", "--manifest-path", str(self.project / "Cargo.toml"), "--release"]]
            for command in steps:
                code = self._run_step(command, env)
                if code != 0:
                    self.events.put(("line", f"STEP FAILED  ·  exit code {code}"))
                    ok = False
                    break
        except OSError as error:
            self.events.put(("line", f"BUILD ERROR  ·  {error}"))
            ok = False
        self.events.put(("done", "BUILD SUCCEEDED" if ok else "BUILD FAILED"))

    def _poll_events(self) -> None:
        try:
            while True:
                kind, value = self.events.get_nowait()
                if kind == "line":
                    self._append(value + "\n")
                else:
                    self.busy = False
                    self.build_button.configure(state="normal" if self.project else "disabled")
                    self.status.configure(text=value)
                    self._append("\n" + value + "\n")
        except queue.Empty:
            pass
        self.after(100, self._poll_events)

if __name__ == "__main__":
    BuilderUPT().mainloop()
