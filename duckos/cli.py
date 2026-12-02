"""DuckOS build, runtime discovery and host process-management commands."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

from .compat import (
    compatibility_status, create_prefix, diagnose_binary,
    inspect_pe_file, plan_launch, read_prefix,
)
from . import compatibility as host_compatibility
from .hardware_inventory import collect_host_inventory
from .image_layout import plan_image
from .manifest import validate_manifest
from .module_abi import resolve_load_order
from .runtime import RuntimeManager, RuntimeErrorBase
from .bridge import serve as serve_runtime_bridge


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

    try:
        args = parser.parse_args(argv)
        if args.command == "validate-manifest":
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
        elif args.command == "compatibility":
            if args.compat_action == "status":
                result = host_compatibility.compatibility_status()
            elif args.compat_action == "prefixes":
                result = host_compatibility.list_prefixes()
            elif args.compat_action == "open-manager":
                result = host_compatibility.open_manager(args.name)
            elif args.compat_action == "create-reactos-disk":
                result = host_compatibility.create_reactos_disk(args.path, args.size_gib)
            elif args.compat_action == "launch-reactos":
                result = host_compatibility.launch_reactos(
                    args.disk, iso=args.iso, memory_mib=args.memory_mib, cpus=args.cpus
                )
            elif args.compat_action == "create-prefix":
                result = host_compatibility.create_prefix(args.name, args.arch)
            elif args.compat_action == "install-component":
                result = host_compatibility.install_component(args.prefix, args.component)
            elif args.compat_action == "launch":
                arguments = list(args.arguments)
                if arguments and arguments[0] == "--":
                    arguments.pop(0)
                result = host_compatibility.launch_program(
                    args.executable,
                    engine=args.engine,
                    prefix=args.prefix,
                    compat_data=args.compat_data,
                    arguments=arguments,
                )
            else:
                raise ValueError("unknown compatibility operation")
        else:
            result = compatibility_status()
        _print_result(result)
        return 0
    except (OSError, TypeError, ValueError) as error:
        parser.exit(2, f"DuckOS check failed: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
