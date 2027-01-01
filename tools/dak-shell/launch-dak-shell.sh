#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
APP="$ROOT/dak-desktop"
if [ ! -x "$APP" ]; then printf '%s\n' "DAK Shell executable not found or not executable: $APP" >&2; exit 127; fi
exec "$APP" "$@"
