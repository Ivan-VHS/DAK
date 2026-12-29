#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
APP_DIR="$ROOT/dist/Noi"
VERSION="1.5.2"
ARCH="$(dpkg --print-architecture 2>/dev/null || echo amd64)"
FORMAT="${1:-deb}"

if [[ ! -x "$APP_DIR/Noi" ]]; then
  echo "Expected PyInstaller output at $APP_DIR/Noi" >&2
  exit 2
fi

case "$FORMAT" in
  deb)
    command -v dpkg-deb >/dev/null || { echo "dpkg-deb is required" >&2; exit 2; }
    STAGE="$ROOT/dist/package-deb"
    rm -rf "$STAGE"
    mkdir -p "$STAGE/DEBIAN" "$STAGE/opt/noi" "$STAGE/usr/bin" "$STAGE/usr/share/applications" "$STAGE/usr/share/icons/hicolor/scalable/apps" "$STAGE/usr/share/metainfo"
    cp -a "$APP_DIR/." "$STAGE/opt/noi/"
    cat > "$STAGE/DEBIAN/control" <<EOF
Package: noi-video-player
Version: ${VERSION}
Section: video
Priority: optional
Architecture: ${ARCH}
Depends: ffmpeg, libgl1, libx11-6
Maintainer: Noi Project
Description: Noi desktop video player
 Signal Cinema desktop video player with FFmpeg / FFplay playback and local image-tuning tools.
EOF
    cat > "$STAGE/usr/bin/noi" <<'EOF'
#!/bin/sh
exec /opt/noi/Noi "$@"
EOF
    chmod 0755 "$STAGE/usr/bin/noi"
    cp "$ROOT/resources/noi.desktop" "$STAGE/usr/share/applications/noi.desktop"
    cp "$ROOT/assets/noi-icon.svg" "$STAGE/usr/share/icons/hicolor/scalable/apps/noi.svg"
    cp "$ROOT/resources/org.ivanvhs.Noi.metainfo.xml" "$STAGE/usr/share/metainfo/org.ivanvhs.Noi.metainfo.xml"
    mkdir -p "$ROOT/dist/installer"
    dpkg-deb --root-owner-group --build "$STAGE" "$ROOT/dist/installer/Noi-${VERSION}-${ARCH}.deb"
    ;;
  rpm)
    command -v rpmbuild >/dev/null || { echo "rpmbuild is required" >&2; exit 2; }
    TOP="$ROOT/dist/rpm"
    rm -rf "$TOP"
    mkdir -p "$TOP"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
    cp -a "$APP_DIR" "$TOP/SOURCES/Noi"
    cat > "$TOP/SPECS/noi.spec" <<EOF
Name: noi-video-player
Version: ${VERSION}
Release: 1
Summary: Noi desktop video player
License: MIT
BuildArch: x86_64
Requires: ffmpeg

%description
Noi Signal Cinema player with FFplay / FFmpeg playback and local image-tuning tools.

%install
mkdir -p %{buildroot}/opt/noi %{buildroot}/usr/bin %{buildroot}/usr/share/applications %{buildroot}/usr/share/icons/hicolor/scalable/apps %{buildroot}/usr/share/metainfo
cp -a %{_sourcedir}/Noi/. %{buildroot}/opt/noi/
cat > %{buildroot}/usr/bin/noi <<'EOF2'
#!/bin/sh
exec /opt/noi/Noi "$@"
EOF2
chmod 0755 %{buildroot}/usr/bin/noi
install -m 0644 "$ROOT/resources/noi.desktop" %{buildroot}/usr/share/applications/noi.desktop
install -m 0644 "$ROOT/assets/noi-icon.svg" %{buildroot}/usr/share/icons/hicolor/scalable/apps/noi.svg
install -m 0644 "$ROOT/resources/org.ivanvhs.Noi.metainfo.xml" %{buildroot}/usr/share/metainfo/org.ivanvhs.Noi.metainfo.xml

%files
/opt/noi
/usr/bin/noi
/usr/share/applications/noi.desktop
/usr/share/icons/hicolor/scalable/apps/noi.svg
/usr/share/metainfo/org.ivanvhs.Noi.metainfo.xml
EOF
    rpmbuild --define "_topdir $TOP" -bb "$TOP/SPECS/noi.spec"
    mkdir -p "$ROOT/dist/installer"
    cp "$TOP/RPMS/x86_64/"*.rpm "$ROOT/dist/installer/"
    ;;
  *) echo "Usage: $0 [deb|rpm]" >&2; exit 2 ;;
esac
