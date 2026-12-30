from __future__ import annotations
import argparse
import json
import os
import platform
import re
import sys
from pathlib import Path
from typing import Any
from . import __version__
from .detect import detect_project, inventory
from .doctor import diagnostics
from .errors import BuilderError
from .executor import run_plan
from .manifest import load_manifest
from .models import BuildStep
from .packaging import create_portable_zip, write_checksums
from .planner import build_plan


def _steps(raw: list[dict[str, Any]]) -> list[dict[str, Any]]:
    return raw

def _load_plan(project_root: Path, target_id: str | None) -> tuple[dict[str, Any], Any]:
    config_path = project_root / "builder-upt.json"
    if not config_path.is_file():
        raise BuilderError("Project manifest builder-upt.json not found; run `builder-upt init`")
    data = load_manifest(config_path)
    chosen = next((t for t in data["targets"] if target_id is None or t["target_id"] == target_id), None)
    if chosen is None:
        raise BuilderError(f"Target not found: {target_id}")
    plan = build_plan(data["project_id"], chosen, _steps(chosen["steps"]))
    return data, plan

def _cmd_init(args: argparse.Namespace) -> int:
    root = Path(args.path).expanduser().resolve()
    project = detect_project(root)
    template = {
        "schema": "builder-upt.project.v1", "project_id": project.name.lower().replace(" ", "-"),
        "name": project.name, "version": "0.1.0", "description": "",
        "targets": [{"target_id": f"{platform.system().lower()}-{platform.machine().lower()}", "maturity": "partial",
                     "steps": _default_steps(project.kind)}],
    }
    destination = root / "builder-upt.json"
    if destination.exists() and not args.force:
        raise BuilderError("builder-upt.json already exists; pass --force to replace it")
    destination.write_text(json.dumps(template, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Created {destination}")
    print("Review every argv and target maturity before using `builder-upt build`.")
    return 0

def _default_steps(kind: str) -> list[dict[str, Any]]:
    if kind == "cmake":
        return [
            {"step_id": "configure", "dependencies": [], "toolchain": "cmake", "argv": ["cmake", "-S", ".", "-B", "{output}", "-DCMAKE_BUILD_TYPE=Release"]},
            {"step_id": "compile", "dependencies": ["configure"], "toolchain": "cmake", "argv": ["cmake", "--build", "{output}", "--config", "Release", "--parallel"]},
        ]
    if kind == "cargo":
        return [{"step_id": "compile", "dependencies": [], "toolchain": "cargo", "argv": ["cargo", "build", "--release"]}]
    if kind == "dotnet":
        return [{"step_id": "publish", "dependencies": [], "toolchain": "dotnet", "argv": ["dotnet", "publish", "-c", "Release", "--no-self-contained"]}]
    if kind == "go":
        return [{"step_id": "compile", "dependencies": [], "toolchain": "go", "argv": ["go", "build", "./..."]}]
    if kind == "python":
        return [{"step_id": "test", "dependencies": [], "toolchain": "python", "argv": [sys.executable, "-m", "pytest"]}]
    if kind == "node":
        return [{"step_id": "test", "dependencies": [], "toolchain": "npm", "argv": ["npm", "test", "--"]}]
    if kind == "java":
        return [{"step_id": "test", "dependencies": [], "toolchain": "maven", "argv": ["mvn", "-B", "test"]}]
    return [{"step_id": "build", "dependencies": [], "toolchain": "make", "argv": ["make", "-j2"]}]

def _cmd_inspect(args: argparse.Namespace) -> int:
    project = detect_project(Path(args.path))
    output = {"project": {"name": project.name, "root": str(project.root), "kind": project.kind,
                          "manifest": str(project.manifest), "metadata": project.metadata},
              "toolchains": [t.__dict__ for t in inventory()]}
    print(json.dumps(output, indent=2, ensure_ascii=False))
    return 0

def _cmd_plan(args: argparse.Namespace) -> int:
    data, plan = _load_plan(Path(args.path).expanduser().resolve(), args.target)
    print(json.dumps(plan.as_dict(), indent=2, ensure_ascii=False))
    return 0

def _cmd_build(args: argparse.Namespace) -> int:
    root = Path(args.path).expanduser().resolve()
    data, plan = _load_plan(root, args.target)
    # Placeholder interpolation is deliberately constrained to known output token.
    import dataclasses
    output = Path(args.output).expanduser().resolve() if args.output else None
    from .safety import safe_output_root
    from .executor import default_cache_root
    root_out = safe_output_root(default_cache_root(), root, output)
    root_out.mkdir(parents=True, exist_ok=True)
    steps = []
    for step in plan.ordered_steps:
        argv = tuple(part.replace("{output}", str(root_out)) for part in step.argv)
        steps.append(dataclasses.replace(step, argv=argv))
    plan = dataclasses.replace(plan, ordered_steps=tuple(steps))
    if not args.yes:
        raise BuilderError("Build not started. Use --yes after reviewing `builder-upt plan`.")
    receipt = run_plan(plan, root, output=root_out, confirm=True, log=print)
    print(json.dumps(receipt, indent=2, ensure_ascii=False))
    return 0

def _cmd_package(args: argparse.Namespace) -> int:
    source = Path(args.source).expanduser().resolve()
    output_dir = Path(args.output).expanduser().resolve()
    def safe_label(value: str, fallback: str) -> str:
        label = re.sub(r"[^A-Za-z0-9._-]+", "-", value.strip()).strip(".-_")
        if not label or label in {".", ".."}:
            return fallback
        return label
    package_name = safe_label(args.name or source.name, source.name)
    version = safe_label(args.version, "0.1.0")
    target_platform = safe_label(args.platform, platform.system().lower())
    target_arch = safe_label(args.arch, platform.machine().lower())
    target = output_dir / f"{package_name}-{version}-{target_platform}-{target_arch}.zip"
    result = create_portable_zip(source, target, product_name=package_name, version=version,
                                 platform=target_platform, arch=target_arch)
    write_checksums(output_dir)
    print(json.dumps(result, indent=2, ensure_ascii=False))
    return 0

def _cmd_doctor(args: argparse.Namespace) -> int:
    print(json.dumps(diagnostics(), indent=2, ensure_ascii=False))
    return 0

def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="builder-upt", description="Local project builder and release packager")
    parser.add_argument("--version", action="version", version=f"Builder-UPT {__version__}")
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("init", help="Detect a project and create a starter manifest")
    p.add_argument("path", nargs="?", default=".")
    p.add_argument("--force", action="store_true")
    p.set_defaults(func=_cmd_init)
    p = sub.add_parser("inspect", help="Inspect project and available toolchains without executing them")
    p.add_argument("path", nargs="?", default=".")
    p.set_defaults(func=_cmd_inspect)
    p = sub.add_parser("plan", help="Validate manifest and print deterministic build plan")
    p.add_argument("path", nargs="?", default=".")
    p.add_argument("--target")
    p.set_defaults(func=_cmd_plan)
    p = sub.add_parser("build", help="Execute the reviewed build plan")
    p.add_argument("path", nargs="?", default=".")
    p.add_argument("--target")
    p.add_argument("--output")
    p.add_argument("--yes", action="store_true", help="Confirm local build execution")
    p.set_defaults(func=_cmd_build)
    p = sub.add_parser("package", help="Create filtered portable ZIP and checksums")
    p.add_argument("source")
    p.add_argument("--output", default="dist")
    p.add_argument("--name")
    p.add_argument("--version", default="0.1.0")
    p.add_argument("--platform", default=platform.system().lower())
    p.add_argument("--arch", default=platform.machine().lower())
    p.set_defaults(func=_cmd_package)
    p = sub.add_parser("doctor", help="Report host and installed toolchains")
    p.set_defaults(func=_cmd_doctor)
    return parser

def main() -> None:
    parser = build_parser()
    args = parser.parse_args()
    try:
        code = args.func(args)
    except BuilderError as exc:
        print(json.dumps({"error": exc.as_dict()}, ensure_ascii=False), file=sys.stderr)
        code = 2
    raise SystemExit(code)

if __name__ == "__main__":
    main()
