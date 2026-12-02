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
from .image_layout import plan_image
from .manifest import validate_manifest
from .module_abi import resolve_load_order
from .shell import host_status as shell_host_status, read_app_catalog, readiness_report
from .host import CapabilityPolicy, NativeHostBroker, NativeHostClient, NativeHostClient
from .host.runtime import HostError, current_uid, current_uid
from .host.server import serve_native_host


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

    illidia = commands.add_parser(
        "illidia", help="manage and launch games through DuckBridge"
    )
    illidia_commands = illidia.add_subparsers(dest="illidia_command", required=True)

    illidia_list = illidia_commands.add_parser("list", help="list registered local games")
    illidia_list.add_argument("--library", type=Path, help="alternate library JSON path")

    illidia_add = illidia_commands.add_parser("add", help="register an existing PE or ELF game executable")
    illidia_add.add_argument("file", type=Path)
    illidia_add.add_argument("--name", help="display name for the game")
    illidia_add.add_argument("--id", dest="game_id", help="stable lowercase game identifier")
    illidia_add.add_argument(
        "--backend", choices=("auto", "wine", "proton", "crossover", "bottles"), default="auto"
    )
    illidia_add.add_argument("--bottle", help="existing CrossOver or Bottles bottle name")
    illidia_add.add_argument("--library", type=Path, help="alternate library JSON path")
    illidia_add.add_argument(
        "--arg", dest="arguments", action="append", default=[],
        help="save one target argument; repeat to add more than one",
    )

    illidia_remove = illidia_commands.add_parser("remove", help="remove a game from the library")
    illidia_remove.add_argument("game_id")
    illidia_remove.add_argument("--library", type=Path, help="alternate library JSON path")

    illidia_launch = illidia_commands.add_parser("launch", help="start a registered game")
    illidia_launch.add_argument("game_id")
    illidia_launch.add_argument(
        "--backend", choices=("auto", "wine", "proton", "crossover", "bottles"),
        help="override the saved compatibility backend",
    )
    illidia_launch.add_argument("--bottle", help="override the saved CrossOver or Bottles bottle")
    illidia_launch.add_argument("--library", type=Path, help="alternate library JSON path")
    illidia_launch.add_argument("--compatibility-root", type=Path, help="per-game Wine/Proton data directory")
    illidia_launch.add_argument(
        "--arg", dest="arguments", action="append", default=[],
        help="append one target argument; repeat to add more than one",
    )
    illidia_launch.add_argument("--gamemode", action="store_true", help="wrap the launch with GameMode")
    illidia_launch.add_argument("--mangohud", action="store_true", help="show MangoHud telemetry")
    illidia_launch.add_argument("--wined3d", action="store_true", help="use Proton's WineD3D fallback instead of DXVK/VKD3D")
    illidia_launch.add_argument("--no-esync", action="store_true", help="disable Proton esync")
    illidia_launch.add_argument("--no-fsync", action="store_true", help="disable Proton fsync")
    illidia_launch.add_argument("--wait", action="store_true", help="wait for the game and return its exit code")

    shell = commands.add_parser(
        "shell", help="inspect the Mora desktop shell and current host without changing the system"
    )
    shell_commands = shell.add_subparsers(dest="shell_command", required=True)
    shell_commands.add_parser("status", help="show real host information and native desktop boundaries")
    shell_commands.add_parser("apps", help="list the local Mora application catalogue")
    shell_verify = shell_commands.add_parser("verify", help="check shell source wiring and Reaper runtime availability")
    shell_verify.add_argument("--root", type=Path, help="DuckOS project root")
    shell_verify.add_argument("--catalogue", type=Path, help="alternate Mora app catalogue JSON")

    host = commands.add_parser("host", help="native host broker, sessions, safe terminal, drivers and Reaper bridge")
    host_commands = host.add_subparsers(dest="host_command", required=True)
    host_status = host_commands.add_parser("status", help="show native host and Reaper runtime availability")
    host_status.add_argument("--socket", type=Path, help="query a running broker over its Unix socket")

    host_sessions = host_commands.add_parser("sessions", help="list processes managed by the running host broker")
    host_sessions.add_argument("--socket", type=Path, default=Path("/run/duckos/host.sock"))

    host_start = host_commands.add_parser("session-start", help="start an allowlisted native application")
    host_start.add_argument("application_id")
    host_start.add_argument("--socket", type=Path, default=Path("/run/duckos/host.sock"))

    host_stop = host_commands.add_parser("session-stop", help="stop a session owned by the caller")
    host_stop.add_argument("session_id")
    host_stop.add_argument("--socket", type=Path, default=Path("/run/duckos/host.sock"))

    host_serve = host_commands.add_parser("serve", help="serve native host requests over a Unix socket")
    host_serve.add_argument("--socket", type=Path, default=Path("/run/duckos/host.sock"))
    host_serve.add_argument("--policy", type=Path, default=Path("/etc/duckos/host-policy.json"))
    host_serve.add_argument("--http-host", choices=("127.0.0.1", "::1"))
    host_serve.add_argument("--http-port", type=int, default=8765)
    host_serve.add_argument("--token-file", type=Path)
    host_serve.add_argument("--origin", action="append", default=[])
    host_serve.add_argument("--socket-mode", type=lambda value: int(value, 8), default=0o660)
    host_serve.add_argument("--socket-gid", type=int)

    host_policy = host_commands.add_parser("policy-init", help="create an initial UID capability policy")
    host_policy.add_argument("--path", type=Path, default=Path("host-policy.json"))
    host_policy.add_argument("--uid", type=int, default=current_uid())
    host_policy.add_argument("--grant", action="append", default=None, help="capability to grant; may be repeated (default: safe desktop grants)")

    host_token = host_commands.add_parser("token-create", help="create a Mora bridge token; raw token is shown once")
    host_token.add_argument("--path", type=Path, default=Path("bridge-tokens.json"))
    host_token.add_argument("--uid", type=int, default=current_uid())

    host_terminal = host_commands.add_parser("terminal", help="execute one fixed diagnostic command")
    host_terminal.add_argument("command_id", choices=("system", "date", "uptime", "memory", "storage", "processes", "network", "home"))
    host_terminal.add_argument("--socket", type=Path, help="run through a privileged host broker")
    host_terminal.add_argument("--socket", type=Path, help="run through a privileged host broker")

    host_driver = host_commands.add_parser("drivers", help="inspect safe Linux driver availability")
    host_driver.add_argument("--load", nargs=2, metavar=("CATEGORY", "MODULE"))
    host_driver.add_argument("--socket", type=Path, help="run through a privileged host broker")
    host_driver.add_argument("--socket", type=Path, help="run through a privileged host broker")

    host_reaper = host_commands.add_parser("reaper", help="inspect or evaluate an allowlisted Reaper contract")
    host_reaper.add_argument("--contract", choices=(
        "capability.permits", "desktop.command_policy",
        "desktop.session_transition", "window.transition",
    ))
    host_reaper.add_argument("--arguments", type=Path, help="JSON object with contract arguments")
    host_reaper.add_argument("--socket", type=Path, help="run through a native host broker")
    host_reaper.add_argument("--socket", type=Path, help="run through a native host broker")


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
        elif args.command == "illidia" and args.illidia_command == "list":
            result = illidia_list_games(library_path=args.library)
        elif args.command == "illidia" and args.illidia_command == "add":
            result = illidia_add_game(
                args.file, name=args.name, game_id=args.game_id,
                backend=args.backend, bottle=args.bottle,
                arguments=args.arguments, library_path=args.library,
            )
        elif args.command == "illidia" and args.illidia_command == "remove":
            result = illidia_remove_game(args.game_id, library_path=args.library)
        elif args.command == "illidia" and args.illidia_command == "launch":
            result = illidia_launch_game(
                args.game_id, backend=args.backend, bottle=args.bottle,
                arguments=args.arguments, library_path=args.library,
                compatibility_root=args.compatibility_root,
                use_gamemode=args.gamemode, use_mangohud=args.mangohud,
                use_wined3d=args.wined3d, disable_esync=args.no_esync,
                disable_fsync=args.no_fsync, wait=args.wait,
            )
        elif args.command == "shell" and args.shell_command == "status":
            result = shell_host_status()
        elif args.command == "shell" and args.shell_command == "apps":
            result = read_app_catalog()
        elif args.command == "host" and args.host_command == "status":
            if args.socket:
                result = NativeHostClient(args.socket).call("host.status")
            else:
                broker = NativeHostBroker()
                result = {
                    "schema": "duckos.host-status.v1",
                    "host": broker.dispatch(current_uid(), {"id": "status", "method": "host.status"})["result"],
                    "drivers": broker.dispatch(current_uid(), {"id": "drivers", "method": "driver.list"})["result"],
                    "reaper": broker.reaper.status(),
                }
        elif args.command == "host" and args.host_command == "sessions":
            result = NativeHostClient(args.socket).call("session.list")
        elif args.command == "host" and args.host_command == "session-start":
            result = NativeHostClient(args.socket).call("session.start", {"application_id": args.application_id})
        elif args.command == "host" and args.host_command == "session-stop":
            result = NativeHostClient(args.socket).call("session.stop", {"session_id": args.session_id})
        elif args.command == "host" and args.host_command == "policy-init":
            from .host.config import write_policy
            grants = args.grant if args.grant is not None else [
                "host.read", "session.read", "session.spawn", "session.stop",
                "terminal.safe", "driver.inspect", "reaper.evaluate",
                "desktop.start", "display.manage",
            ]
            result = write_policy(args.path, args.uid, grants)
        elif args.command == "host" and args.host_command == "token-create":
            from .host.config import create_bridge_token
            result = create_bridge_token(args.path, args.uid)
        elif args.command == "host" and args.host_command == "terminal":
            if args.socket:
                result = NativeHostClient(args.socket).call("terminal.run", {"command_id": args.command_id})
            else:
                broker = NativeHostBroker()
                result = broker.dispatch(current_uid(), {
                    "id": "terminal", "method": "terminal.run",
                    "params": {"command_id": args.command_id},
                })["result"]
        elif args.command == "host" and args.host_command == "drivers":
            method = "driver.load" if args.load else "driver.inventory"
            params = {"category": args.load[0], "module": args.load[1]} if args.load else {}
            if args.socket:
                result = NativeHostClient(args.socket).call(method, params)
            else:
                broker = NativeHostBroker()
                result = broker.dispatch(current_uid(), {
                    "id": "drivers", "method": method, "params": params,
                })["result"]
        elif args.command == "host" and args.host_command == "reaper":
            if not args.contract:
                if args.socket:
                    result = NativeHostClient(args.socket).call("reaper.status")
                else:
                    result = NativeHostBroker().reaper.status()
            else:
                arguments = _load(args.arguments) if args.arguments else {}
                params = {"contract": args.contract, "arguments": arguments}
                if args.socket:
                    result = NativeHostClient(args.socket).call("reaper.evaluate", params)
                else:
                    broker = NativeHostBroker()
                    result = broker.dispatch(current_uid(), {
                        "id": "reaper", "method": "reaper.evaluate", "params": params,
                    })["result"]
        elif args.command == "host" and args.host_command == "serve":
            policy = CapabilityPolicy.load(args.policy) if args.policy.exists() else CapabilityPolicy.for_current_user()
            broker = NativeHostBroker(policy)
            serve_native_host(
                broker,
                socket_path=args.socket,
                http_host=args.http_host,
                http_port=args.http_port,
                token_file=args.token_file,
                origins=set(args.origin) if args.origin else None,
                socket_mode=args.socket_mode,
                socket_gid=args.socket_gid,
            )
            return 0
        else:
            result = compatibility_status()
        _print_result(result)
        return 0
    except (OSError, TypeError, ValueError) as error:
        parser.exit(2, f"DuckOS check failed: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
