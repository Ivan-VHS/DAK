#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
APP="$ROOT/dist/Noi.app"
STAGE="$ROOT/dist/dmg-stage"
VERSION="1.5.2"
OUT="$ROOT/dist/installer"

if [[ ! -d "$APP" ]]; then
  echo "Expected PyInstaller macOS app bundle at $APP" >&2
  exit 2
fi
mkdir -p "$OUT"
rm -rf "$STAGE"
mkdir -p "$STAGE"
cp -a "$APP" "$STAGE/Noi.app"
ln -s /Applications "$STAGE/Applications"
rm -f "$OUT/Noi-${VERSION}-macOS.dmg"

# The DMG is intentionally unsigned unless a release job supplies Developer ID signing.
# FFmpeg / FFplay is a separate runtime dependency on macOS; users install it with `brew install ffmpeg`.
hdiutil create -volname "Noi ${VERSION}" -srcfolder "$STAGE" -ov -format UDZO "$OUT/Noi-${VERSION}-macOS.dmg"
