"""Dak offline build-contract, hardware-inventory and compatibility tools."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

from .compat import (
    compatibility_status, create_prefix, diagnose_binary,
    inspect_pe_file, plan_launch, read_prefix,
)
from .compat.bridge import (
    build_launch_plan as bridge_launch_plan,
    detect_runtimes as detect_bridge_runtimes,
    inspect_binary as inspect_bridge_binary,
)
from .hardware_inventory import collect_host_inventory
from .desktop import DesktopService, audit_desktop
from .image_layout import plan_image
from .manifest import validate_manifest
from .module_abi import resolve_load_order
from .deployment import build_release_bundle, create_deployment_plan, verify_release_bundle
from .terminal import TerminalService, run_interactive


def _load(path: Path) -> Any:
    try:
        if path.stat().st_size > 4 * 1024 * 1024:
            raise ValueError("input JSON exceeds 4 MiB")
        return json.loads(path.read_text(encoding="utf-8"))
    except OSError as error:
        raise ValueError(f"cannot read {path}: {error}") from error
    except json.JSONDecodeError as error:
        raise ValueError(f"invalid JSON in {path}: {error}") from error


def _print_result(value: Any) -> None:
    print(json.dumps(value, ensure_ascii=False, indent=2))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="dakos", description="Dak build, ABI, hardware-inventory and compatibility tools.")
    commands = parser.add_subparsers(dest="command", required=True)

    validate = commands.add_parser("validate-manifest", help="verify a system manifest and component hashes")
    validate.add_argument("manifest", type=Path)
    validate.add_argument("root", type=Path)
    validate.add_argument("--metadata-only", action="store_true")

    layout = commands.add_parser("plan-image", help="calculate a dry-run image partition layout")
    layout.add_argument("components", type=Path)
    layout.add_argument("--alignment", type=int, default=1024 * 1024)

    modules = commands.add_parser("module-order", help="resolve static driver module dependencies")
    modules.add_argument("modules", type=Path)

    inventory = commands.add_parser(
        "hardware-inventory", help="collect a read-only PCI/USB (Linux) or PnP (Windows) inventory"
    )
    inventory.add_argument("--output", type=Path, help="write the versioned JSON snapshot to this path")
    inventory.add_argument("--sysfs-root", type=Path, help="Linux sysfs root (defaults to /sys; useful for tests)")

    inspect = commands.add_parser("inspect-pe", help="inspect a PE32/PE32+ file without executing it")
    inspect.add_argument("file", type=Path)

    create = commands.add_parser("prefix-create", help="create an isolated Windows-prefix directory skeleton")
    create.add_argument("store", type=Path, help="directory that will contain application prefixes")
    create.add_argument("name", help="new prefix name")
    create.add_argument("--architecture", choices=("x86", "x86_64", "aarch64"), default="x86_64")

    info = commands.add_parser("prefix-info", help="validate and describe an existing compatibility prefix")
    info.add_argument("prefix", type=Path)

    diagnose = commands.add_parser("compat-diagnose", help="inspect PE imports and prefix DLL search paths")
    diagnose.add_argument("file", type=Path)
    diagnose.add_argument("--prefix", type=Path)

    launch = commands.add_parser("compat-plan", help="show launch blockers; never starts the executable")
    launch.add_argument("file", type=Path)
    launch.add_argument("--prefix", type=Path)

    commands.add_parser("compat-status", help="show implemented and pending Windows-runtime components")

    desktop = commands.add_parser("desktop", help="audit and maintain the current user's desktop workspace")
    desktop_commands = desktop.add_subparsers(dest="desktop_command", required=True)
    desktop_audit = desktop_commands.add_parser("audit", help="read-only desktop, startup and resource report")
    desktop_audit.add_argument("--item-limit", type=int, default=10)
    desktop_commands.add_parser("gui", help="open the native Dak Desktop maintenance window")
    startup = desktop_commands.add_parser("startup", help="manage reversible per-user startup entries")
    startup_commands = startup.add_subparsers(dest="startup_command", required=True)
    startup_commands.add_parser("list", help="list current-user startup entries")
    startup_disable = startup_commands.add_parser("disable", help="disable one startup entry without deleting its data")
    startup_disable.add_argument("entry_id")
    startup_restore = startup_commands.add_parser("restore", help="restore a previously disabled startup entry")
    startup_restore.add_argument("entry_id")

    gaming_detect = commands.add_parser(
        "gaming-detect", help="find game-process candidates from a local profile catalog"
    )
    gaming_detect.add_argument("--profiles", type=Path, required=True, help="path to a dakos.game-profile-catalog.v1 JSON file")

    gaming_assess = commands.add_parser(
        "gaming-assess", help="report evidence-backed readiness for the 66 gaming rules"
    )
    gaming_assess.add_argument(
        "--capabilities", type=Path,
        help="JSON object containing provider availability evidence (missing providers stay unavailable)",
    )

    gaming_transition = commands.add_parser(
        "gaming-transition", help="plan one explicit gaming-session lifecycle transition"
    )
    gaming_transition.add_argument("state", choices=("idle", "starting", "active", "background", "restoring"))
    gaming_transition.add_argument("event")
    gaming_transition.add_argument("--profile-id")
    gaming_transition.add_argument("--process-identity")
    gaming_transition.add_argument("--snapshot-id")

    terminal = commands.add_parser(
        "terminal", help="open the separate Dak extended terminal"
    )
    terminal_actions = terminal.add_subparsers(dest="terminal_action")
    terminal_run = terminal_actions.add_parser(
        "run", help="run one quoted command through the trusted terminal registry"
    )
    terminal_run.add_argument("command_line", help="one terminal command, for example 'hardware inventory'")

    release_build = commands.add_parser(
        "build-release", help="create a deterministic, optionally signed component bundle"
    )
    release_build.add_argument("manifest", type=Path)
    release_build.add_argument("root", type=Path)
    release_build.add_argument("output", type=Path)
    release_build.add_argument("--signing-key", type=Path, help="Ed25519 private key in PEM format")

    release_verify = commands.add_parser(
        "verify-release", help="verify bundle contents, SHA-256 checksums and an optional signature"
    )
    release_verify.add_argument("archive", type=Path)
    release_verify.add_argument("--public-key", type=Path, help="Ed25519 public key in PEM format")

    deployment = commands.add_parser(
        "deployment-plan", help="prepare a non-destructive USB, PXE, HTTP or cloud deployment plan"
    )
    deployment.add_argument("manifest", type=Path)
    deployment.add_argument("root", type=Path)
    deployment.add_argument("--target", choices=("usb", "pxe", "http", "cloud"), required=True)
    deployment.add_argument("--base-url", help="HTTP(S) base URL for network boot")
    deployment.add_argument("--secure-boot", action="store_true")
    deployment.add_argument(
        "--data-size-bytes", type=int, default=2 * 1024 * 1024 * 1024,
        help="planned Dak Data partition size (default: 2 GiB)",
    )
    deployment.add_argument("--output", type=Path, help="write the JSON plan to this path")


    reaper = commands.add_parser(
        "reaper", help="open and inspect the Reaper language workbench"
    )
    reaper.add_argument("--root", type=Path, help="explicit Reaper source checkout (defaults to projects/reaper)")
    reaper_commands = reaper.add_subparsers(dest="reaper_command", required=True)
    reaper_commands.add_parser("status", help="inspect the local Reaper checkout and integrated features")
    reaper_commands.add_parser("studio", help="open the native Reaper Studio window")
    reaper_check = reaper_commands.add_parser("check", help="parse and statically check a .rpr/.most file")
    reaper_check.add_argument("source", type=Path)
    reaper_typecheck = reaper_commands.add_parser("typecheck", help="run the focused Reaper type diagnostics")
    reaper_typecheck.add_argument("source", type=Path)
    reaper_forge = reaper_commands.add_parser(
        "forge", help="analyze application requirements and produce a repair plan or bounded scaffold"
    )
    reaper_forge.add_argument("--input", type=Path, required=True, help="Application Forge v1 JSON request")
    reaper_forge.add_argument("--workspace-root", type=Path, help="scan a local project workspace and recompute evidence artifact hashes")
    reaper_forge.add_argument("--write-to", type=Path, help="parent directory for an approved new scaffold workspace")
    reaper_forge.add_argument("--workspace-name", help="output folder prefix (defaults to the project id)")
    reaper_forge.add_argument("--approve-write", action="store_true", help="explicitly approve writing the returned scaffold into a new directory")

    bridge = commands.add_parser(
        "bridge", help="discover compatibility runtimes and prepare non-executing launch plans"
    )
    bridge_commands = bridge.add_subparsers(dest="bridge_command", required=True)
    bridge_commands.add_parser(
        "runtimes", help="list detected Wine, Proton, CrossOver, Bottles and CPU translators"
    )
    bridge_inspect = bridge_commands.add_parser(
        "inspect", help="inspect a local PE or ELF executable without running it"
    )
    bridge_inspect.add_argument("file", type=Path)
    bridge_plan = bridge_commands.add_parser(
        "plan", help="prepare a JSON launch plan without creating a process"
    )
    bridge_plan.add_argument("file", type=Path)
    bridge_plan.add_argument("--purpose", choices=("application", "game"), default="application")
    bridge_plan.add_argument(
        "--backend", choices=("auto", "wine", "proton", "crossover", "bottles"), default="auto"
    )
    bridge_plan.add_argument("--bottle", help="name of an existing CrossOver or Bottles bottle")
    bridge_plan.add_argument("--compat-data", type=Path, help="Proton compatibility-data directory")
    bridge_plan.add_argument(
        "--arg", dest="arguments", action="append", default=[],
        help="append one target argument; repeat to add more than one",
    )

    try:
        args = parser.parse_args(argv)
        if args.command == "build-release":
            result = build_release_bundle(
                _load(args.manifest),
                args.root,
                args.output,
                signing_key=args.signing_key,
            )
        elif args.command == "verify-release":
            result = verify_release_bundle(args.archive, public_key=args.public_key)
        elif args.command == "deployment-plan":
            result = create_deployment_plan(
                _load(args.manifest),
                args.root,
                target=args.target,
                base_url=args.base_url,
                secure_boot=args.secure_boot,
                data_size_bytes=args.data_size_bytes,
            )
            if args.output:
                if args.output.is_symlink():
                    raise ValueError("deployment-plan output must not be a symlink")
                args.output.parent.mkdir(parents=True, exist_ok=True)
                args.output.write_text(
                    json.dumps(result, ensure_ascii=False, indent=2, allow_nan=False) + "\n",
                    encoding="utf-8",
                    newline="\n",
                )
                _print_result({
                    "schema": result["schema"],
                    "written": str(args.output.resolve()),
                    "disk_written": False,
                })
                return 0
        elif args.command == "terminal":
            if args.terminal_action is None:
                return run_interactive(TerminalService())
            if args.terminal_action == "run":
                result = TerminalService().execute(args.command_line)
            else:
                raise ValueError("unsupported terminal action")
        elif args.command == "validate-manifest":
            result = validate_manifest(_load(args.manifest), args.root, verify_files=not args.metadata_only)
        elif args.command == "plan-image":
            payload = _load(args.components)
            items = payload.get("components") if isinstance(payload, dict) else payload
            result = plan_image(items, alignment_bytes=args.alignment)
        elif args.command == "module-order":
            payload = _load(args.modules)
            items = payload.get("modules") if isinstance(payload, dict) else payload
            result = {
                "schema": "dakos.module-order.v1",
                "load_order": resolve_load_order(items),
                "modules_loaded": False,
            }
        elif args.command == "hardware-inventory":
            result = collect_host_inventory(sysfs_root=args.sysfs_root)
            encoded = json.dumps(result, ensure_ascii=False, indent=2, allow_nan=False) + "\n"
            if args.output:
                args.output.write_text(encoded, encoding="utf-8", newline="\n")
            else:
                print(encoded, end="")
            return 0
        elif args.command == "inspect-pe":
            result = inspect_pe_file(args.file)
        elif args.command == "prefix-create":
            result = create_prefix(args.store, args.name, architecture=args.architecture)
        elif args.command == "prefix-info":
            result = read_prefix(args.prefix)
        elif args.command == "compat-diagnose":
            result = diagnose_binary(args.file, args.prefix)
        elif args.command == "compat-plan":
            result = plan_launch(args.file, args.prefix)
        elif args.command == "bridge" and args.bridge_command == "runtimes":
            result = detect_bridge_runtimes()
        elif args.command == "bridge" and args.bridge_command == "inspect":
            result = inspect_bridge_binary(args.file)
        elif args.command == "bridge" and args.bridge_command == "plan":
            result = bridge_launch_plan(
                args.file,
                purpose=args.purpose,
                backend=args.backend,
                bottle=args.bottle,
                compat_data=args.compat_data,
                arguments=args.arguments,
            )
        elif args.command == "desktop" and args.desktop_command == "audit":
            result = audit_desktop(item_limit=args.item_limit)
        elif args.command == "desktop" and args.desktop_command == "startup" and args.startup_command == "list":
            result = {
                "schema": "dakos.startup-list.v1",
                "scope": "current_user",
                "entries": DesktopService().startup.list_entries(),
                "machine_wide_entries_included": False,
            }
        elif args.command == "desktop" and args.desktop_command == "startup" and args.startup_command in {"disable", "restore"}:
            enabled = args.startup_command == "restore"
            result = DesktopService().startup.set_enabled(args.entry_id, enabled)
        elif args.command == "desktop" and args.desktop_command == "gui":
            from .desktop.native_ui import run_native_desktop
            return run_native_desktop()
        elif args.command == "reaper":
            from .desktop.reaper import ReaperWorkbench

            workbench = ReaperWorkbench(args.root)
            if args.reaper_command == "status":
                result = workbench.inspect()
            elif args.reaper_command == "studio":
                process = workbench.open_studio()
                result = {
                    "schema": "dakos.reaper-studio-launch.v1",
                    "started": True,
                    "pid": process.pid,
                    "repository": str(workbench.repository_root),
                    "shell": False,
                }
            elif args.reaper_command == "check":
                result = workbench.check(args.source)
                _print_result(result)
                return 0 if result["ok"] else 1
            elif args.reaper_command == "typecheck":
                result = workbench.typecheck(args.source)
                _print_result(result)
                return 0 if result["ok"] else 1
            elif args.reaper_command == "forge":
                request_path = args.input.expanduser()
                if request_path.is_symlink():
                    raise ValueError("Application Forge request must not be a symbolic link")
                request_path = request_path.resolve(strict=True)
                if not request_path.is_file() or request_path.stat().st_size > 4 * 1024 * 1024:
                    raise ValueError("Application Forge request must be a regular JSON file no larger than 4 MiB")
                request = _load(request_path)
                if not isinstance(request, dict):
                    raise ValueError("Application Forge request must be a JSON object")
                write_options_used = args.write_to is not None or args.workspace_name is not None or args.approve_write
                if write_options_used and not args.approve_write:
                    raise ValueError("scaffold writing requires the explicit --approve-write flag")
                if args.approve_write and args.write_to is None:
                    raise ValueError("--approve-write requires --write-to")

                workspace_scan = None
                if args.workspace_root is not None:
                    task = request.get("task", "analyze")
                    if task not in {"analyze", "plan", "scaffold"}:
                        raise ValueError("--workspace-root can only be used with analyze, plan or scaffold")
                    from .desktop.application_forge import scan_workspace

                    workspace_scan = scan_workspace(args.workspace_root)
                    # Local scanner results are authoritative over any caller-
                    # supplied inventory: file hashes are recomputed from disk.
                    request["inventory"] = workspace_scan["inventory"]

                application_result = workbench.run_application_forge(request)
                if args.write_to is not None:
                    if not isinstance(application_result, dict) or not isinstance(application_result.get("result"), dict):
                        raise ValueError("Reaper did not return a valid Application Forge result")
                    from .desktop.application_forge import materialize_scaffold

                    project = request.get("project", {})
                    workspace_name = args.workspace_name or (project.get("id") if isinstance(project, dict) else None) or "application"
                    materialization = materialize_scaffold(
                        application_result["result"],
                        args.write_to,
                        workspace_name=workspace_name,
                        approved=args.approve_write,
                    )
                    result = {
                        "schema": "dakos.application-forge.execution.v1",
                        "application_result": application_result,
                        "workspace_scan": workspace_scan,
                        "materialization": materialization,
                    }
                elif workspace_scan is not None:
                    result = {
                        "schema": "dakos.application-forge.workspace-analysis.v1",
                        "application_result": application_result,
                        "workspace_scan": workspace_scan,
                    }
                else:
                    result = application_result
            else:
                raise ValueError("unknown Reaper workbench command")
        else:
            result = compatibility_status()
        _print_result(result)
        return 0
    except (OSError, TypeError, ValueError, RuntimeError, ImportError) as error:
        parser.exit(2, f"Dak check failed: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
