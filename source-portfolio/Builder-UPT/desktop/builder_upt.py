"""Builder-UPT native desktop workbench. Built with Python's Tk toolkit."""
from __future__ import annotations
import json
import queue
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from builder_upt.detect import detect_project, inventory
from builder_upt.errors import BuilderError
from builder_upt.executor import run_plan
from builder_upt.manifest import load_manifest
from builder_upt.planner import build_plan
from builder_upt.safety import safe_output_root
from builder_upt.executor import default_cache_root

BG = "#0B0D10"
PANEL = "#14181D"
PANEL_HI = "#1B2229"
LINE = "#303841"
TEXT = "#F1F4F6"
MUTED = "#89949D"
ACCENT = "#FFD400"
GREEN = "#8DD89C"
RED = "#FF8C82"

class BuilderWorkbench(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("Builder-UPT · Project Foundry")
        self.geometry("1360x860")
        self.minsize(1040, 680)
        self.configure(bg=BG)
        self.project = None
        self.manifest = None
        self.plan = None
        self.busy = False
        self.events: queue.Queue[tuple[str, str]] = queue.Queue()
        self._style()
        self._layout()
        self._refresh_toolchains()
        self.after(100, self._poll)
        self.bind("<Control-o>", lambda _event: self.open_project())
        self.bind("<Control-r>", lambda _event: self.prepare_build())

    def _style(self) -> None:
        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure(".", background=BG, foreground=TEXT, font=("Segoe UI", 10))
        style.configure("TFrame", background=BG)
        style.configure("Panel.TFrame", background=PANEL)
        style.configure("TLabel", background=PANEL, foreground=TEXT)
        style.configure("Muted.TLabel", background=PANEL, foreground=MUTED)
        style.configure("Accent.TButton", background=ACCENT, foreground="#101214", padding=(15, 10), borderwidth=0,
                        font=("Segoe UI Semibold", 10))
        style.map("Accent.TButton", background=[("active", "#FFE45C"), ("disabled", "#645A20")])
        style.configure("Quiet.TButton", background=PANEL_HI, foreground=TEXT, padding=(12, 9), borderwidth=0)
        style.map("Quiet.TButton", background=[("active", "#29323B")])
        style.configure("Treeview", background=PANEL, fieldbackground=PANEL, foreground=TEXT, rowheight=29,
                        borderwidth=0, font=("Segoe UI", 9))
        style.configure("Treeview.Heading", background=PANEL_HI, foreground=MUTED, relief="flat", font=("Segoe UI Semibold", 9))
        style.map("Treeview", background=[("selected", "#343C42")], foreground=[("selected", TEXT)])

    def _card(self, parent: tk.Widget, title: str) -> ttk.Frame:
        frame = ttk.Frame(parent, style="Panel.TFrame", padding=14)
        ttk.Label(frame, text=title, foreground=ACCENT, font=("Segoe UI Semibold", 9)).pack(anchor="w", pady=(0, 10))
        return frame

    def _layout(self) -> None:
        shell = tk.Frame(self, bg=BG, padx=22, pady=18)
        shell.pack(fill="both", expand=True)
        header = tk.Frame(shell, bg=BG)
        header.pack(fill="x", pady=(0, 17))
        brand = tk.Frame(header, bg=BG)
        brand.pack(side="left")
        tk.Label(brand, text="B", bg=ACCENT, fg="#111315", font=("Segoe UI Black", 19), width=2, height=1).pack(side="left", padx=(0, 12))
        titles = tk.Frame(brand, bg=BG)
        titles.pack(side="left")
        tk.Label(titles, text="BUILDER-UPT", bg=BG, fg=TEXT, font=("Segoe UI Semibold", 19)).pack(anchor="w")
        tk.Label(titles, text="PROJECT FOUNDRY   /   BUILD · VERIFY · PACKAGE", bg=BG, fg=MUTED, font=("Consolas", 8)).pack(anchor="w", pady=(3, 0))
        ttk.Button(header, text="OPEN PROJECT  ↗", style="Accent.TButton", command=self.open_project).pack(side="right")

        self.status_var = tk.StringVar(value="STANDBY  /  NO PROJECT")
        status = tk.Label(shell, textvariable=self.status_var, bg="#11161A", fg=ACCENT, anchor="w", padx=12, pady=8,
                          font=("Consolas", 9))
        status.pack(fill="x", pady=(0, 13))

        columns = tk.Frame(shell, bg=BG)
        columns.pack(fill="both", expand=True)
        left = tk.Frame(columns, bg=BG, width=290)
        left.pack(side="left", fill="y")
        left.pack_propagate(False)
        centre = tk.Frame(columns, bg=BG)
        centre.pack(side="left", fill="both", expand=True, padx=12)
        right = tk.Frame(columns, bg=BG, width=250)
        right.pack(side="left", fill="y")
        right.pack_propagate(False)

        source = self._card(left, "01  /  SOURCE PACKAGE")
        source.pack(fill="x", pady=(0, 12))
        self.project_title = tk.Label(source, text="No project selected", bg=PANEL, fg=TEXT,
                                      font=("Segoe UI Semibold", 15), anchor="w", justify="left", wraplength=250)
        self.project_title.pack(fill="x")
        self.project_path = tk.Label(source, text="Open a project folder to inspect its build system.",
                                     bg=PANEL, fg=MUTED, font=("Segoe UI", 9), anchor="w", justify="left", wraplength=250)
        self.project_path.pack(fill="x", pady=(7, 12))
        self.detected = tk.Label(source, text="BUILD SYSTEM  /  —", bg=PANEL_HI, fg=ACCENT,
                                 font=("Consolas", 9), padx=9, pady=8, anchor="w")
        self.detected.pack(fill="x")
        self.output_text = tk.Label(source, text="OUTPUT  /  per-user cache", bg=PANEL, fg=MUTED,
                                    font=("Consolas", 8), anchor="w", justify="left", wraplength=250)
        self.output_text.pack(fill="x", pady=(12, 3))
        self.plan_button = ttk.Button(source, text="VALIDATE BUILD PLAN", style="Quiet.TButton", command=self.prepare_build)
        self.plan_button.pack(fill="x", pady=(10, 6))
        self.build_button = ttk.Button(source, text="CONFIRM + BUILD  →", style="Accent.TButton", command=self.start_build, state="disabled")
        self.build_button.pack(fill="x")
        self.package_button = ttk.Button(source, text="CREATE PORTABLE ZIP", style="Quiet.TButton", command=self.package_project, state="disabled")
        self.package_button.pack(fill="x", pady=(7, 0))
        tk.Label(source, text="Source tree stays untouched. Build output is isolated in the user's cache directory.",
                 bg=PANEL, fg=MUTED, font=("Segoe UI", 8), wraplength=245, justify="left").pack(anchor="w", pady=(14, 0))

        matrix = self._card(centre, "02  /  BUILD MATRIX")
        matrix.pack(fill="x", pady=(0, 12))
        self.matrix = ttk.Treeview(matrix, columns=("status", "version", "path"), show="headings", height=6)
        for key, title, width in (("status", "TOOLCHAIN", 110), ("version", "STATUS / VERSION", 180), ("path", "EXECUTABLE", 320)):
            self.matrix.heading(key, text=title)
            self.matrix.column(key, width=width, anchor="w")
        self.matrix.pack(fill="x")

        log_panel = self._card(centre, "03  /  EXECUTION CONSOLE")
        log_panel.pack(fill="both", expand=True)
        self.log = tk.Text(log_panel, bg="#080A0C", fg="#D9E0E5", insertbackground=ACCENT, relief="flat",
                           font=("Cascadia Mono", 9), padx=13, pady=12, wrap="word", height=18,
                           selectbackground="#38424A", highlightthickness=1, highlightbackground=LINE)
        self.log.pack(fill="both", expand=True)
        self.log.insert("1.0", "Builder-UPT is ready.\n\nOpen a project to inspect supported manifests and installed toolchains.\n")
        self.log.configure(state="disabled")

        detail = self._card(right, "04  /  RELEASE CONTROL")
        detail.pack(fill="x", pady=(0, 12))
        self.release_status = tk.Label(detail, text="NOT PREPARED", bg=PANEL_HI, fg=MUTED,
                                       font=("Consolas", 9), pady=10)
        self.release_status.pack(fill="x")
        self.target_var = tk.StringVar(value="Detected target")
        tk.Label(detail, textvariable=self.target_var, bg=PANEL, fg=TEXT, font=("Segoe UI Semibold", 11),
                 wraplength=200, justify="left").pack(anchor="w", pady=(13, 5))
        tk.Label(detail, text="PLAN ONLY until you explicitly confirm. No remote execution, no hidden shell, no source rewriting.",
                 bg=PANEL, fg=MUTED, font=("Segoe UI", 8), wraplength=205, justify="left").pack(anchor="w")
        ttk.Button(detail, text="REFRESH TOOLCHAINS", style="Quiet.TButton", command=self._refresh_toolchains).pack(fill="x", pady=(14, 0))

        about = self._card(right, "05  /  SUPPORTED INPUTS")
        about.pack(fill="x")
        tk.Label(about, text="CMake · Cargo · .NET · Go\nPython · Node · Java · Make\n\nNative desktop / CLI\nPortable ZIP + SHA-256", bg=PANEL,
                 fg=MUTED, font=("Segoe UI", 9), justify="left").pack(anchor="w")

    def _append(self, value: str) -> None:
        self.log.configure(state="normal")
        self.log.insert("end", value + ("" if value.endswith("\n") else "\n"))
        self.log.see("end")
        self.log.configure(state="disabled")

    def _refresh_toolchains(self) -> None:
        for item in self.matrix.get_children():
            self.matrix.delete(item)
        for tool in inventory():
            status = tool.version or ("available" if tool.available else "not installed")
            self.matrix.insert("", "end", values=(tool.name, status, tool.executable or "—"))

    def open_project(self) -> None:
        selected = filedialog.askdirectory(title="Select project folder")
        if not selected:
            return
        try:
            from builder_upt.detect import detect_project
            self.project = detect_project(Path(selected))
        except BuilderError as error:
            messagebox.showwarning("Project not recognized", f"{error.code}: {error.message}", parent=self)
            return
        self.project_title.configure(text=self.project.name)
        self.project_path.configure(text=str(self.project.root))
        self.detected.configure(text=f"BUILD SYSTEM  /  {self.project.kind.upper()}")
        output = safe_output_root(default_cache_root(), self.project.root)
        self.output_text.configure(text=f"OUTPUT  /  {output}")
        self.package_button.configure(state="normal")
        self.build_button.configure(state="disabled")
        self.plan = None
        self._append(f"\nPROJECT  {self.project.root}\nDETECTED {self.project.kind}\nCACHE    {output}")
        self.status_var.set("PROJECT INSPECTED  /  VALIDATE PLAN TO CONTINUE")
        self.release_status.configure(text="INSPECTED", fg=ACCENT)
        self.target_var.set(f"Detected: {self.project.kind}")

    def prepare_build(self) -> None:
        if not self.project:
            messagebox.showinfo("No project", "Open a project folder first.", parent=self)
            return
        path = self.project.root / "builder-upt.json"
        if not path.is_file():
            messagebox.showwarning("Manifest required", "Run `builder-upt init` in this project, then review builder-upt.json.", parent=self)
            return
        try:
            self.manifest = load_manifest(path)
            target = self.manifest["targets"][0]
            self.plan = build_plan(self.manifest["project_id"], target, target["steps"])
        except (BuilderError, KeyError, IndexError) as error:
            messagebox.showerror("Build plan rejected", str(error), parent=self)
            self.plan = None
            return
        self.build_button.configure(state="normal")
        self.release_status.configure(text="PLAN VALIDATED", fg=GREEN)
        self.target_var.set(f"Target: {self.plan.target_id}\nSteps: {len(self.plan.ordered_steps)}")
        self.status_var.set("PLAN VALIDATED  /  AWAITING EXPLICIT BUILD CONFIRMATION")
        self._append("\nPLAN VALIDATED — commands have not been run.")
        for step in self.plan.ordered_steps:
            self._append(f"  {step.step_id}: {' '.join(step.argv)}")

    def start_build(self) -> None:
        if self.busy or not self.project or not self.plan:
            return
        output = safe_output_root(default_cache_root(), self.project.root)
        if not messagebox.askyesno("Confirm build execution",
                                   f"Run {len(self.plan.ordered_steps)} declared step(s)?\n\nOutput: {output}\n\nOnly direct argv commands will run.", parent=self):
            return
        self.busy = True
        self.build_button.configure(state="disabled")
        self.status_var.set("BUILD RUNNING  /  SOURCE TREE UNCHANGED")
        self.release_status.configure(text="BUILDING", fg=ACCENT)
        threading.Thread(target=self._build_worker, daemon=True).start()

    def _build_worker(self) -> None:
        assert self.project and self.plan
        try:
            receipt = run_plan(self.plan, self.project.root, confirm=True, log=lambda line: self.events.put(("line", line)))
            self.events.put(("done", json.dumps(receipt, indent=2, ensure_ascii=False)))
        except Exception as error:
            self.events.put(("error", str(error)))

    def _poll(self) -> None:
        try:
            while True:
                kind, value = self.events.get_nowait()
                if kind == "line":
                    self._append(value)
                elif kind == "done":
                    self.busy = False
                    self.status_var.set("BUILD SUCCEEDED  /  RECEIPT WRITTEN")
                    self.release_status.configure(text="BUILD PASSED", fg=GREEN)
                    self.build_button.configure(state="normal")
                    self._append(value)
                else:
                    self.busy = False
                    self.status_var.set("BUILD FAILED  /  SEE EXECUTION CONSOLE")
                    self.release_status.configure(text="BUILD FAILED", fg=RED)
                    self.build_button.configure(state="normal")
                    self._append("ERROR  " + value)
        except queue.Empty:
            pass
        self.after(100, self._poll)

    def package_project(self) -> None:
        if not self.project:
            return
        destination = filedialog.asksaveasfilename(parent=self, title="Create portable ZIP",
            initialfile=f"{self.project.name}-portable.zip", defaultextension=".zip",
            filetypes=[("ZIP archive", "*.zip")])
        if not destination:
            return
        try:
            from builder_upt.packaging import create_portable_zip
            result = create_portable_zip(self.project.root, Path(destination))
        except BuilderError as error:
            messagebox.showerror("Packaging failed", str(error), parent=self)
            return
        self._append(f"\nPACKAGE CREATED  {result['path']}\nSHA-256  {result['sha256']}")
        messagebox.showinfo("Portable package created", f"{result['path']}\n\nSHA-256: {result['sha256']}", parent=self)

if __name__ == "__main__":
    BuilderWorkbench().mainloop()
