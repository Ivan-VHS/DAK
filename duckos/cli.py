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
from . import foundry as foundry_service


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

    foundry = commands.add_parser(
        "foundry", help="open the read-only industrial operations workbench"
    )
    foundry_commands = foundry.add_subparsers(dest="foundry_command", required=True)
    foundry_commands.add_parser("gui", help="open the native Duck Foundry window")
    foundry_audit = foundry_commands.add_parser("audit", help="collect a local industrial operations snapshot")
    foundry_audit.add_argument("--skip-devices", action="store_true")
    foundry_audit.add_argument("--skip-runtimes", action="store_true")
    foundry_audit.add_argument("--output", type=Path, help="create a new JSON report; existing files are not overwritten")
    foundry_plan = foundry_commands.add_parser("plan", help="create a manual operator runbook")
    foundry_plan.add_argument(
        "--profile", choices=("routine", "preventive", "incident", "commissioning"),
        default="preventive",
    )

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

    reaper_syntax = reaper_commands.add_parser(
        "syntax", help="discover, validate and run registered Reaper syntax frontends"
    )
    reaper_syntax.add_argument("--list", dest="syntax_list", action="store_true")
    reaper_syntax.add_argument("source", nargs="?", type=Path)
    reaper_syntax.add_argument("--syntax", default="auto")
    reaper_syntax.add_argument("--check", action="store_true", help="validate without executing")
    reaper_syntax.add_argument("--polyglot", action="store_true", help="process %% syntax blocks")
    reaper_syntax.add_argument("--steps", type=int, default=1000000)
    reaper_syntax.add_argument("--input", default="")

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

    rights = commands.add_parser(
        "rights", help="verify signed content entitlements, package integrity and rights audit evidence"
    )
    rights_commands = rights.add_subparsers(dest="rights_command", required=True)

    entitlement_check = rights_commands.add_parser(
        "verify-entitlement", help="verify a local Ed25519 entitlement without contacting a store"
    )
    entitlement_check.add_argument("token", type=Path)
    entitlement_check.add_argument("--trusted-key", action="append", required=True,
                                   help="trusted publisher key as KEY_ID=/path/to/public-key.pem")
    entitlement_check.add_argument("--profile-id", help="current local profile identifier")
    entitlement_check.add_argument("--device-id", help="registered DuckOS home-device identifier")
    entitlement_check.add_argument("--region", help="current region code")
    entitlement_check.add_argument("--offline", action="store_true",
                                   help="apply the signed offline-valid-until deadline")
    entitlement_check.add_argument("--action", choices=(
        "install", "launch", "download", "backup", "transfer", "stream",
        "capture_screenshot", "capture_recording", "redistribute", "modify",
    ), help="require a particular content right")
    entitlement_check.add_argument("--audit-log", type=Path,
                                   help="append the decision to the local rights audit log")

    package_check = rights_commands.add_parser(
        "verify-package", help="verify one entitlement against its exact signed manifest and package files"
    )
    package_check.add_argument("entitlement", type=Path)
    package_check.add_argument("manifest", type=Path)
    package_check.add_argument("root", type=Path)
    package_check.add_argument("--trusted-key", action="append", required=True,
                               help="trusted publisher or store key as KEY_ID=/path/to/public-key.pem")
    package_check.add_argument("--profile-id", help="current local profile identifier")
    package_check.add_argument("--device-id", help="registered DuckOS home-device identifier")
    package_check.add_argument("--region", help="current region code")
    package_check.add_argument("--offline", action="store_true",
                               help="apply the signed offline-valid-until deadline")
    package_check.add_argument("--action", choices=(
        "install", "launch", "download", "backup", "transfer", "stream",
        "capture_screenshot", "capture_recording", "redistribute", "modify",
    ), default="launch", help="required content right (defaults to launch)")
    package_check.add_argument("--audit-log", type=Path,
                               help="append the combined decision to the local rights audit log")

    content_check = rights_commands.add_parser(
        "verify-content", help="verify publisher signature and the exact package file set"
    )
    content_check.add_argument("manifest", type=Path)
    content_check.add_argument("root", type=Path)
    content_check.add_argument("--trusted-key", action="append", required=True,
                               help="trusted publisher key as KEY_ID=/path/to/public-key.pem")
    content_check.add_argument("--audit-log", type=Path,
                               help="append the result to the local rights audit log")

    transfer_build = rights_commands.add_parser(
        "build-transfer", help="export content, save and signed-license metadata without changing ownership"
    )
    transfer_build.add_argument("records", type=Path,
                                help="JSON object with an items array of content manifests and entitlements")
    transfer_build.add_argument("output", type=Path,
                                help="new transfer-manifest path; existing files are never overwritten")

    transfer_check = rights_commands.add_parser(
        "validate-transfer", help="check a rights-preserving metadata export without reassigning licenses"
    )
    transfer_check.add_argument("manifest", type=Path)

    audit_check = rights_commands.add_parser(
        "audit-log", help="verify the local hash-chained rights audit journal"
    )
    audit_check.add_argument("--path", type=Path, help="journal path (defaults to ~/.duckos/rights-audit.jsonl)")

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
        elif args.command == "tools":
            if args.tool_action == "secret":
                result = {"secret": generate_secret(args.length), "length": args.length, "algorithm": "OS CSPRNG"}
            elif args.tool_action == "text-stats":
                if args.file.is_symlink() or not args.file.is_file() or args.file.stat().st_size > 4 * 1024 * 1024:
                    raise ValueError("Text input must be a regular file no larger than 4 MiB")
                result = text_statistics(args.file.read_text(encoding="utf-8"))
            elif args.tool_action == "csv-inspect":
                if args.file.is_symlink() or not args.file.is_file() or args.file.stat().st_size > 4 * 1024 * 1024:
                    raise ValueError("CSV input must be a regular file no larger than 4 MiB")
                result = inspect_csv(args.file.read_text(encoding="utf-8"), delimiter=args.delimiter)
            elif args.tool_action == "data-convert":
                if args.file.is_symlink() or not args.file.is_file() or args.file.stat().st_size > 4 * 1024 * 1024:
                    raise ValueError("Data input must be a regular file no larger than 4 MiB")
                converted = convert_json_xml(args.file.read_text(encoding="utf-8"), args.to)
                if args.output:
                    if args.output.is_symlink():
                        raise ValueError("Output path cannot be a symbolic link")
                    args.output.parent.mkdir(parents=True, exist_ok=True)
                    args.output.write_text(converted + "\n", encoding="utf-8", newline="\n")
                    result = {"converted": True, "output": str(args.output), "format": args.to}
                else:
                    print(converted)
                    return 0
            elif args.tool_action == "encoding-convert":
                if args.file.is_symlink() or not args.file.is_file() or args.file.stat().st_size > 4 * 1024 * 1024:
                    raise ValueError("Encoding input must be a regular file no larger than 4 MiB")
                if args.output.is_symlink():
                    raise ValueError("Output path cannot be a symbolic link")
                output_bytes = convert_text_encoding(args.file.read_bytes(), args.source_encoding, args.target_encoding, line_endings=args.line_endings)
                args.output.parent.mkdir(parents=True, exist_ok=True)
                args.output.write_bytes(output_bytes)
                result = {"converted": True, "output": str(args.output), "size_bytes": len(output_bytes)}
            elif args.tool_action == "units":
                result = {"value": args.value, "source_unit": args.source_unit, "target_unit": args.target_unit, "result": convert_units(args.value, args.source_unit, args.target_unit)}
            elif args.tool_action == "tls-check":
                result = verify_tls(args.host, args.port)
            elif args.tool_action == "rss":
                if args.file.is_symlink() or not args.file.is_file() or args.file.stat().st_size > 4 * 1024 * 1024:
                    raise ValueError("Feed input must be a regular file no larger than 4 MiB")
                result = read_rss(args.file.read_text(encoding="utf-8"))
            elif args.tool_action == "sha256":
                result = sha256_file(args.file)
            elif args.tool_action == "ports":
                result = list_listening_ports()
            else:
                raise ValueError("unsupported toolbox action")
        elif args.command == "settings":
            store = SettingsStore()
            if args.settings_action == "show":
                result = store.load()
            elif args.settings_action == "export":
                result = store.export_to(args.output)
            elif args.settings_action == "import":
                result = store.import_from(args.source)
            elif args.settings_action == "profile" and args.profile_action == "list":
                result = {"schema": "duckos.settings-profiles.v1", "active": store.load()["active_profile"], "profiles": store.list_profiles()}
            elif args.settings_action == "profile" and args.profile_action == "create":
                result = store.create_profile(args.name, clone_from=args.clone_from)
            elif args.settings_action == "profile" and args.profile_action == "activate":
                result = store.activate_profile(args.name)
            elif args.settings_action == "network-test":
                result = network_probe(args.host, args.port)
            else:
                raise ValueError("unsupported settings action")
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
        elif args.command == "foundry" and args.foundry_command == "gui":
            from .foundry_ui import run_foundry
            return run_foundry()
        elif args.command == "foundry" and args.foundry_command == "audit":
            snapshot = foundry_service.collect_foundry_snapshot(
                include_devices=not args.skip_devices,
                include_runtimes=not args.skip_runtimes,
            )
            result = (
                foundry_service.write_snapshot(args.output, snapshot)
                if args.output else snapshot
            )
        elif args.command == "foundry" and args.foundry_command == "plan":
            snapshot = foundry_service.collect_foundry_snapshot()
            result = foundry_service.build_runbook(args.profile, snapshot)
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
        else:
            result = compatibility_status()
        _print_result(result)
        return 0
    except (OSError, TypeError, ValueError, RuntimeError, ImportError) as error:
        parser.exit(2, f"DuckOS check failed: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
