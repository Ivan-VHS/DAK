"""DuckOS build, runtime discovery and host process-management commands."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import secrets
import stat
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
from .compat.illidia import (
    add_game as illidia_add_game,
    list_games as illidia_list_games,
    launch_game as illidia_launch_game,
    remove_game as illidia_remove_game,
)
from .hardware_inventory import collect_host_inventory
from .desktop import DesktopService, audit_desktop
from .image_layout import plan_image
from .manifest import validate_manifest
from .module_abi import resolve_load_order
from .desktop import (
    ABUpdateManager, AuditLog, LauncherRegistry, PackageTrustStore,
    load_bench_profile, load_system_catalog, system_app_ids,
)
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


def _print(value: Any) -> None:
    print(json.dumps(value, ensure_ascii=False, indent=2))


def _confirm(message: str) -> bool:
    try:
        return input(message + " Type RUN to continue: ").strip() == "RUN"
    except (EOFError, KeyboardInterrupt):
        return False


def _add_runtime_commands(commands: argparse._SubParsersAction) -> None:
    runtime = commands.add_parser("runtime", help="discover runtimes and launch imported PE/DOS applications")
    actions = runtime.add_subparsers(dest="runtime_command", required=True)

    actions.add_parser("list", help="show native PE, Wine, DOSBox, QEMU and sandbox availability")

    import_app = actions.add_parser("import", help="import a PE/DOS executable, ZIP game package or directory")
    import_app.add_argument("source", type=Path)
    import_app.add_argument("--entrypoint", help="relative executable path when a package contains multiple programs")
    import_app.add_argument("--name", help="display name shown in Mora")

    actions.add_parser("apps", help="list imported application packages and trust state")

    launch = actions.add_parser("launch", help="create a native host process for an imported application")
    launch.add_argument("app_id")
    launch.add_argument("--adapter", default="auto", choices=["auto", "native-pe", "wine", "dosbox"])
    launch.add_argument("--allow-unisolated", action="store_true", help="explicitly permit a host process without an OS sandbox")
    launch.add_argument("--allow-network", action="store_true", help="permit network access where the sandbox can enforce it")
    launch.add_argument("--yes", action="store_true", help="confirm this launch without an interactive prompt")
    launch.add_argument("arguments", nargs=argparse.REMAINDER, help="application arguments after --")

    actions.add_parser("processes", help="list processes created by this manager instance")

    stop = actions.add_parser("stop", help="terminate a process created by this manager instance")
    stop.add_argument("process_id")

    bridge = actions.add_parser("bridge", help="start an authenticated loopback API for Mora")
    bridge.add_argument("--port", type=int, default=47682)

    dxvk = actions.add_parser("dxvk-install", help="install a verified DXVK archive into one app's managed Wine prefix")
    dxvk.add_argument("app_id")
    dxvk.add_argument("archive", type=Path)
    dxvk.add_argument("--sha256", required=True, help="expected SHA-256 digest of the downloaded archive")

    vm_register = actions.add_parser("vm-register", help="register an existing QEMU guest disk image")
    vm_register.add_argument("name")
    vm_register.add_argument("disk", type=Path)
    vm_register.add_argument("--memory", type=int, default=4096, help="guest RAM in MiB (1024..65536)")
    vm_register.add_argument("--cpus", type=int, default=4, help="guest vCPU count")

    actions.add_parser("vms", help="list registered guest machines")

    vm_launch = actions.add_parser("vm-launch", help="boot an existing QEMU guest image")
    vm_launch.add_argument("name")
    vm_launch.add_argument("--allow-unisolated", action="store_true", help="explicitly permit the QEMU host process without a host sandbox")
    vm_launch.add_argument("--allow-network", action="store_true", help="attach QEMU user-mode NAT")
    vm_launch.add_argument("--persistent", action="store_true", help="write changes to the original VM disk instead of a disposable snapshot")
    vm_launch.add_argument("--yes", action="store_true", help="confirm this launch without an interactive prompt")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="duckos",
        description="DuckOS build contracts and host-side executable runtime manager.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    validate = commands.add_parser(
        "validate-manifest", help="verify a system manifest and component hashes"
    )
    validate.add_argument("manifest", type=Path)
    validate.add_argument("root", type=Path)
    validate.add_argument("--metadata-only", action="store_true")

    layout = commands.add_parser(
        "plan-image", help="calculate a dry-run image partition layout"
    )
    layout.add_argument("components", type=Path)
    layout.add_argument("--alignment", type=int, default=1024 * 1024)

    modules = commands.add_parser(
        "module-order", help="resolve static driver module dependencies"
    )
    modules.add_argument("modules", type=Path)

    _add_runtime_commands(commands)

    compat = commands.add_parser(
        "compatibility", help="run installed Wine/Proton/DOS compatibility tools on a Linux host"
    )
    compat_commands = compat.add_subparsers(dest="compat_action", required=True)
    compat_commands.add_parser("status", help="detect host runtimes, launchers and graphics tools")
    compat_commands.add_parser("prefixes", help="list DuckOS-managed Wine prefixes")

    manager = compat_commands.add_parser(
        "open-manager", help="open an installed third-party compatibility manager"
    )
    manager.add_argument(
        "--name", required=True, choices=sorted(host_compatibility.MANAGER_COMMANDS)
    )

    vm_disk = compat_commands.add_parser(
        "create-reactos-disk", help="create a qcow2 virtual disk for a separate ReactOS guest"
    )
    vm_disk.add_argument("--path", type=Path, required=True)
    vm_disk.add_argument("--size-gib", type=int, default=16)

    vm = compat_commands.add_parser(
        "launch-reactos", help="boot a user-supplied ReactOS installation in QEMU"
    )
    vm.add_argument("--disk", type=Path, required=True)
    vm.add_argument("--iso", type=Path, help="optional ReactOS installation ISO")
    vm.add_argument("--memory-mib", type=int, default=2048)
    vm.add_argument("--cpus", type=int, default=2)

    create_runtime_prefix = compat_commands.add_parser(
        "create-prefix", help="initialize a real Wine prefix with wineboot"
    )
    create_runtime_prefix.add_argument("--name", required=True)
    create_runtime_prefix.add_argument("--arch", choices=("win32", "win64"), default="win64")

    component = compat_commands.add_parser(
        "install-component", help="install an allowlisted Winetricks component"
    )
    component.add_argument("--prefix", required=True)
    component.add_argument(
        "--component", required=True, choices=sorted(host_compatibility.COMPONENTS)
    )

    run = compat_commands.add_parser(
        "launch", help="launch a file through Wine, Steam Proton or DOSBox"
    )
    run.add_argument("--engine", choices=("wine", "proton", "dosbox"), default="wine")
    run.add_argument("--prefix", help="DuckOS-managed Wine prefix name")
    run.add_argument("--compat-data", type=Path, help="existing Steam compatdata directory for Proton")
    run.add_argument("executable", type=Path)
    run.add_argument("arguments", nargs=argparse.REMAINDER)

    commands.add_parser("runtime-status", help="discover installed Proton, Lutris, Bottles, CrossOver and Wine tools")

    runtime_recommend = commands.add_parser("runtime-recommend", help="recommend an upstream engine for a scenario")
    runtime_recommend.add_argument(
        "scenario",
        choices=("steam-game", "multi-store", "isolated-app", "commercial-app", "windows-app"),
    )

    runtime_launch = commands.add_parser("runtime-launch", help="explicitly launch through an installed upstream runtime")
    runtime_launch.add_argument("runtime", choices=("proton", "lutris", "bottles", "crossover", "wine"))
    runtime_launch.add_argument("executable", nargs="?", type=Path)
    runtime_launch.add_argument("--arg", dest="arguments", action="append", default=[])
    runtime_launch.add_argument("--prefix", type=Path)
    runtime_launch.add_argument("--bottle")
    runtime_launch.add_argument("--app-id", type=int)
    runtime_launch.add_argument("--game-id")

    runtime_create = commands.add_parser("runtime-create", help="create a real Wine prefix or a Bottles environment")
    runtime_create.add_argument("runtime", choices=("wine", "bottles"))
    runtime_create.add_argument("name")
    runtime_create.add_argument("--arch", choices=("win32", "win64"), default="win64")
    runtime_create.add_argument("--environment", choices=("application", "gaming"), default="application")
    runtime_create.add_argument("--store", type=Path)

    desktop = commands.add_parser("desktop", help="audit and maintain the current user's desktop workspace")
    desktop_commands = desktop.add_subparsers(dest="desktop_command", required=True)
    desktop_audit = desktop_commands.add_parser("audit", help="read-only desktop, startup and resource report")
    desktop_audit.add_argument("--item-limit", type=int, default=10)
    desktop_commands.add_parser("gui", help="open the native Duck Desktop maintenance window")
    startup = desktop_commands.add_parser("startup", help="manage reversible per-user startup entries")
    startup_commands = startup.add_subparsers(dest="startup_command", required=True)
    startup_commands.add_parser("list", help="list current-user startup entries")
    startup_disable = startup_commands.add_parser("disable", help="disable one startup entry without deleting its data")
    startup_disable.add_argument("entry_id")
    startup_restore = startup_commands.add_parser("restore", help="restore a previously disabled startup entry")
    startup_restore.add_argument("entry_id")

    terminal = commands.add_parser(
        "terminal", help="open the separate DuckOS extended terminal"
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
        help="planned Duck Data partition size (default: 2 GiB)",
    )
    deployment.add_argument("--output", type=Path, help="write the JSON plan to this path")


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
    bridge_plan.add_argument("--wine-prefix", type=Path, help="existing or new per-application Wine prefix")
    bridge_plan.add_argument(
        "--arg", dest="arguments", action="append", default=[],
        help="append one target argument; repeat to add more than one",
    )

    desktop = commands.add_parser("desktop", help="DuckOS desktop application and bench contracts")
    desktop_commands = desktop.add_subparsers(dest="desktop_command", required=True)
    desktop_commands.add_parser("catalog", help="show the fifteen system utility applications")

    slots = desktop_commands.add_parser("slots", help="manage persistent numbered launcher slots")
    slots.add_argument("--state", type=Path, required=True, help="launcher state JSON path")
    slot_commands = slots.add_subparsers(dest="slot_action", required=True)
    slot_commands.add_parser("list", help="list all numbered slots")
    assign_slot = slot_commands.add_parser("assign", help="assign an application to a slot")
    assign_slot.add_argument("slot", type=int)
    assign_slot.add_argument("app_id")
    assign_slot.add_argument("--replace", action="store_true", help="explicitly replace an occupied slot")
    assign_slot.add_argument("--unpin", action="store_true", help="assign without pinning")
    unassign_slot = slot_commands.add_parser("unassign", help="clear a slot without shifting other slots")
    unassign_slot.add_argument("slot", type=int)
    resolve_slot = slot_commands.add_parser("resolve", help="resolve a slot to its application identity")
    resolve_slot.add_argument("slot", type=int)

    package_verify = desktop_commands.add_parser("package-verify", help="calculate SHA-256 and evaluate local package trust")
    package_verify.add_argument("file", type=Path)
    package_verify.add_argument("--trust-store", type=Path, required=True)
    package_approve = desktop_commands.add_parser("package-approve", help="approve one unsigned file by exact SHA-256")
    package_approve.add_argument("file", type=Path)
    package_approve.add_argument("--trust-store", type=Path, required=True)
    package_approve.add_argument("--confirm-unsigned", action="store_true", help="confirm this exact unsigned file")

    image_state = desktop_commands.add_parser("image-state", help="show the local A/B image-slot state")
    image_state.add_argument("--state", type=Path, required=True)

    bench_profile = desktop_commands.add_parser("bench-profile", help="validate a board-specific hardware bench profile")
    bench_profile.add_argument("file", type=Path)

    audit_verify = desktop_commands.add_parser("audit-verify", help="verify an audit/serial journal hash chain")
    audit_verify.add_argument("file", type=Path)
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
            _print(result)
            return 0
        if args.command == "plan-image":
            payload = _load(args.components)
            items = payload.get("components") if isinstance(payload, dict) else payload
            _print(plan_image(items, alignment_bytes=args.alignment))
            return 0
        if args.command == "module-order":
            payload = _load(args.modules)
            items = payload.get("modules") if isinstance(payload, dict) else payload
            _print({
                "schema": "duckos.module-order.v1",
                "load_order": resolve_load_order(items),
                "modules_loaded": False,
            })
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
                wine_prefix=args.wine_prefix,
                arguments=args.arguments,
            )
        elif args.command == "desktop":
            if args.desktop_command == "catalog":
                result = load_system_catalog()
            elif args.desktop_command == "slots":
                registry = LauncherRegistry(args.state, app_ids=system_app_ids())
                if args.slot_action == "list":
                    result = {"schema": "duckos.launcher-slots.v1", "slots": registry.list_slots()}
                elif args.slot_action == "assign":
                    result = registry.assign(
                        args.slot, args.app_id, pinned=not args.unpin, replace=args.replace
                    )
                elif args.slot_action == "unassign":
                    result = {
                        "slot": args.slot,
                        "removed": registry.unassign(args.slot),
                        "other_slots_shifted": False,
                    }
                else:
                    app_id = registry.resolve(args.slot)
                    result = {
                        "slot": args.slot,
                        "app_id": app_id,
                        "launch_request": registry.prepare_launch_request(args.slot) if app_id else None,
                    }
            elif args.desktop_command == "package-verify":
                result = PackageTrustStore(args.trust_store).verify(args.file)
            elif args.desktop_command == "package-approve":
                result = PackageTrustStore(args.trust_store).approve_unsigned(
                    args.file, confirmed=args.confirm_unsigned
                )
            elif args.desktop_command == "image-state":
                result = ABUpdateManager(args.state).status()
            elif args.desktop_command == "bench-profile":
                result = {
                    "profile": load_bench_profile(args.file),
                    "hardware_access_enabled": False,
                    "native_adapter_required": True,
                }
            elif args.desktop_command == "audit-verify":
                result = AuditLog(args.file).verify()
            else:
                raise ValueError("unsupported DuckOS desktop command")
        else:
            result = compatibility_status()
        _print_result(result)
        return 0
    except (OSError, TypeError, ValueError, RuntimeError, ImportError) as error:
        parser.exit(2, f"DuckOS check failed: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
