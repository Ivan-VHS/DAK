"""Canonical OPlague command router.

The read-only product tools, OPL language frontend, CLife and impact-profile
commands keep their own implementations but share one discoverable entrypoint.
"""
from __future__ import annotations

import sys
from collections.abc import Sequence

from .impact import main as impact_main

_HELP = """OPlague — read-only device and driver evidence workbench

Usage:
  python -m oplague inspect <registry|snapshot|dry-run|compatibility|inf> ...
  python -m oplague opl <check|run> FILE.opl
  python -m oplague clife ...
  python -m oplague impact ...

The inspect path reads explicit local files and metadata. It never installs,
loads, enables, disables or modifies drivers or devices.
"""


def main(argv: Sequence[str] | None = None) -> int:
    arguments = list(sys.argv[1:] if argv is None else argv)
    if not arguments or arguments[0] == "impact":
        return impact_main(arguments[1:] if arguments else [])
    command, rest = arguments[0], arguments[1:]
    if command in {"-h", "--help", "help"}:
        print(_HELP, end="")
        return 0
    if command == "inspect":
        from tools.oplague_cli import main as inspect_main
        return inspect_main(rest)
    if command in {"opl", "lang"}:
        from .lang.cli import main as language_main
        return language_main(rest)
    if command == "clife":
        from .clife import main as clife_main
        return clife_main(rest)
    if command == "impact":
        return impact_main(rest)
    print(f"oplague: unknown command '{command}'", file=sys.stderr)
    print("Use 'python -m oplague --help' to list supported entrypoints.", file=sys.stderr)
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
