"""DuckOS build, runtime discovery and host process-management commands."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import secrets
import stat
from pathlib import Path
from .jora.cli import add_commands as add_jora_commands, run_command as run_jora_command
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
from .service_profiles import plan_service_startup
from .deployment import build_release_bundle, create_deployment_plan, verify_release_bundle
from .terminal import TerminalService, run_interactive
from .gaming import assess_capability_document, detect_game_processes, load_game_profiles, plan_session_transition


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


def _trusted_key_map(values: list[str]) -> dict[str, Path]:
    result: dict[str, Path] = {}
    for value in values:
        key_id, separator, key_path = value.partition("=")
        if not separator or not key_id or not key_path:
            raise ValueError("--trusted-key must use KEY_ID=/path/to/public-key.pem")
        if key_id in result:
            raise ValueError(f"duplicate trusted key id: {key_id}")
        result[key_id] = Path(key_path).expanduser()
    return result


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

    services = commands.add_parser(
        "service-plan",
        help="validate service execution profiles and prepare a non-executing startup plan",
    )
    services.add_argument("profiles", type=Path, help="JSON file containing a services array")
    services.add_argument("--max-concurrency", type=int, default=4096)
    services.add_argument("--max-queued-jobs", type=int, default=65536)
    services.add_argument("--max-memory-bytes", type=int, default=16 * 1024 * 1024 * 1024)
    services.add_argument("--max-profile-bytes", type=int, default=256 * 1024)

    inventory = commands.add_parser(
        "hardware-inventory", help="collect a read-only PCI/USB (Linux) or PnP (Windows) inventory"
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

    gaming_detect = commands.add_parser(
        "gaming-detect", help="find game-process candidates from a local profile catalog"
    )
    gaming_detect.add_argument("--profiles", type=Path, required=True, help="path to a duckos.game-profile-catalog.v1 JSON file")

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
        "terminal", help="open the separate DuckOS extended terminal"
    )
    terminal_actions = terminal.add_subparsers(dest="terminal_action")
    terminal_run = terminal_actions.add_parser(
        "run", help="run one quoted command through the trusted terminal registry"
    )
    terminal_run.add_argument("command_line", help="one terminal command, for example 'hardware inventory'")

    settings = commands.add_parser("settings", help="inspect and manage user-scoped Duck settings")
    settings_actions = settings.add_subparsers(dest="settings_action", required=True)
    settings_actions.add_parser("show", help="show the active settings profile")
    settings_export = settings_actions.add_parser("export", help="export validated settings to JSON")
    settings_export.add_argument("output", type=Path)
    settings_import = settings_actions.add_parser("import", help="validate and import settings from JSON")
    settings_import.add_argument("source", type=Path)
    profiles = settings_actions.add_parser("profile", help="manage configuration profiles")
    profile_actions = profiles.add_subparsers(dest="profile_action", required=True)
    profile_actions.add_parser("list", help="list saved profile names")
    profile_create = profile_actions.add_parser("create", help="create a copy of an existing profile")
    profile_create.add_argument("name")
    profile_create.add_argument("--clone-from")
    profile_activate = profile_actions.add_parser("activate", help="select the active settings profile")
    profile_activate.add_argument("name")
    network_test = settings_actions.add_parser("network-test", help="resolve a host and test a TCP endpoint")
    network_test.add_argument("host")
    network_test.add_argument("--port", type=int, default=443)

    toolbox = commands.add_parser("tools", help="run bounded, safe user-space utilities")
    toolbox_actions = toolbox.add_subparsers(dest="tool_action", required=True)
    secret = toolbox_actions.add_parser("secret", help="generate a cryptographically random secret")
    secret.add_argument("--length", type=int, default=32)
    text_stats = toolbox_actions.add_parser("text-stats", help="count words, characters, lines and paragraphs")
    text_stats.add_argument("file", type=Path)
    csv_inspect = toolbox_actions.add_parser("csv-inspect", help="inspect CSV headers, row widths and preview")
    csv_inspect.add_argument("file", type=Path)
    csv_inspect.add_argument("--delimiter", default=",")
    data_convert = toolbox_actions.add_parser("data-convert", help="convert JSON to XML or XML to JSON")
    data_convert.add_argument("file", type=Path)
    data_convert.add_argument("--to", choices=("json", "xml"), required=True)
    data_convert.add_argument("--output", type=Path)
    encoding = toolbox_actions.add_parser("encoding-convert", help="convert a text file encoding and line endings")
    encoding.add_argument("file", type=Path)
    encoding.add_argument("output", type=Path)
    encoding.add_argument("--from-encoding", dest="source_encoding", required=True)
    encoding.add_argument("--to-encoding", dest="target_encoding", required=True)
    encoding.add_argument("--line-endings", choices=("preserve", "lf", "crlf", "cr"), default="preserve")
    units = toolbox_actions.add_parser("units", help="convert common SI, time, data and temperature units")
    units.add_argument("value")
    units.add_argument("source_unit")
    units.add_argument("target_unit")
    tls = toolbox_actions.add_parser("tls-check", help="verify a remote TLS endpoint using system trust")
    tls.add_argument("host")
    tls.add_argument("--port", type=int, default=443)
    rss = toolbox_actions.add_parser("rss", help="parse a local RSS or Atom feed")
    rss.add_argument("file", type=Path)
    checksum = toolbox_actions.add_parser("sha256", help="calculate SHA-256 for a regular file")
    checksum.add_argument("file", type=Path)
    toolbox_actions.add_parser("ports", help="list listening TCP ports using a local read-only provider")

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


    beelzebub = commands.add_parser(
        "beelzebub", help="run the native Java file scanner and quarantine manager"
    )
    beelzebub.add_argument("--root", type=Path, help="DuckOS source root (defaults to this checkout)")
    beelzebub_commands = beelzebub.add_subparsers(dest="beelzebub_command", required=True)
    beelzebub_commands.add_parser("status", help="inspect the Java runtime and scanner build state")
    beelzebub_commands.add_parser("gui", help="build if needed and open the native Beelzebub AV window")
    beelzebub_commands.add_parser("ingest", help="build and start the loopback-only Go honeypot event receiver")
    beelzebub_scan = beelzebub_commands.add_parser("scan", help="scan a user-selected directory without executing files")
    beelzebub_scan.add_argument("path", type=Path)
    beelzebub_scan.add_argument("--timeout", type=int, default=3600, help="scan timeout in seconds (1..86400)")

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

    jora = commands.add_parser("jora", help="compose, synthesize, verify and locally catalogue Jora applications")
    jora_commands = jora.add_subparsers(dest="jora_command", required=True)
    jora_commands.add_parser("status", help="show Jora capabilities and the local Reaper toolchain")
    jora_formula = jora_commands.add_parser("formula", help="analyze a component formula and print its graph and language plan")
    jora_formula.add_argument("formula", help="quoted formula, for example 'текстовый редактор + аудиоредактор + переводчик'")
    jora_formula.add_argument("--profile", choices=("desktop", "web", "cli", "source_only"), default="desktop")
    jora_create = jora_commands.add_parser("create", help="generate a source-first .jora package directory")
    jora_create.add_argument("--formula", required=True)
    jora_create.add_argument("--output", required=True, type=Path)
    jora_create.add_argument("--profile", choices=("desktop", "web", "cli", "source_only"), default="desktop")
    jora_verify = jora_commands.add_parser("verify", help="validate package paths, hashes, helper syntax and Reaper source")
    jora_verify.add_argument("package", type=Path)
    jora_publish = jora_commands.add_parser("publish", help="register a package in the current user's local catalog")
    jora_publish.add_argument("package", type=Path)
    jora_publish.add_argument("--channel", choices=("experimental", "verified_preview"), default="experimental")
    jora_catalog = jora_commands.add_parser("catalog", help="list applications in the current user's local Jora catalog")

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

    beelzebub = commands.add_parser(
        "beelzebub", help="scan user-selected files with the Beelzebub AV user-space scanner"
    )
    beelzebub.add_argument("--root", type=Path, help="DuckOS repository root containing the built AV JAR")
    beelzebub_commands = beelzebub.add_subparsers(dest="beelzebub_command", required=True)
    beelzebub_commands.add_parser("status", help="show actual scanner availability and protection boundaries")
    av_scan = beelzebub_commands.add_parser("scan", help="scan a file or directory without executing or deleting it")
    av_scan.add_argument("target", type=Path)
    av_scan.add_argument("--hashdb", type=Path)
    av_scan.add_argument("--signature", type=Path)
    av_scan.add_argument("--public-key", type=Path)
    av_scan.add_argument("--min-db-version", type=int)
    av_scan.add_argument("--clam-port", type=int)
    av_scan.add_argument("--yara-bin", type=Path)
    av_scan.add_argument("--yara-rules", type=Path)
    av_scan.add_argument("--yara-timeout", type=int)
    av_scan.add_argument("--quarantine", action="store_true")
    av_scan.add_argument("--quarantine-dir", type=Path)
    av_scan.add_argument("--quarantine-key", type=Path)
    av_scan.add_argument("--state-dir", type=Path)
    av_scan.add_argument("--work-dir", type=Path)
    av_scan.add_argument("--audit", type=Path)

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
        elif args.command == "security":
            from .security.integrity import verify_integrity_manifest
            from .security.service import analyze_event_document, security_status
            from .security.snapshots import SnapshotStore

            if args.security_action == "status":
                result = security_status()
            elif args.security_action == "analyze":
                result = analyze_event_document(_load(args.events))
                if args.output:
                    if args.output.is_symlink():
                        raise ValueError("security report output must not be a symlink")
                    args.output.parent.mkdir(parents=True, exist_ok=True)
                    args.output.write_text(
                        json.dumps(result, ensure_ascii=False, indent=2, allow_nan=False) + "\n",
                        encoding="utf-8",
                        newline="\n",
                    )
                    _print_result({
                        "schema": result["schema"],
                        "written": str(args.output.resolve()),
                        "enforcement": "advisory_only",
                    })
                    return 0
            elif args.security_action == "snapshot":
                store = SnapshotStore(args.root)
                if args.snapshot_action == "create":
                    result = store.create(args.target)
                elif args.snapshot_action == "restore":
                    result = store.restore(args.snapshot_id)
                else:
                    raise ValueError("unknown snapshot action")
            elif args.security_action == "integrity":
                result = verify_integrity_manifest(args.root, _load(args.manifest))
            else:
                raise ValueError("unknown security action")
        elif args.command == "terminal":
            if args.terminal_action is None:
                return run_interactive(TerminalService())
            if args.terminal_action == "run":
                result = TerminalService().execute(args.command_line)
            else:
                raise ValueError("unsupported terminal action")
        elif args.command == "gaming-detect":
            profiles = load_game_profiles(args.profiles)
            result = detect_game_processes(profiles)
        elif args.command == "gaming-assess":
            payload = _load(args.capabilities) if args.capabilities else {}
            result = assess_capability_document(payload)
        elif args.command == "gaming-transition":
            result = plan_session_transition(
                args.state, args.event,
                profile_id=args.profile_id,
                process_identity=args.process_identity,
                snapshot_id=args.snapshot_id,
            )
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
            }
        elif args.command == "service-plan":
            from .service_profiles import ServicePlanLimits
            payload = _load(args.profiles)
            items = payload.get("services") if isinstance(payload, dict) else payload
            result = plan_service_startup(
                items,
                limits=ServicePlanLimits(
                    max_total_concurrency=args.max_concurrency,
                    max_total_queued_jobs=args.max_queued_jobs,
                    max_total_memory_bytes=args.max_memory_bytes,
                    max_profile_bytes=args.max_profile_bytes,
                ),
            )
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
        elif args.command == "jora":
            result = run_jora_command(args)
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
        elif args.command == "desktop" and args.desktop_command == "audit":
            result = audit_desktop(item_limit=args.item_limit)
        elif args.command == "desktop" and args.desktop_command == "startup" and args.startup_command == "list":
            result = {
                "schema": "duckos.startup-list.v1",
                "scope": "current_user",
                "entries": DesktopService().startup.list_entries(),
                "machine_wide_entries_included": False,
            }
        elif args.command == "desktop" and args.desktop_command == "startup" and args.startup_command in {"disable", "restore"}:
            enabled = args.startup_command == "restore"
            result = DesktopService().startup.set_enabled(args.entry_id, enabled)
        elif args.command == "mora" and args.mora_command == "gui":
            from .mora.native_ui import run_native_mora
            return run_native_mora()
        elif args.command == "mora" and args.mora_command == "tui":
            from .mora.tui import main as run_mora_tui
            return run_mora_tui()
        elif args.command == "mora" and args.mora_command == "gpu":
            from .mora.gpu_tools import main as run_gpu_tools
            return run_gpu_tools()
        elif args.command == "mora" and args.mora_command == "plot":
            from .mora.plotting import main as run_plot_viewer
            return run_plot_viewer()
        elif args.command == "mora" and args.mora_command == "scene":
            from .mora.qml_scene import main as run_qml_scene
            return run_qml_scene()
        elif args.command == "mora" and args.mora_command == "bridges":
            from .mora.native_bridge import native_bridge_status
            result = native_bridge_status()
        elif args.command == "desktop" and args.desktop_command == "gui":
            from .desktop.native_ui import run_native_desktop
            return run_native_desktop()
        elif args.command == "jora":
            from .jora.engine import analyze_formula, normalize_formula
            from .jora.packages import generate_package, list_catalog, publish_package, verify_package
            from .jora.registry import COMPONENTS
            if args.jora_command == "status":
                from .desktop.reaper import ReaperWorkbench
                workbench = ReaperWorkbench()
                result = {
                    "schema": "duckos.jora.status.v1",
                    "status": "partial_user_space_implementation",
                    "component_registry": "duckos.jora.component-registry.v1",
                    "canonical_component_count": len(COMPONENTS),
                    "reaper": workbench.inspect(),
                    "store": "current_user_local_catalog",
                    "public_store": False,
                    "native_installer": False,
                    "stable_channel": False,
                }
            elif args.jora_command == "formula":
                current_catalog = list_catalog()
                requested_hash = normalize_formula(args.formula)["formula_hash"]
                existing_slugs = {
                    item.get("slug") for item in current_catalog["applications"]
                    if item.get("slug") and item.get("formula_hash") != requested_hash
                }
                result = analyze_formula(args.formula, profile=args.profile, existing_slugs=existing_slugs)
            elif args.jora_command == "create":
                result = generate_package(args.formula, args.output, profile=args.profile)
            elif args.jora_command == "verify":
                result = verify_package(args.package)
            elif args.jora_command == "publish":
                result = publish_package(args.package, channel=args.channel)
            elif args.jora_command == "catalog":
                result = list_catalog()
            else:
                raise ValueError("unknown Jora command")
        elif args.command == "reaper":
            from .desktop.reaper import ReaperWorkbench

            workbench = ReaperWorkbench(args.root)
            if args.reaper_command == "status":
                result = workbench.inspect()
            elif args.reaper_command == "studio":
                process = workbench.open_studio()
                result = {
                    "schema": "duckos.reaper-studio-launch.v1",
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
            elif args.reaper_command == "syntax":
                if args.syntax_list:
                    if args.source or args.check or args.polyglot:
                        raise ValueError("reaper syntax --list cannot be combined with a source, --check or --polyglot")
                    result = workbench.syntax_registry()
                else:
                    if args.source is None:
                        raise ValueError("reaper syntax requires a source file unless --list is used")
                    if args.check:
                        result = workbench.check_syntax(
                            args.source, syntax=args.syntax, polyglot=args.polyglot,
                        )
                    else:
                        result = workbench.run_syntax(
                            args.source, syntax=args.syntax, polyglot=args.polyglot,
                            max_steps=args.steps, input_text=args.input,
                        )
                _print_result(result)
                return 0 if result["ok"] else 1
            else:
                raise ValueError("unknown Reaper workbench command")
        elif args.command == "beelzebub":
            from .security import BeelzebubWorkbench

            workbench = BeelzebubWorkbench(args.root)
            if args.beelzebub_command == "status":
                result = workbench.inspect()
                _print_result(result)
                return 0 if result["available"] else 3
            if args.beelzebub_command == "scan":
                exit_code, result = workbench.scan(
                    args.target,
                    hashdb=args.hashdb,
                    signature=args.signature,
                    public_key=args.public_key,
                    min_db_version=args.min_db_version,
                    clam_port=args.clam_port,
                    yara_bin=args.yara_bin,
                    yara_rules=args.yara_rules,
                    yara_timeout=args.yara_timeout,
                    quarantine=args.quarantine,
                    quarantine_dir=args.quarantine_dir,
                    quarantine_key=args.quarantine_key,
                    state_dir=args.state_dir,
                    work_dir=args.work_dir,
                    audit=args.audit,
                )
                _print_result(result)
                return exit_code
            raise ValueError("unknown Beelzebub command")
        else:
            result = compatibility_status()
        _print_result(result)
        return 0
    except (OSError, TypeError, ValueError, RuntimeError, ImportError) as error:
        parser.exit(2, f"DuckOS check failed: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
