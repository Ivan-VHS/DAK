#!/usr/bin/env bash
set -Eeuo pipefail

ROOT="$(cd -- "$(dirname -- "$0")/.." && pwd)"
APP="$ROOT/release/bin/dak-desktop"
LEGACY_APP="$ROOT/release/bin/duckos-desktop"
if [[ ! -x "$APP" && -x "$LEGACY_APP" ]]; then APP="$LEGACY_APP"; fi

if [[ ! -x "$APP" ]]; then
    echo "Native DAK desktop is not built. Run the release build or build desktop-native first." >&2
    exit 1
fi

exec "$APP" --root "$ROOT" "$@"
