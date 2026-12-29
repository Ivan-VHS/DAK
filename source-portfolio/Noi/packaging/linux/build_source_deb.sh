#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION="1.5.2"
ARCH="$(dpkg --print-architecture 2>/dev/null || echo amd64)"
STAGE="$(mktemp -d "${TMPDIR:-/tmp}/noi-deb-stage.XXXXXX")"
OUTPUT_DIR="$ROOT/dist/installer"
OUTPUT="$OUTPUT_DIR/Noi-${VERSION}-${ARCH}.deb"
trap 'rm -rf "$STAGE"' EXIT
mkdir -p "$STAGE/DEBIAN" "$STAGE/opt/noi/src" \
  "$STAGE/usr/bin" "$STAGE/usr/share/applications" \
  "$STAGE/usr/share/icons/hicolor/scalable/apps" \
  "$STAGE/usr/share/metainfo" "$STAGE/usr/share/doc/noi-video-player" "$OUTPUT_DIR"
chmod 0755 "$STAGE/DEBIAN"
cp -a "$ROOT/src/noi" "$STAGE/opt/noi/src/"
cp "$ROOT/LICENSE" "$ROOT/THIRD_PARTY_NOTICES.md" "$STAGE/usr/share/doc/noi-video-player/"
cp "$ROOT/assets/noi-icon.svg" "$STAGE/usr/share/icons/hicolor/scalable/apps/noi.svg"
cp "$ROOT/resources/noi.desktop" "$STAGE/usr/share/applications/noi.desktop"
cp "$ROOT/resources/org.ivanvhs.Noi.metainfo.xml" "$STAGE/usr/share/metainfo/org.ivanvhs.Noi.metainfo.xml"
cat > "$STAGE/DEBIAN/control" <<EOF
Package: noi-video-player
Version: ${VERSION}
Section: video
Priority: optional
Architecture: ${ARCH}
Depends: python3 (>= 3.10), python3-tk, python3-pil, ffmpeg
Maintainer: Noi Project
Description: Noi — CineCore Compact video player
 A compact full-bleed 16:9 video player with local LUT, shader, lens and frame-review tools.
 FFmpeg / FFplay is installed as an explicit system dependency; MPV is not used.
EOF
cat > "$STAGE/usr/bin/noi" <<'EOF'
#!/bin/sh
export PYTHONPATH="/opt/noi/src${PYTHONPATH:+:$PYTHONPATH}"
exec python3 -m noi "$@"
EOF
chmod 0755 "$STAGE/usr/bin/noi"
chmod 0644 "$STAGE/DEBIAN/control"
dpkg-deb --root-owner-group -Zgzip -z1 --build "$STAGE" "$OUTPUT"
echo "Built: $OUTPUT"
dpkg-deb --info "$OUTPUT"
