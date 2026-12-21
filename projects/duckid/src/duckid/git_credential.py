"""Git credential-helper protocol backed by DuckID.

The helper prints credentials only to Git's stdout pipe. It never logs or stores
the installation token and rejects hosts other than github.com.
"""

from __future__ import annotations

import sys
from collections.abc import Sequence
from typing import TextIO

from duckid.errors import DuckIDError, ProviderError
from duckid.sdk import get_access_token

_ALLOWED_HOSTS = {"github.com"}


def _read_fields(stream: TextIO) -> dict[str, str]:
    fields: dict[str, str] = {}
    for line in stream:
        line = line.rstrip("\r\n")
        if not line:
            break
        key, separator, value = line.partition("=")
        if separator:
            fields[key] = value
    return fields


def main(
    argv: Sequence[str] | None = None,
    *,
    stdin: TextIO | None = None,
    stdout: TextIO | None = None,
    stderr: TextIO | None = None,
) -> int:
    arguments = list(sys.argv[1:] if argv is None else argv)
    action = arguments[0] if arguments else ""
    stdin = sys.stdin if stdin is None else stdin
    stdout = sys.stdout if stdout is None else stdout
    stderr = sys.stderr if stderr is None else stderr

    if action in {"store", "erase"}:
        # Git's helper protocol calls these after successful use or rejection.
        # DuckID's source credentials stay under OS keyring lifecycle control.
        return 0
    if action != "get":
        print("duckid git-credential: expected get, store, or erase", file=stderr)
        return 2

    fields = _read_fields(stdin)
    if fields.get("protocol") != "https" or fields.get("host", "").lower() not in _ALLOWED_HOSTS:
        return 0

    try:
        token = get_access_token("github")
    except (DuckIDError, ProviderError) as exc:
        print(f"duckid git-credential: {exc}", file=stderr)
        return 1

    stdout.write("username=x-access-token\n")
    stdout.write(f"password={token}\n\n")
    stdout.flush()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
